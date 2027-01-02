#pragma once

#include "vertex/std/time/time.hpp"

namespace vx {
namespace time {

// Measures time, like a stopwatch
class timer
{
public:

    // starts from zero, also if it is already running
    void start()
    {
        m_running = true;
        m_start = get_ticks();
    }

    // keeps the elapsed time. Does nothing if it is not running.
    void stop()
    {
        m_elapsed = elapsed();
        m_running = false;
    }

    // Starts from zero, and returns the time until now. Nothing is lost between the two, so
    // this can measure one frame after the other.
    duration restart()
    {
        const duration now = get_ticks();
        const duration result = m_running ? now - m_start : m_elapsed;
        m_running = true;
        m_start = now;
        return result;
    }

    bool is_running() const noexcept
    {
        return m_running;
    }

    // zero if it was never started
    duration elapsed() const
    {
        return m_running ? get_ticks() - m_start : m_elapsed;
    }

private:

    duration m_start;
    duration m_elapsed;
    bool m_running = false;
};

} // namespace time
} // namespace vx
