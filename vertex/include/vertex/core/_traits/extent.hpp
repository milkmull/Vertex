#pragma once

#include "vertex/core/types.hpp"
#include "vertex/core/_traits/integral_constant.hpp"

namespace vx {
namespace traits {

namespace detail {

template <class T, size_t N>
struct extent_impl
{
    static constexpr size_t value = 0;
};

//==============================================================================

template <class T, size_t R, size_t N>
struct extent_impl<T[R], N>
{
    static constexpr size_t value = extent_impl<T, N - 1>::value;
};

template <class T, size_t R, size_t N>
struct extent_impl<const T[R], N>
{
    static constexpr size_t value = extent_impl<T, N - 1>::value;
};

template <class T, size_t R, size_t N>
struct extent_impl<volatile T[R], N>
{
    static constexpr size_t value = extent_impl<T, N - 1>::value;
};

template <class T, size_t R, size_t N>
struct extent_impl<const volatile T[R], N>
{
    static constexpr size_t value = extent_impl<T, N - 1>::value;
};

//==============================================================================

template <class T, size_t R>
struct extent_impl<T[R], 0>
{
    static constexpr size_t value = R;
};

template <class T, size_t R>
struct extent_impl<const T[R], 0>
{
    static constexpr size_t value = R;
};

template <class T, size_t R>
struct extent_impl<volatile T[R], 0>
{
    static constexpr size_t value = R;
};

template <class T, size_t R>
struct extent_impl<const volatile T[R], 0>
{
    static constexpr size_t value = R;
};

//==============================================================================

template <class T, size_t N>
struct extent_impl<T[], N>
{
    static constexpr size_t value = extent_impl<T, N - 1>::value;
};

template <class T, size_t N>
struct extent_impl<const T[], N>
{
    static constexpr size_t value = extent_impl<T, N - 1>::value;
};

template <class T, size_t N>
struct extent_impl<volatile T[], N>
{
    static constexpr size_t value = extent_impl<T, N - 1>::value;
};

template <class T, size_t N>
struct extent_impl<const volatile T[], N>
{
    static constexpr size_t value = extent_impl<T, N - 1>::value;
};

//==============================================================================

template <class T>
struct extent_impl<T[], 0>
{
    static constexpr size_t value = 0;
};

template <class T>
struct extent_impl<const T[], 0>
{
    static constexpr size_t value = 0;
};

template <class T>
struct extent_impl<volatile T[], 0>
{
    static constexpr size_t value = 0;
};

template <class T>
struct extent_impl<const volatile T[], 0>
{
    static constexpr size_t value = 0;
};

} // namespace detail

//==============================================================================

template <class T, size_t N = 0>
struct extent : public integral_constant<size_t, extent_impl<T, N>::value>
{
};

} // namespace traits
} // namespace vx
