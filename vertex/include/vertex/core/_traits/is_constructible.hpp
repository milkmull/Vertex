#pragma once

#include "vertex/core/_traits/bool_constant.hpp"
#include "vertex/core/_traits/_detail/intrinsics.hpp"
#include "vertex/core/_traits/is_complete_or_exempt.hpp"
#include "vertex/core/_traits/is_reference.hpp"

#if !defined(VX_DETAIL_TRAITS_IS_CONSTRUCTIBLE)
    #include "vertex/core/_traits/declval.hpp"
    #include "vertex/core/_traits/is_destructible.hpp"
    #include "vertex/core/_traits/result_types.hpp"
#endif

namespace vx {
namespace traits {
namespace detail {

template <typename T>
struct is_constructible_check
{
    static_assert(is_complete_or_exempt<T>::value,
        "The target type must be complete in order to test for constructibility");
};

#if !defined(VX_DETAIL_TRAITS_IS_CONSTRUCTIBLE)

//------------------------------------------------------------------------------
// Reference types
//------------------------------------------------------------------------------

// Zero or several arguments can never initialize a reference.
template <typename T, typename... Args>
struct is_constructible_ref : false_type
{};

// One argument: binding a reference is the same for direct and copy
// initialization, so calling a function taking T tests it. Only 0 is passed
// through the ellipsis, never the argument itself.
template <typename T, typename Arg>
struct is_constructible_ref_probe
{
    template <typename U>
    static void ref_aux(U);

    template <typename U, typename = decltype(ref_aux<U>(declval<Arg>()))>
    static true_type test(int);

    template <typename>
    static false_type test(...);

    using type = decltype(test<T>(0));
};

// One argument: binding a reference is the same for direct and copy
// initialization, so calling a function taking T tests it.
template <typename T, typename Arg>
struct is_constructible_ref<T, Arg> : is_constructible_ref_probe<T, Arg>::type
{};

//------------------------------------------------------------------------------
// Non-reference types (any number of arguments, including zero and one)
//------------------------------------------------------------------------------

// ::new T(args...) is well-formed exactly when T t(args...) is, except for the
// destructor, which is checked separately. Unlike the functional cast T(args...),
// it never turns a single argument into a C-style cast, and it works for
// arrays (is_constructible<int[3]> is true).
template <typename T, typename... Args>
struct is_constructible_new_probe
{
    template <typename U, typename = decltype(::new U(declval<Args>()...))>
    static true_type test(int);

    template <typename>
    static false_type test(...);

    using type = decltype(test<T>(0));
};

// Also rejects void, function types and arrays of unknown bound, so the
// new-expression is never formed for them.
template <bool Destructible, typename T, typename... Args>
struct is_constructible_new : false_type
{};

template <typename T, typename... Args>
struct is_constructible_new<true, T, Args...> : is_constructible_new_probe<T, Args...>::type
{};

template <bool IsReference, typename T, typename... Args>
struct is_constructible_impl : is_constructible_new<is_destructible<T>::value, T, Args...>
{};

template <typename T, typename... Args>
struct is_constructible_impl<true, T, Args...> : is_constructible_ref<T, Args...>
{};

#endif

} // namespace detail

#if defined(VX_DETAIL_TRAITS_IS_CONSTRUCTIBLE)

template <typename T, typename... Args>
struct is_constructible : private detail::is_constructible_check<T>, public bool_constant<VX_DETAIL_TRAITS_IS_CONSTRUCTIBLE(T, Args...)>
{};

#else

template <typename T, typename... Args>
struct is_constructible : private detail::is_constructible_check<T>, public bool_constant<detail::is_constructible_impl<is_reference<T>::value, T, Args...>::value>
{};

#endif

} // namespace traits
} // namespace vx
