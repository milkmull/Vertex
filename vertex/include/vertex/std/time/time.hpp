#pragma once

#include "vertex/base/error/expected.hpp"
#include "vertex/base/time/datetime.hpp"
#include "vertex/base/time/duration.hpp"
#include "vertex/base/time/time_point.hpp"
#include "vertex/config/export.hpp"
#include "vertex/cpu/pause.hpp"
#include "vertex/os/time.hpp"

namespace vx {
namespace time {

//=============================================================================
// current time
//=============================================================================

// The time of day. Can jump when the clock is set, so don't use it to measure: see get_ticks.
inline time_point system_time()
{
    return os::system_time();
}

namespace detail {

constexpr int64_t counter_to_nanoseconds(int64_t counter, int64_t frequency) noexcept
{
    // The usual ones, without a division: that would take as long as reading the counter
#if defined(VX_OS_WINDOWS)
    if (frequency == 10000000) // nearly always
    {
        return counter * 100;
    }
#else
    if (frequency == nanoseconds_per_second)
    {
        return counter;
    }
#endif

    // in two parts, because counter * nanoseconds_per_second can be out of range
    return counter / frequency * nanoseconds_per_second +
        counter % frequency * nanoseconds_per_second / frequency;
}

} // namespace detail

#if defined(VX_TICKS_FROM_ZERO)

// The time since the first call, with the best precision that there is. Never goes back.
//
// The start is kept in the library, so if that is a DLL then
// everything that uses it shares the same start.
//
// If the library was built with VX_TICKS_FROM_ZERO off, this is the time since some point that
// the system chose, usually when it started. It is the same for every program.
VX_API duration get_ticks();

#else

inline duration get_ticks() noexcept
{
    return nanoseconds(detail::counter_to_nanoseconds(os::get_performance_counter(), os::get_performance_frequency()));
}

#endif // VX_TICKS_FROM_ZERO

//=============================================================================
// conversion
//=============================================================================

// In the time zone of the system. For utc there is to_utc, and datetime::to_time_point for
// the way back.
inline expected<datetime, os::error_info> to_local(const time_point& t)
{
    datetime_fields fields;
    if (const os::error_info e = os::time_to_local(t, fields))
    {
        return unexpected<os::error_info>{ e };
    }

    return datetime(fields);
}

//=============================================================================
// sleep
//=============================================================================

// Never wakes early. Sleeps forever if d is negative.
inline void sleep(duration d)
{
    os::sleep(d);
}

// Based on: https://github.com/libsdl-org/SDL/blob/main/src/timer/SDL_timer.c#L664
//
// Sleeps for d, and is usually late by less than a microsecond, where sleep can be late by half
// a millisecond or more. For that it keeps the cpu busy for the last part, which is about 1 ms.
// Meant for things like limiting the frame rate.
//
// Returns immediately if d is not positive, unlike sleep.
inline void sleep_precise(duration d)
{
    duration current = get_ticks();
    const duration target = current + d;

    // The shortest sleep that is a real one on every system
    constexpr duration short_sleep = milliseconds(1);

    // The longest that a short sleep took so far. Windows wakes up on a grid of half a
    // millisecond, so start with that much over.
    duration max_sleep = microseconds(1500);

    // Sleep in small steps, for as long as even the longest one would not be too late
    while (current + max_sleep < target)
    {
        sleep(short_sleep);

        const duration now = get_ticks();
        const duration elapsed = now - current;
        if (elapsed > max_sleep)
        {
            max_sleep = elapsed;
        }
        current = now;
    }

    // Spin for the rest. One more sleep that is shorter would save some of this, but it wakes
    // up on the same grid, so it is often too late.
    while (current < target)
    {
        cpu::pause();
        current = get_ticks();
    }
}

} // namespace time
} // namespace vx
