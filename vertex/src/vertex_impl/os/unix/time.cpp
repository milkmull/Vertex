#include "vertex/os/time.hpp"
#include "vertex/base/time/duration.hpp"
#include "vertex/base/time/time_point.hpp"
#include "vertex_impl/os/failure.hpp"

#include <errno.h>
#include <sys/select.h>
#include <sys/time.h>
#include <time.h>
#include <unistd.h>

// https://github.com/libsdl-org/SDL/blob/d66483dfccfcdc4e03f719e318c7a76f963f22d9/src/timer/unix/SDL_systimer.c
// https://github.com/libsdl-org/SDL/blob/d66483dfccfcdc4e03f719e318c7a76f963f22d9/src/time/unix/SDL_systime.c

namespace vx {
namespace os {

//=============================================================================
// Current Time
//=============================================================================

time::time_point system_time()
{
#if defined(HAVE_CLOCK_GETTIME)

    struct timespec ts{};
    if (::clock_gettime(CLOCK_REALTIME, &ts) != 0)
    {
        return {};
    }

    return time::time_point{ time::seconds(ts.tv_sec) + time::nanoseconds(ts.tv_nsec) };

#else

    struct timeval tv{};
    if (::gettimeofday(&tv, NULL) != 0)
    {
        return {};
    }

    return time::time_point{ time::seconds(tv.tv_sec) + time::microseconds(tv.tv_usec) };

#endif // HAVE_CLOCK_GETTIME
}

//=============================================================================
// Ticks
//=============================================================================

#if defined(HAVE_CLOCK_GETTIME)

namespace {

struct monotonic_clock
{
    clockid_t id = CLOCK_MONOTONIC;
    bool available = false;

    monotonic_clock() noexcept
    {
        struct timespec ts{};

        // not subject to NTP adjustment, where available
    #if defined(CLOCK_MONOTONIC_RAW)
        if (::clock_gettime(CLOCK_MONOTONIC_RAW, &ts) == 0)
        {
            id = CLOCK_MONOTONIC_RAW;
            available = true;
            return;
        }
    #endif // CLOCK_MONOTONIC_RAW

        available = (::clock_gettime(CLOCK_MONOTONIC, &ts) == 0);
    }
};

} // namespace

// checked once, thread safe
static const monotonic_clock& get_monotonic_clock() noexcept
{
    static const monotonic_clock clock;
    return clock;
}

#endif // HAVE_CLOCK_GETTIME

int64_t get_performance_counter()
{
#if defined(HAVE_CLOCK_GETTIME)

    const monotonic_clock& clock = get_monotonic_clock();
    if (clock.available)
    {
        // nanoseconds
        struct timespec ts{};
        ::clock_gettime(clock.id, &ts);
        return time::seconds(ts.tv_sec).as_nanoseconds() + ts.tv_nsec;
    }

#endif // HAVE_CLOCK_GETTIME

    // microseconds
    struct timeval tv{};
    ::gettimeofday(&tv, NULL);
    return time::seconds(tv.tv_sec).as_microseconds() + tv.tv_usec;
}

int64_t get_performance_frequency()
{
#if defined(HAVE_CLOCK_GETTIME)

    if (get_monotonic_clock().available)
    {
        return time::nanoseconds_per_second;
    }

#endif // HAVE_CLOCK_GETTIME

    return time::microseconds_per_second;
}

//=============================================================================
// Sleep
//=============================================================================

// Same contract as Windows: negative sleeps forever, zero returns immediately.
void sleep(time::duration d)
{
    int64_t ns = d.as_nanoseconds();

    if (ns < 0)
    {
        for (;;)
        {
            ::pause();
        }
    }

    // longest single wait, in seconds. Fits a 32-bit time_t.
    constexpr int64_t max_step = 100000000;

#if defined(HAVE_NANOSLEEP)

    while (ns > 0)
    {
        const int64_t seconds = ns / time::nanoseconds_per_second;

        struct timespec request{};
        if (seconds > max_step)
        {
            request.tv_sec = static_cast<time_t>(max_step);
            ns -= max_step * time::nanoseconds_per_second;
        }
        else
        {
            request.tv_sec = static_cast<time_t>(seconds);
            request.tv_nsec = static_cast<long>(ns % time::nanoseconds_per_second);
            ns = 0;
        }

        // on interruption, nanosleep writes back the time left
        while (::nanosleep(&request, &request) != 0)
        {
            if (errno != EINTR)
            {
                return;
            }
        }
    }

#else

    // the counter is in nanoseconds or microseconds, so this is exact
    const int64_t ns_per_tick = time::nanoseconds_per_second / get_performance_frequency();
    int64_t then = get_performance_counter();

    while (ns > 0)
    {
        // round up to microseconds so we never wake early
        const int64_t us = ns / 1000 + (ns % 1000 != 0 ? 1 : 0);
        int64_t seconds = us / time::microseconds_per_second;

        struct timeval tv{};
        if (seconds > max_step)
        {
            tv.tv_sec = static_cast<time_t>(max_step);
        }
        else
        {
            tv.tv_sec = static_cast<time_t>(seconds);
            tv.tv_usec = static_cast<suseconds_t>(us % time::microseconds_per_second);
        }

        if (::select(0, NULL, NULL, NULL, &tv) != 0 && errno != EINTR)
        {
            return;
        }

        // subtract what actually passed, ignoring backwards clock jumps
        const int64_t now = get_performance_counter();
        if (now > then)
        {
            ns -= (now - then) * ns_per_tick;
        }
        then = now;
    }

#endif // HAVE_NANOSLEEP
}

//=============================================================================
// Datetime
//=============================================================================

success_info time_to_datetime(time::time_point t, bool local, time::datetime_fields& out)
{
    const int64_t total = t.time_since_epoch().as_nanoseconds();
    int64_t seconds = total / time::nanoseconds_per_second;
    int64_t ns = total % time::nanoseconds_per_second;

    // floor, so times before 1970 get a nanosecond in [0, 1e9)
    if (ns < 0)
    {
        ns += time::nanoseconds_per_second;
        --seconds;
    }

    const time_t value = static_cast<time_t>(seconds);
    if (static_cast<int64_t>(value) != seconds)
    {
        return fail_with(err::out_of_range); // 32-bit time_t
    }

    struct tm result{};

    if (local)
    {
#if defined(HAVE_LOCALTIME_R)
        // localtime_r is not required to reread the time zone
        ::tzset();

        if (!::localtime_r(&value, &result))
        {
            return fail();
        }
#else
        // not thread safe
        const struct tm* tm = ::localtime(&value);
        if (!tm)
        {
            return fail();
        }
        result = *tm;
#endif // HAVE_LOCALTIME_R
    }
    else
    {
#if defined(HAVE_GMTIME_R)
        if (!::gmtime_r(&value, &result))
        {
            return fail();
        }
#else
        // not thread safe
        const struct tm* tm = ::gmtime(&value);
        if (!tm)
        {
            return fail();
        }
        result = *tm;
#endif // HAVE_GMTIME_R
    }

    out.year = result.tm_year + 1900;
    out.month = result.tm_mon + 1;
    out.day = result.tm_mday;
    out.hour = result.tm_hour;
    out.minute = result.tm_min;
    out.second = result.tm_sec < 60 ? result.tm_sec : 59; // no leap seconds
    out.nanosecond = static_cast<int32_t>(ns);
    out.utc_offset_seconds = local ? static_cast<int32_t>(result.tm_gmtoff) : 0;

    return success_info{};
}

} // namespace os
} // namespace vx
