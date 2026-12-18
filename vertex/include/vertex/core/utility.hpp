#pragma once

#include <utility>

namespace vx {

using std::forward;
using std::move;
using std::swap;

template <typename T, typename U = T>
constexpr T exchange(T& t, U&& u)
{
    T v = std::move(t);
    t = std::forward<U>(u);
    return v;
}

template <typename T>
constexpr T max(T a)
{
    return a;
}

template <typename T, typename... Rest>
constexpr T max(T a, T b, Rest... rest)
{
    return max<T>((a < b ? b : a), rest...);
}

template <typename T>
constexpr T min(T a)
{
    return a;
}

template <typename T, typename... Rest>
constexpr T min(T a, T b, Rest... rest)
{
    return min<T>((b < a ? b : a), rest...);
}

template <typename T>
constexpr T clamp(T value, T lo, T hi)
{
    return value < lo ? lo : (hi < value ? hi : value);
}

} // namespace vx
