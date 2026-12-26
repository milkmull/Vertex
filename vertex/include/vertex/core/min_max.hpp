#pragma once

// min, max and clamp using operator<. No dependencies.
// Comparator and range forms are in vertex/core/algorithm/minmax.hpp.

namespace vx {

// min(a, b, c, ...): any number of arguments, compared with operator<.
// Ties return the earliest argument.
template <typename T>
constexpr const T& min(const T& a) noexcept
{
    return a;
}

template <typename T>
constexpr const T& min(const T& a, const T& b) noexcept(noexcept(b < a))
{
    return (b < a) ? b : a;
}

template <typename T, typename... Rest>
constexpr const T& min(const T& a, const T& b, const T& c, const Rest&... rest) noexcept(noexcept(b < a))
{
    return vx::min(vx::min(a, b), c, rest...);
}

// max(a, b, c, ...): any number of arguments, compared with operator<.
// Ties return the earliest argument.
template <typename T>
constexpr const T& max(const T& a) noexcept
{
    return a;
}

template <typename T>
constexpr const T& max(const T& a, const T& b) noexcept(noexcept(a < b))
{
    return (a < b) ? b : a;
}

template <typename T, typename... Rest>
constexpr const T& max(const T& a, const T& b, const T& c, const Rest&... rest) noexcept(noexcept(a < b))
{
    return vx::max(vx::max(a, b), c, rest...);
}

template <typename T>
constexpr const T& clamp(const T& value, const T& low, const T& high) noexcept(noexcept(value < low) && noexcept(high < value))
{
    return (value < low) ? low : ((high < value) ? high : value);
}

} // namespace vx
