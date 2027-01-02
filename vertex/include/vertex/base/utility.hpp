#pragma once

#include <utility> // swap

namespace vx {

using std::forward;
using std::move;
using std::swap;

//=========================================================================

struct in_place_t
{
    explicit in_place_t() = default;
};

template <typename T>
struct in_place_type_t
{
    explicit in_place_type_t() = default;
};

template <std::size_t I>
struct in_place_index_t
{
    explicit in_place_index_t() = default;
};

//=========================================================================

// Relaxed constexpr (multiple statements) needs C++14. MSVC 15.5 and earlier
// ICE on it even in C++14 mode (per Boost.Config), so require 1915+.
#if defined(_MSC_VER) && !defined(__clang__)
    #if defined(_MSVC_LANG) && _MSVC_LANG >= 201402L && _MSC_VER >= 1915
        #define VX_EXCHANGE_CONSTEXPR constexpr
    #else
        #define VX_EXCHANGE_CONSTEXPR
    #endif
#elif __cplusplus >= 201402L
    #define VX_EXCHANGE_CONSTEXPR constexpr
#else
    #define VX_EXCHANGE_CONSTEXPR
#endif

template <typename T, typename U = T>
VX_EXCHANGE_CONSTEXPR T exchange(T& t, U&& u)
{
    T v = vx::move(t);
    t = vx::forward<U>(u);
    return v;
}

//=========================================================================

template <typename T>
constexpr const T& as_const(T& t) noexcept
{
    return t;
}

// Binding a const reference to a temporary here would dangle.
template <typename T>
void as_const(const T&&) = delete;

//=========================================================================

// Returns the first argument, discarding the rest. Useful for pack expansion tricks.
template <typename T, typename... Args>
constexpr T&& extract_first(T&& first, Args&&...) noexcept
{
    return static_cast<T&&>(first);
}

} // namespace vx
