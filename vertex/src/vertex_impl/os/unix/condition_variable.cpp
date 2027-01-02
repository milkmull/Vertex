#include "vertex/os/condition_variable.hpp"

#include <errno.h>
#include <time.h>

#include "vertex_impl/os/failure.hpp"

namespace vx {
namespace os {
namespace condition_variable {

// pthread functions return the error instead of setting errno
static success_info check(int error) noexcept
{
    if (error == 0)
    {
        return success_info{};
    }

    errno = error;
    return fail();
}

success_info create(condition_variable_data& c)
{
#if defined(VX_OS_APPLE)

    // has no clock to set, but can wait for a relative time instead
    return check(::pthread_cond_init(&c._handle, nullptr));

#else

    pthread_condattr_t attr;
    int error = ::pthread_condattr_init(&attr);
    if (error != 0)
    {
        return check(error);
    }

    // The default is the time of day. A timeout must not change when the user sets the clock.
    error = ::pthread_condattr_setclock(&attr, CLOCK_MONOTONIC);
    if (error == 0)
    {
        error = ::pthread_cond_init(&c._handle, &attr);
    }

    ::pthread_condattr_destroy(&attr);
    return check(error);

#endif
}

void destroy(condition_variable_data& c) noexcept
{
    ::pthread_cond_destroy(&c._handle);
}

success_info wait(condition_variable_data& c, mutex::mutex_data& m)
{
    return check(::pthread_cond_wait(&c._handle, mutex::get_native_handle(m)));
}

wait_result wait_for(condition_variable_data& c, mutex::mutex_data& m, time::duration d)
{
    // Waking early is allowed, so a limit is fine. This one is over 3 years, and keeps the
    // time below in range for a 32-bit time_t for as long as the clock itself is.
    constexpr int64_t max_seconds = 100000000;

    const int64_t total = d.is_positive() ? d.as_nanoseconds() : 0;
    int64_t seconds = total / time::nanoseconds_per_second;
    int64_t ns = total % time::nanoseconds_per_second;

    const bool limited = seconds > max_seconds;
    if (limited)
    {
        seconds = max_seconds;
    }

    struct timespec ts{};

#if defined(VX_OS_APPLE)

    ts.tv_sec = static_cast<time_t>(seconds);
    ts.tv_nsec = static_cast<long>(ns);
    const int error = ::pthread_cond_timedwait_relative_np(&c._handle, mutex::get_native_handle(m), &ts);

#else

    if (::clock_gettime(CLOCK_MONOTONIC, &ts) != 0)
    {
        return wait_result::failed;
    }

    ns += ts.tv_nsec;
    if (ns >= time::nanoseconds_per_second)
    {
        ns -= time::nanoseconds_per_second;
        ++seconds;
    }
    ts.tv_sec = static_cast<time_t>(ts.tv_sec + seconds);
    ts.tv_nsec = static_cast<long>(ns);
    const int error = ::pthread_cond_timedwait(&c._handle, mutex::get_native_handle(m), &ts);

#endif

    if (error == ETIMEDOUT)
    {
        return limited ? wait_result::woken : wait_result::timed_out;
    }

    return error == 0 ? wait_result::woken : wait_result::failed;
}

void notify_one(condition_variable_data& c) noexcept
{
    ::pthread_cond_signal(&c._handle);
}

void notify_all(condition_variable_data& c) noexcept
{
    ::pthread_cond_broadcast(&c._handle);
}

} // namespace condition_variable
} // namespace os
} // namespace vx
