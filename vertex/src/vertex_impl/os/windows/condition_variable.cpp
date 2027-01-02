#include "vertex/os/condition_variable.hpp"

#include "vertex_impl/os/failure.hpp"
#include "vertex_impl/os/windows/windows.hpp"

namespace vx {
namespace os {

static_assert(sizeof(native_condition_variable_handle) == sizeof(CONDITION_VARIABLE), "CONDITION_VARIABLE mirror has the wrong size");
static_assert(alignof(native_condition_variable_handle) == alignof(CONDITION_VARIABLE), "CONDITION_VARIABLE mirror has the wrong alignment");

namespace condition_variable {

static PCONDITION_VARIABLE native(condition_variable_data& c) noexcept
{
    return reinterpret_cast<PCONDITION_VARIABLE>(&c._handle);
}

static PSRWLOCK native(mutex::mutex_data& m) noexcept
{
    return reinterpret_cast<PSRWLOCK>(mutex::get_native_handle(m));
}

success_info create(condition_variable_data& c)
{
    ::InitializeConditionVariable(native(c));
    return success_info{};
}

void destroy(condition_variable_data&) noexcept
{
    // a CONDITION_VARIABLE holds no resources
}

success_info wait(condition_variable_data& c, mutex::mutex_data& m)
{
    if (!::SleepConditionVariableSRW(native(c), native(m), INFINITE, 0))
    {
        return fail();
    }

    return success_info{};
}

wait_result wait_for(condition_variable_data& c, mutex::mutex_data& m, time::duration d)
{
    // Waking early is allowed, so a limit is fine. The highest value means no timeout.
    constexpr int64_t max_ms = static_cast<int64_t>(MAXDWORD) - 1;

    // round up, so that it is never too short
    const int64_t total = d.is_positive() ? d.as_nanoseconds() : 0;
    const int64_t ms = total / time::nanoseconds_per_millisecond + (total % time::nanoseconds_per_millisecond != 0 ? 1 : 0);
    const bool limited = ms > max_ms;

    if (::SleepConditionVariableSRW(native(c), native(m), static_cast<DWORD>(limited ? max_ms : ms), 0))
    {
        return wait_result::woken;
    }
    if (::GetLastError() == ERROR_TIMEOUT)
    {
        return limited ? wait_result::woken : wait_result::timed_out;
    }

    return wait_result::failed;
}

void notify_one(condition_variable_data& c) noexcept
{
    ::WakeConditionVariable(native(c));
}

void notify_all(condition_variable_data& c) noexcept
{
    ::WakeAllConditionVariable(native(c));
}

} // namespace condition_variable
} // namespace os
} // namespace vx
