#pragma once

#include "vertex/core/_traits/bool_constant.hpp"
#include "vertex/core/_traits/declval.hpp"
#include "vertex/core/_traits/_detail/intrinsics.hpp"
#include "vertex/core/_traits/is_destructible.hpp"
#include "vertex/core/_traits/is_function.hpp"
#include "vertex/core/_traits/is_void.hpp"

namespace vx {
namespace traits {
namespace detail {

#if !defined(VX_DETAIL_TRAITS_IS_NOTHROW_DESTRUCTIBLE)

// Same shape as is_destructible, but the probe also asks whether the destructor
// call is noexcept. A deleted, private or protected destructor is still a
// substitution failure and therefore false.
struct is_nothrow_destructible_probe
{
    template <typename T>
    static bool_constant<noexcept(declval<T&>().~T())> test(int);

    template <typename>
    static false_type test(...);
};

template <typename T>
struct is_nothrow_destructible_object
{
    using type = decltype(is_nothrow_destructible_probe::test<T>(0));
};

// void and function types are never destructible.
template <typename T, bool = is_void<T>::value || is_function<T>::value>
struct is_nothrow_destructible_impl : is_nothrow_destructible_object<T>::type
{};

template <typename T>
struct is_nothrow_destructible_impl<T, true> : false_type
{};

// References are always nothrow destructible.
template <typename T>
struct is_nothrow_destructible_impl<T&, false> : true_type
{};

template <typename T>
struct is_nothrow_destructible_impl<T&&, false> : true_type
{};

// Arrays of unknown bound are not destructible; a bounded array is nothrow
// destructible when its element type is.
template <typename T>
struct is_nothrow_destructible_impl<T[], false> : false_type
{};

template <typename T, decltype(sizeof(0)) N>
struct is_nothrow_destructible_impl<T[N], false> : is_nothrow_destructible_impl<T>
{};

#endif

} // namespace detail

#if defined(VX_DETAIL_TRAITS_IS_NOTHROW_DESTRUCTIBLE)

template <typename T>
struct is_nothrow_destructible : private detail::is_destructible_check<T>, public bool_constant<VX_DETAIL_TRAITS_IS_NOTHROW_DESTRUCTIBLE(T)>
{};

#else

template <typename T>
struct is_nothrow_destructible : private detail::is_destructible_check<T>, public bool_constant<detail::is_nothrow_destructible_impl<T>::value>
{};

#endif

} // namespace traits
} // namespace vx
