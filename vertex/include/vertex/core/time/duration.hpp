#pragma once

#include "vertex/base/error/expected.hpp"
#include "vertex/base/limits.hpp"
#include "vertex/base/requires.hpp"
#include "vertex/base/traits/is_arithmetic.hpp"
#include "vertex/base/traits/is_floating_point.hpp"
#include "vertex/base/traits/is_integral.hpp"
#include "vertex/base/types.hpp"
#include "vertex/core/functional/hash.hpp"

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
 *
 * Arithmetic is not checked for overflow or division by zero. Floating point
 * results are truncated toward zero and must be finite and fit in int64_t.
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
    constexpr void reset() noexcept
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

    // Scaling by a scalar. Integral scalars are converted to int64_t, floating
    // point scalars are computed in double and truncated to whole nanoseconds.

    template <typename T, VX_REQUIRES(traits::is_integral<T>::value)>
    friend constexpr duration operator*(const duration& lhs, T rhs) noexcept
    {
        return duration(lhs.m_count * static_cast<int64_t>(rhs));
    }

    template <typename T, VX_REQUIRES(traits::is_floating_point<T>::value)>
    friend constexpr duration operator*(const duration& lhs, T rhs) noexcept
    {
        return duration(static_cast<int64_t>(static_cast<double>(lhs.m_count) * static_cast<double>(rhs)));
    }

    template <typename T, VX_REQUIRES(traits::is_integral<T>::value)>
    friend constexpr duration operator/(const duration& lhs, T rhs) noexcept
    {
        return duration(lhs.m_count / static_cast<int64_t>(rhs));
    }

    template <typename T, VX_REQUIRES(traits::is_floating_point<T>::value)>
    friend constexpr duration operator/(const duration& lhs, T rhs) noexcept
    {
        return duration(static_cast<int64_t>(static_cast<double>(lhs.m_count) / static_cast<double>(rhs)));
    }

    template <typename T, VX_REQUIRES(traits::is_arithmetic<T>::value)>
    friend constexpr duration operator*(T lhs, const duration& rhs) noexcept
    {
        return rhs * lhs;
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
        return *this = *this * rhs;
    }

    template <typename T, VX_REQUIRES(traits::is_arithmetic<T>::value)>
    constexpr duration& operator/=(T rhs) noexcept
    {
        return *this = *this / rhs;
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
 * @brief Creates the largest representable duration.
 */
inline constexpr duration max() noexcept
{
    return duration(INT64_MAX);
}

/**
 * @brief Creates the smallest representable duration.
 */
inline constexpr duration min() noexcept
{
    return duration(INT64_MIN);
}

//=============================================================================
// unit factory functions
//=============================================================================

template <typename T, VX_REQUIRES(traits::is_integral<T>::value)>
inline constexpr duration nanoseconds(T ns) noexcept
{
    return duration(static_cast<int64_t>(ns));
}

template <typename T, VX_REQUIRES(traits::is_floating_point<T>::value)>
inline constexpr duration nanoseconds(T ns) noexcept
{
    return duration(static_cast<int64_t>(static_cast<double>(ns)));
}

template <typename T, VX_REQUIRES(traits::is_integral<T>::value)>
inline constexpr duration microseconds(T us) noexcept
{
    return duration(static_cast<int64_t>(us) * 1000ll);
}

template <typename T, VX_REQUIRES(traits::is_floating_point<T>::value)>
inline constexpr duration microseconds(T us) noexcept
{
    return duration(static_cast<int64_t>(static_cast<double>(us) * 1000.0));
}

template <typename T, VX_REQUIRES(traits::is_integral<T>::value)>
inline constexpr duration milliseconds(T ms) noexcept
{
    return duration(static_cast<int64_t>(ms) * 1000000ll);
}

template <typename T, VX_REQUIRES(traits::is_floating_point<T>::value)>
inline constexpr duration milliseconds(T ms) noexcept
{
    return duration(static_cast<int64_t>(static_cast<double>(ms) * 1000000.0));
}

template <typename T, VX_REQUIRES(traits::is_integral<T>::value)>
inline constexpr duration seconds(T s) noexcept
{
    return duration(static_cast<int64_t>(s) * 1000000000ll);
}

template <typename T, VX_REQUIRES(traits::is_floating_point<T>::value)>
inline constexpr duration seconds(T s) noexcept
{
    return duration(static_cast<int64_t>(static_cast<double>(s) * 1000000000.0));
}

template <typename T, VX_REQUIRES(traits::is_integral<T>::value)>
inline constexpr duration minutes(T m) noexcept
{
    return duration(static_cast<int64_t>(m) * 60000000000ll);
}

template <typename T, VX_REQUIRES(traits::is_floating_point<T>::value)>
inline constexpr duration minutes(T m) noexcept
{
    return duration(static_cast<int64_t>(static_cast<double>(m) * 60000000000.0));
}

template <typename T, VX_REQUIRES(traits::is_integral<T>::value)>
inline constexpr duration hours(T h) noexcept
{
    return duration(static_cast<int64_t>(h) * 3600000000000ll);
}

template <typename T, VX_REQUIRES(traits::is_floating_point<T>::value)>
inline constexpr duration hours(T h) noexcept
{
    return duration(static_cast<int64_t>(static_cast<double>(h) * 3600000000000.0));
}

//=============================================================================
// unit constants
//=============================================================================

constexpr int64_t milliseconds_per_second = seconds(1).as_milliseconds();
constexpr int64_t microseconds_per_second = seconds(1).as_microseconds();
constexpr int64_t nanoseconds_per_second = seconds(1).as_nanoseconds();
constexpr int64_t nanoseconds_per_millisecond = milliseconds(1).as_nanoseconds();

constexpr int64_t seconds_per_minute = minutes(1).as_seconds();
constexpr int64_t seconds_per_hour = hours(1).as_seconds();
constexpr int64_t seconds_per_day = seconds_per_hour * 24;

} // namespace time
//=============================================================================
// hashing
//=============================================================================

template <>
struct hash<time::duration>
{
    using is_avalanching = void;

    hash_t operator()(const time::duration& d) const noexcept
    {
        return hash<int64_t>()(d.as_nanoseconds());
    }
};

} // namespace vx

namespace std {

//=============================================================================
// numeric_limits
//=============================================================================

template <>
class numeric_limits<vx::time::duration> : public numeric_limits<int64_t>
{
    using duration = vx::time::duration;

public:

    static constexpr duration min() noexcept
    { return vx::time::min(); }
    static constexpr duration max() noexcept
    { return vx::time::max(); }
    static constexpr duration lowest() noexcept
    { return vx::time::min(); }

    static constexpr duration epsilon() noexcept
    { return duration(); }
    static constexpr duration round_error() noexcept
    { return duration(); }
    static constexpr duration infinity() noexcept
    { return duration(); }
    static constexpr duration quiet_NaN() noexcept
    { return duration(); }
    static constexpr duration signaling_NaN() noexcept
    { return duration(); }
    static constexpr duration denorm_min() noexcept
    { return duration(); }
};

} // namespace std
