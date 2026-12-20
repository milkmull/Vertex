#pragma once

#include "vertex/core/expected.hpp"
#include "vertex/core/requires.hpp"
#include "vertex/core/traits/is_arithmetic.hpp"
#include "vertex/core/types.hpp"

namespace vx {
namespace time {

//=============================================================================
// duration
//=============================================================================

/**
 * @brief Represents a span of time (stored in nanoseconds).
 *
 * The duration class stores a signed time span in nanoseconds and provides
 * methods to convert between different time units, such as microseconds,
 * milliseconds, seconds, minutes, and hours.
 */
class duration
{
public:

    constexpr duration() noexcept = default;

    /**
     * @brief Constructs a duration from nanoseconds.
     *
     * @param ns The number of nanoseconds.
     */
    constexpr explicit duration(int64_t ns) noexcept : m_count(ns)
    {}

    /**
     * @brief Resets the duration to zero.
     */
    constexpr void zero() noexcept
    {
        m_count = 0;
    }

    /**
     * @brief Checks if the duration is zero.
     */
    constexpr bool is_zero() const noexcept
    {
        return m_count == 0;
    }
    constexpr explicit operator bool() const noexcept
    {
        return !is_zero();
    }

    constexpr bool is_positive() const noexcept
    {
        return m_count > 0;
    }
    constexpr bool is_negative() const noexcept
    {
        return m_count < 0;
    }

    //=============================================================================
    // integer conversions (truncating)
    //=============================================================================

    constexpr int64_t as_nanoseconds() const noexcept
    {
        return m_count;
    }

    constexpr int64_t as_microseconds() const noexcept
    {
        return m_count / 1000ll;
    }

    constexpr int64_t as_milliseconds() const noexcept
    {
        return m_count / 1000000ll;
    }

    constexpr int64_t as_seconds() const noexcept
    {
        return m_count / 1000000000ll;
    }

    constexpr int64_t as_minutes() const noexcept
    {
        return m_count / 60000000000ll;
    }

    constexpr int64_t as_hours() const noexcept
    {
        return m_count / 3600000000000ll;
    }

    //=============================================================================
    // floating point conversions
    //=============================================================================

    constexpr double as_float_nanoseconds() const noexcept
    {
        return static_cast<double>(m_count);
    }

    constexpr double as_float_microseconds() const noexcept
    {
        return static_cast<double>(m_count) / 1000.0;
    }

    constexpr double as_float_milliseconds() const noexcept
    {
        return static_cast<double>(m_count) / 1000000.0;
    }

    constexpr double as_float_seconds() const noexcept
    {
        return static_cast<double>(m_count) / 1000000000.0;
    }

    constexpr double as_float_minutes() const noexcept
    {
        return static_cast<double>(m_count) / 60000000000.0;
    }

    constexpr double as_float_hours() const noexcept
    {
        return static_cast<double>(m_count) / 3600000000000.0;
    }

    //=============================================================================
    // comparison operators
    //=============================================================================

    friend constexpr bool operator==(const duration& lhs, const duration& rhs) noexcept
    {
        return lhs.m_count == rhs.m_count;
    }

    friend constexpr bool operator!=(const duration& lhs, const duration& rhs) noexcept
    {
        return !(lhs == rhs);
    }

    friend constexpr bool operator<(const duration& lhs, const duration& rhs) noexcept
    {
        return lhs.m_count < rhs.m_count;
    }

    friend constexpr bool operator>(const duration& lhs, const duration& rhs) noexcept
    {
        return lhs.m_count > rhs.m_count;
    }

    friend constexpr bool operator<=(const duration& lhs, const duration& rhs) noexcept
    {
        return lhs.m_count <= rhs.m_count;
    }

    friend constexpr bool operator>=(const duration& lhs, const duration& rhs) noexcept
    {
        return lhs.m_count >= rhs.m_count;
    }

    //=============================================================================
    // unary operators
    //=============================================================================

    constexpr duration operator+() const noexcept
    {
        return duration(+m_count);
    }

    constexpr duration operator-() const noexcept
    {
        return duration(-m_count);
    }

    //=============================================================================
    // binary arithmetic operators
    //=============================================================================

    friend constexpr duration operator+(const duration& lhs, const duration& rhs) noexcept
    {
        return duration(lhs.m_count + rhs.m_count);
    }

    friend constexpr duration operator-(const duration& lhs, const duration& rhs) noexcept
    {
        return duration(lhs.m_count - rhs.m_count);
    }

    // Scaling by a scalar. Floating point scalars are computed in floating
    // point and truncated back to whole nanoseconds.

    template <typename T, VX_REQUIRES(traits::is_arithmetic<T>::value)>
    friend constexpr duration operator*(const duration& lhs, T rhs) noexcept
    {
        return duration(static_cast<int64_t>(lhs.m_count * rhs));
    }

    template <typename T, VX_REQUIRES(traits::is_arithmetic<T>::value)>
    friend constexpr duration operator*(T lhs, const duration& rhs) noexcept
    {
        return duration(static_cast<int64_t>(lhs * rhs.m_count));
    }

    template <typename T, VX_REQUIRES(traits::is_arithmetic<T>::value)>
    friend constexpr duration operator/(const duration& lhs, T rhs) noexcept
    {
        return duration(static_cast<int64_t>(lhs.m_count / rhs));
    }

    // duration / duration is a dimensionless ratio, not a duration
    friend constexpr int64_t operator/(const duration& lhs, const duration& rhs) noexcept
    {
        return lhs.m_count / rhs.m_count;
    }

    friend constexpr duration operator%(const duration& lhs, const duration& rhs) noexcept
    {
        return duration(lhs.m_count % rhs.m_count);
    }

    //=============================================================================
    // compound assignment operators
    //=============================================================================

    constexpr duration& operator+=(const duration& rhs) noexcept
    {
        m_count += rhs.m_count;
        return *this;
    }

    constexpr duration& operator-=(const duration& rhs) noexcept
    {
        m_count -= rhs.m_count;
        return *this;
    }

    template <typename T, VX_REQUIRES(traits::is_arithmetic<T>::value)>
    constexpr duration& operator*=(T rhs) noexcept
    {
        m_count = static_cast<int64_t>(m_count * rhs);
        return *this;
    }

    template <typename T, VX_REQUIRES(traits::is_arithmetic<T>::value)>
    constexpr duration& operator/=(T rhs) noexcept
    {
        m_count = static_cast<int64_t>(m_count / rhs);
        return *this;
    }

    constexpr duration& operator%=(const duration& rhs) noexcept
    {
        m_count %= rhs.m_count;
        return *this;
    }

    //=============================================================================
    // swap
    //=============================================================================

    constexpr void swap(duration& other) noexcept
    {
        const int64_t tmp = m_count;
        m_count = other.m_count;
        other.m_count = tmp;
    }

private:

    int64_t m_count = 0; // nanoseconds
};

inline constexpr void swap(duration& lhs, duration& rhs) noexcept
{
    lhs.swap(rhs);
}

//=============================================================================
// special values
//=============================================================================

/**
 * @brief Creates a duration of zero nanoseconds.
 */
inline constexpr duration zero() noexcept
{
    return duration(0);
}

/**
 * @brief Creates the largest representable duration (INT64_MAX nanoseconds).
 */
inline constexpr duration max() noexcept
{
    return duration(INT64_MAX);
}

/**
 * @brief Creates the smallest representable duration (INT64_MIN nanoseconds).
 */
inline constexpr duration min() noexcept
{
    return duration(INT64_MIN);
}

//=============================================================================
// unit factory functions
//=============================================================================

inline constexpr duration nanoseconds(int64_t ns) noexcept
{
    return duration(ns);
}

inline constexpr duration microseconds(int64_t us) noexcept
{
    return duration(us * 1000ll);
}

inline constexpr duration milliseconds(int64_t ms) noexcept
{
    return duration(ms * 1000000ll);
}

inline constexpr duration seconds(int64_t s) noexcept
{
    return duration(s * 1000000000ll);
}

inline constexpr duration minutes(int64_t m) noexcept
{
    return duration(m * 60000000000ll);
}

inline constexpr duration hours(int64_t h) noexcept
{
    return duration(h * 3600000000000ll);
}

//=============================================================================
// unit constants
//=============================================================================

enum : int64_t
{
    milliseconds_per_second = seconds(1).as_milliseconds(),
    microseconds_per_second = seconds(1).as_microseconds(),
    nanoseconds_per_second = seconds(1).as_nanoseconds(),
    nanoseconds_per_millisecond = milliseconds(1).as_nanoseconds(),

    seconds_per_minute = minutes(1).as_seconds(),
    seconds_per_hour = hours(1).as_seconds(),
    seconds_per_day = seconds_per_hour * 24
};

} // namespace time
} // namespace vx
