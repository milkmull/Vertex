#pragma once

#include "vertex/base/limits.hpp"
#include "vertex/core/time/duration.hpp"

namespace vx {
namespace time {

//=============================================================================
// time_point
//=============================================================================

/**
 * @brief Represents a point in time, stored as a duration since the Unix epoch
 * (1970-01-01T00:00:00Z).
 *
 * Unlike duration, a time_point can only be shifted by a duration, and two
 * time_points can only be subtracted to produce a duration.
 */
class time_point
{
public:

    constexpr time_point() noexcept = default;

    /**
     * @brief Constructs a time_point from a duration since the Unix epoch.
     */
    constexpr explicit time_point(duration since_epoch) noexcept
        : m_since_epoch(since_epoch)
    {}

    /**
     * @brief Gets the duration since the Unix epoch.
     */
    constexpr duration time_since_epoch() const noexcept
    {
        return m_since_epoch;
    }

    //=============================================================================
    // comparison operators
    //=============================================================================

    friend constexpr bool operator==(const time_point& lhs, const time_point& rhs) noexcept
    {
        return lhs.m_since_epoch == rhs.m_since_epoch;
    }

    friend constexpr bool operator!=(const time_point& lhs, const time_point& rhs) noexcept
    {
        return !(lhs == rhs);
    }

    friend constexpr bool operator<(const time_point& lhs, const time_point& rhs) noexcept
    {
        return lhs.m_since_epoch < rhs.m_since_epoch;
    }

    friend constexpr bool operator>(const time_point& lhs, const time_point& rhs) noexcept
    {
        return lhs.m_since_epoch > rhs.m_since_epoch;
    }

    friend constexpr bool operator<=(const time_point& lhs, const time_point& rhs) noexcept
    {
        return lhs.m_since_epoch <= rhs.m_since_epoch;
    }

    friend constexpr bool operator>=(const time_point& lhs, const time_point& rhs) noexcept
    {
        return lhs.m_since_epoch >= rhs.m_since_epoch;
    }

    //=============================================================================
    // arithmetic operators
    //=============================================================================

    // time_point + duration -> time_point

    friend constexpr time_point operator+(const time_point& lhs, const duration& rhs) noexcept
    {
        return time_point(lhs.m_since_epoch + rhs);
    }

    friend constexpr time_point operator+(const duration& lhs, const time_point& rhs) noexcept
    {
        return time_point(lhs + rhs.m_since_epoch);
    }

    // time_point - duration -> time_point

    friend constexpr time_point operator-(const time_point& lhs, const duration& rhs) noexcept
    {
        return time_point(lhs.m_since_epoch - rhs);
    }

    // time_point - time_point -> duration

    friend constexpr duration operator-(const time_point& lhs, const time_point& rhs) noexcept
    {
        return lhs.m_since_epoch - rhs.m_since_epoch;
    }

    constexpr time_point& operator+=(const duration& rhs) noexcept
    {
        m_since_epoch += rhs;
        return *this;
    }

    constexpr time_point& operator-=(const duration& rhs) noexcept
    {
        m_since_epoch -= rhs;
        return *this;
    }

    //=============================================================================
    // swap
    //=============================================================================

    constexpr void swap(time_point& other) noexcept
    {
        m_since_epoch.swap(other.m_since_epoch);
    }

private:

    duration m_since_epoch;
};

inline constexpr void swap(time_point& lhs, time_point& rhs) noexcept
{
    lhs.swap(rhs);
}

} // namespace time
//=============================================================================
// hashing
//=============================================================================

template <>
struct hash<time::time_point>
{
    using is_avalanching = void;

    hash_t operator()(const time::time_point& t) const noexcept
    {
        return hash<time::duration>()(t.time_since_epoch());
    }
};

} // namespace vx

namespace std {

//=============================================================================
// numeric_limits
//=============================================================================

template <>
class numeric_limits<vx::time::time_point> : public numeric_limits<int64_t>
{
    using time_point = vx::time::time_point;

public:

    static constexpr time_point min() noexcept
    { return time_point(vx::time::min()); }
    static constexpr time_point max() noexcept
    { return time_point(vx::time::max()); }
    static constexpr time_point lowest() noexcept
    { return time_point(vx::time::min()); }

    static constexpr time_point epsilon() noexcept
    { return time_point(); }
    static constexpr time_point round_error() noexcept
    { return time_point(); }
    static constexpr time_point infinity() noexcept
    { return time_point(); }
    static constexpr time_point quiet_NaN() noexcept
    { return time_point(); }
    static constexpr time_point signaling_NaN() noexcept
    { return time_point(); }
    static constexpr time_point denorm_min() noexcept
    { return time_point(); }
};

} // namespace std
