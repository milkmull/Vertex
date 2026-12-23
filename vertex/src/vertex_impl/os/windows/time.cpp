#include "vertex/os/time.hpp"
#include "vertex/os/error_info.hpp"
#include "vertex/os/handle.hpp"
#include "vertex/os/shared_library.hpp"
#include "vertex_impl/os/failure.hpp"
#include "vertex_impl/os/windows/time_helpers.hpp"
#include "vertex_impl/os/windows/windows.hpp"

namespace vx {
namespace os {

//=============================================================================
// Current Time
//=============================================================================

time::time_point system_time()
{
    FILETIME ft{};
    ::GetSystemTimePreciseAsFileTime(&ft);
    return windows::time_point_from_file_time(ft.dwLowDateTime, ft.dwHighDateTime);
}

//=============================================================================
// Ticks
//=============================================================================

int64_t get_performance_counter()
{
    LARGE_INTEGER counter{};
    ::QueryPerformanceCounter(&counter);
    return static_cast<int64_t>(counter.QuadPart);
}

int64_t get_performance_frequency()
{
    LARGE_INTEGER frequency{};
    ::QueryPerformanceFrequency(&frequency);
    return static_cast<int64_t>(frequency.QuadPart);
}

//=============================================================================
// Sleep
//=============================================================================

// https://github.com/libsdl-org/SDL/blob/main/src/timer/windows/SDL_systimer.c

// CREATE_WAITABLE_TIMER_HIGH_RESOLUTION flag was added in Windows 10 version 1803.
#if !defined(CREATE_WAITABLE_TIMER_HIGH_RESOLUTION)
    #define CREATE_WAITABLE_TIMER_HIGH_RESOLUTION 0x00000002
#endif

using CreateWaitableTimerExW_t = HANDLE(WINAPI*)(LPSECURITY_ATTRIBUTES lpTimerAttributes, LPCWSTR lpTimerName, DWORD dwFlags, DWORD dwDesiredAccess);
using SetWaitableTimerEx_t = BOOL(WINAPI*)(HANDLE hTimer, const LARGE_INTEGER* lpDueTime, LONG lPeriod, PTIMERAPCROUTINE pfnCompletionRoutine, LPVOID lpArgToCompletionRoutine, PREASON_CONTEXT WakeContext, ULONG TolerableDelay);

struct waitable_timer_tools
{
    shared_library::guard kernel32;
    CreateWaitableTimerExW_t CreateWaitableTimerExW = nullptr;
    SetWaitableTimerEx_t SetWaitableTimerEx = nullptr;

    waitable_timer_tools()
    {
        if (!kernel32.load(VX_OS_NATIVE_LITERAL("kernel32.dll")))
        {
            return;
        }

        CreateWaitableTimerExW = kernel32.get<CreateWaitableTimerExW_t>("CreateWaitableTimerExW");
        SetWaitableTimerEx = kernel32.get<SetWaitableTimerEx_t>("SetWaitableTimerEx");

        if (!available())
        {
            CreateWaitableTimerExW = nullptr;
            SetWaitableTimerEx = nullptr;
            kernel32.free();
        }
    }

    bool available() const noexcept
    {
        return CreateWaitableTimerExW != nullptr && SetWaitableTimerEx != nullptr;
    }
};

static const waitable_timer_tools& get_timer_tools() noexcept
{
    static const waitable_timer_tools tools;
    return tools;
}

// One high resolution timer per thread. Null if unsupported (before Windows 10 1803).
static HANDLE get_waitable_timer()
{
    static thread_local handle_guard stl_handle;
    static thread_local bool tried = false;

    if (!tried)
    {
        // creation is only attempted once per thread, so an unsupported
        // system does not pay for a failing syscall on every sleep
        tried = true;

        const waitable_timer_tools& tools = get_timer_tools();
        if (tools.available())
        {
            stl_handle = tools.CreateWaitableTimerExW(NULL, NULL, CREATE_WAITABLE_TIMER_HIGH_RESOLUTION, TIMER_ALL_ACCESS);
        }
    }

    return stl_handle.get();
}

static HANDLE get_waitable_event()
{
    static thread_local handle_guard stl_handle;

    if (!stl_handle.is_valid())
    {
        stl_handle = ::CreateEvent(NULL, FALSE, FALSE, NULL);
    }

    return stl_handle.get();
}

// Chooses the most precise available method:
//
// 1. Prefer waitable timers (high precision on Win10+).
// 2. If unavailable or if arming the timer fails, wait on an event with a timeout.
// 3. Last resort, use ::Sleep (least precise, but always available).
void sleep(time::duration d)
{
    const HANDLE timer = get_waitable_timer();
    if (timer)
    {
        LARGE_INTEGER due_time{};

        // Convert to negative 100-ns intervals (relative time).
        // Clamp to avoid overflow if input duration is very large.
        int64_t ns = d.as_nanoseconds();
        if (ns / 100 > std::numeric_limits<LONGLONG>::max())
        {
            ns = std::numeric_limits<LONGLONG>::max() * 100;
        }
        due_time.QuadPart = -(static_cast<LONGLONG>(ns / 100));

        if (get_timer_tools().SetWaitableTimerEx(timer, &due_time, 0, NULL, NULL, NULL, 0))
        {
            ::WaitForSingleObject(timer, INFINITE);
        }

        return;
    }

    int64_t ms = d.as_milliseconds();
    if (ms > std::numeric_limits<DWORD>::max())
    {
        ms = std::numeric_limits<DWORD>::max();
    }

    const DWORD delay = static_cast<DWORD>(ms);

    const HANDLE event = get_waitable_event();
    if (event)
    {
        ::WaitForSingleObjectEx(event, delay, FALSE);
        return;
    }

    ::Sleep(delay);
}

//=============================================================================
// Datetime
//=============================================================================

success_info time_to_datetime(time::time_point t, bool local, datetime_fields& out)
{
    // Every time_point is within FILETIME's range (int64 nanoseconds spans
    // about 1677..2262), so this conversion cannot fail.
    FILETIME ft{};
    windows::time_point_to_file_time(t, ft.dwLowDateTime, ft.dwHighDateTime);

    SYSTEMTIME utc_st{};
    if (!::FileTimeToSystemTime(&ft, &utc_st))
    {
        return fail();
    }

    const SYSTEMTIME* st = &utc_st;
    SYSTEMTIME local_st{};
    int32_t offset_seconds = 0;

    if (local)
    {
        if (!::SystemTimeToTzSpecificLocalTime(NULL, &utc_st, &local_st))
        {
            return fail();
        }

        FILETIME local_ft{};
        if (!::SystemTimeToFileTime(&local_st, &local_ft))
        {
            return fail();
        }

        const time::time_point local_t =
            windows::time_point_from_file_time(local_ft.dwLowDateTime, local_ft.dwHighDateTime);

        // SYSTEMTIME only has millisecond precision, so local_t has lost the
        // sub-millisecond part of t. Round to the nearest second, otherwise a
        // +1:00 offset comes out as 3599.
        const int64_t diff_ns = (local_t - t).as_nanoseconds();
        const int64_t half = time::nanoseconds_per_second / 2;
        offset_seconds = static_cast<int32_t>(
            (diff_ns + (diff_ns >= 0 ? half : -half)) / time::nanoseconds_per_second);

        st = &local_st;
    }

    // floor modulo, so times before 1970 get a nanosecond in [0, 1e9)
    int64_t ns = t.time_since_epoch().as_nanoseconds() % time::nanoseconds_per_second;
    if (ns < 0)
    {
        ns += time::nanoseconds_per_second;
    }

    out.year = static_cast<int32_t>(st->wYear);
    out.month = static_cast<int32_t>(st->wMonth);
    out.day = static_cast<int32_t>(st->wDay);
    out.hour = static_cast<int32_t>(st->wHour);
    out.minute = static_cast<int32_t>(st->wMinute);
    out.second = static_cast<int32_t>(st->wSecond);
    out.nanosecond = static_cast<int32_t>(ns);
    out.utc_offset_seconds = offset_seconds;

    return success_info{};
}

} // namespace os
} // namespace vx
