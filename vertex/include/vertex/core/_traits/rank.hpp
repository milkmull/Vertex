#pragma once

#include "vertex/core/types.hpp"
#include "vertex/core/_traits/integral_constant.hpp"

namespace vx {
namespace traits {

namespace detail {

template <class T, size_t N>
struct rank_impl
{
    static constexpr size_t value = N;
};

//==============================================================================

template <class T, size_t R, size_t N>
struct rank_impl<T[R], N>
{
    static constexpr size_t value = rank_impl<T, N + 1>::value;
};

template <class T, size_t R, size_t N>
struct rank_impl<const T[R], N>
{
    static constexpr size_t value = rank_impl<T, N + 1>::value;
};

template <class T, size_t R, size_t N>
struct rank_impl<volatile T[R], N>
{
    static constexpr size_t value = rank_impl<T, N + 1>::value;
};

template <class T, size_t R, size_t N>
struct rank_impl<const volatile T[R], N>
{
    static constexpr size_t value = rank_impl<T, N + 1>::value;
};

//==============================================================================

template <class T, size_t N>
struct rank_impl<T[], N>
{
    static constexpr size_t value = rank_impl<T, N + 1>::value;
};

template <class T, size_t N>
struct rank_impl<const T[], N>
{
    static constexpr size_t value = rank_impl<T, N + 1>::value;
};

template <class T, size_t N>
struct rank_impl<volatile T[], N>
{
    static constexpr size_t value = rank_impl<T, N + 1>::value;
};

template <class T, size_t N>
struct rank_impl<const volatile T[], N>
{
    static constexpr size_t value = rank_impl<T, N + 1>::value;
};

} // namespace detail

//==============================================================================

template <class T>
struct rank : public integral_constant<size_t, detail::rank_impl<T, 0>::value>
{};

} // namespace traits
} // namespace vx
