#pragma once

#include "vertex/core/_traits/bool_constant.hpp"
#include "vertex/core/_traits/declval.hpp"
#include "vertex/core/_traits/_detail/intrinsics.hpp"
#include "vertex/core/_traits/is_constructible.hpp"

namespace vx {
namespace traits {
namespace detail {

#if !defined(VX_DETAIL_TRAITS_IS_NOTHROW_CONSTRUCTIBLE)

//------------------------------------------------------------------------------
// Reference types: exactly one argument can bind
//------------------------------------------------------------------------------

template <typename T, typename... Args>
struct is_nothrow_constructible_ref : false_type
{};

// The call includes any conversion needed to bind the reference (conversion
// operators, temporaries), so noexcept(ref_aux<U>(arg)) covers all of it.
template <typename T, typename Arg>
struct is_nothrow_constructible_ref<T, Arg>
{
    template <typename U>
    static void ref_aux(U) noexcept;

    template <typename U>
    static bool_constant<noexcept(ref_aux<U>(declval<Arg>()))> test(int);

    template <typename>
    static false_type test(...);

    using type = decltype(test<T>(0));
};

//------------------------------------------------------------------------------
// Non-reference, non-array types
//------------------------------------------------------------------------------

// Zero or several arguments: T(args...) is a value-initialization or a
// direct-initialization of a temporary. noexcept also covers the destructor of
// that temporary, which matches the standard's "variable definition".
template <typename T, typename... Args>
struct is_nothrow_constructible_value
{
    template <typename U>
    static bool_constant<noexcept(U(declval<Args>()...))> test(int);

    template <typename>
    static false_type test(...);

    using type = decltype(test<T>(0));
};

// One argument: T(arg) would be a C-style cast. static_cast is equivalent to
// direct-initialization here because is_constructible is checked first.
template <typename T, typename Arg>
struct is_nothrow_constructible_value<T, Arg>
{
    template <typename U>
    static bool_constant<noexcept(static_cast<U>(declval<Arg>()))> test(int);

    template <typename>
    static false_type test(...);

    using type = decltype(test<T>(0));
};

//------------------------------------------------------------------------------
// Dispatch on the shape of T
//------------------------------------------------------------------------------

template <typename T, typename... Args>
struct is_nothrow_constructible_impl : is_nothrow_constructible_value<T, Args...>::type
{};

template <typename T, typename... Args>
struct is_nothrow_constructible_impl<T&, Args...> : is_nothrow_constructible_ref<T&, Args...>::type
{};

template <typename T, typename... Args>
struct is_nothrow_constructible_impl<T&&, Args...> : is_nothrow_constructible_ref<T&&, Args...>::type
{};

// Arrays: default construction is nothrow when the element's is. With
// arguments (parenthesized aggregate initialization, C++20) nothrow is
// conservatively false.
template <typename T, decltype(sizeof(0)) N>
struct is_nothrow_constructible_impl<T[N]> : is_nothrow_constructible_impl<T>
{};

template <typename T, decltype(sizeof(0)) N, typename Arg, typename... Args>
struct is_nothrow_constructible_impl<T[N], Arg, Args...> : false_type
{};

// Only evaluate the nothrow test when T is constructible at all.
template <bool Constructible, typename T, typename... Args>
struct is_nothrow_constructible_gate : false_type
{};

template <typename T, typename... Args>
struct is_nothrow_constructible_gate<true, T, Args...> : is_nothrow_constructible_impl<T, Args...>
{};

#endif

} // namespace detail

#if defined(VX_DETAIL_TRAITS_IS_NOTHROW_CONSTRUCTIBLE)

template <typename T, typename... Args>
struct is_nothrow_constructible : private detail::is_constructible_check<T>, public bool_constant<VX_DETAIL_TRAITS_IS_NOTHROW_CONSTRUCTIBLE(T, Args...)>
{};

#else

template <typename T, typename... Args>
struct is_nothrow_constructible : private detail::is_constructible_check<T>, public bool_constant<detail::is_nothrow_constructible_gate<is_constructible<T, Args...>::value, T, Args...>::value>
{};

#endif

} // namespace traits
} // namespace vx
