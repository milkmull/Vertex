#pragma once

#include "vertex/core/_traits/bool_constant.hpp"
#include "vertex/core/_traits/declval.hpp"
#include "vertex/core/_traits/_detail/intrinsics.hpp"
#include "vertex/core/_traits/is_complete_or_exempt.hpp"
#include "vertex/core/_traits/is_function.hpp"
#include "vertex/core/_traits/is_void.hpp"
#include "vertex/core/_traits/result_types.hpp"

namespace vx {
namespace traits {
namespace detail {

template <typename T>
struct is_destructible_check
{
    static_assert(is_complete_or_exempt<T>::value,
        "Arguments to is_destructible must be complete types");
};

#if !defined(VX_DETAIL_TRAITS_IS_DESTRUCTIBLE)

// Pseudo-destructor calls on scalars and destructor calls on classes are both
// valid for x.~T(). A deleted, private or protected destructor is a
// substitution failure. Abstract classes are destructible.
struct is_destructible_probe
{
    template <typename T, typename = decltype(declval<T&>().~T())>
    static success_type<T> test(int);

    template <typename>
    static failure_type test(...);
};

template <typename T>
struct is_destructible_object
{
    using type = decltype(is_destructible_probe::test<T>(0));
};

// void and function types are never destructible.
template <typename T, bool = is_void<T>::value || is_function<T>::value>
struct is_destructible_impl : is_destructible_object<T>::type
{};

template <typename T>
struct is_destructible_impl<T, true> : false_type
{};

// References are always destructible (x.~T() is not valid for them, so they
// cannot go through the probe).
template <typename T>
struct is_destructible_impl<T&, false> : true_type
{};

template <typename T>
struct is_destructible_impl<T&&, false> : true_type
{};

// Arrays of unknown bound are not destructible; an array of known bound is
// destructible when its element type is (x.~T() is not valid for array types).
template <typename T>
struct is_destructible_impl<T[], false> : false_type
{};

template <typename T, decltype(sizeof(0)) N>
struct is_destructible_impl<T[N], false> : is_destructible_impl<T>
{};

#endif

} // namespace detail

#if defined(VX_DETAIL_TRAITS_IS_DESTRUCTIBLE)

template <typename T>
struct is_destructible : private detail::is_destructible_check<T>, public bool_constant<VX_DETAIL_TRAITS_IS_DESTRUCTIBLE(T)>
{};

#else

template <typename T>
struct is_destructible : private detail::is_destructible_check<T>, public bool_constant<detail::is_destructible_impl<T>::value>
{};

#endif

} // namespace traits
} // namespace vx
