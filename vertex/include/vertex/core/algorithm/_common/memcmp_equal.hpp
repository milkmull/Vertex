#pragma once

#include <functional> // std::equal_to

#include "vertex/base/traits/bool_constant.hpp"
#include "vertex/base/traits/declval.hpp"
#include "vertex/base/traits/is_integral.hpp"
#include "vertex/base/traits/is_same.hpp"
#include "vertex/base/traits/make_void.hpp"
#include "vertex/base/traits/remove_cv.hpp"
#include "vertex/base/types.hpp"
#include "vertex/config/warnings.hpp"
#include "vertex/core/algorithm/_common/plain_enum.hpp"
#include "vertex/core/algorithm/_common/trivial_copy.hpp"
#include "vertex/core/functional/functional.hpp"
#include "vertex/core/traits/iterator_traits.hpp"

namespace vx {
namespace traits {

//==============================================================================
// bitwise comparable
//==============================================================================

template <typename T1, typename T2, typename = void>
struct can_compare_with_operator_equal : false_type
{};

template <typename T1, typename T2>
struct can_compare_with_operator_equal<T1, T2, void_t<decltype(declval<T1&>() == declval<T2&>())>> : true_type
{};

template <typename T1, typename T2>
struct is_pointer_address_comparable : bool_constant<can_compare_with_operator_equal<T1, T2>::value && (is_pointer_address_convertible<T1, T2>::value || is_pointer_address_convertible<T2, T1>::value)>
{};

// Integral types are eligible for memcmp in very specific cases.
// * They must be the same size. (int == long can be eligible; int == long long isn't.)
// * The usual arithmetic conversions must preserve bit patterns. (This is true
//   for int == unsigned int, but false for short == unsigned short.)
VX_WARNING_PUSH()
VX_WARNING_DISABLE_MSVC(4806) // no value of type 'bool' promoted to type 'char' can equal the given constant

template <typename T1, typename T2, bool = (sizeof(T1) == sizeof(T2)) && is_integral<T1>::value && is_integral<T2>::value>
struct is_bitwise_comparable : bool_constant<is_same<T1, bool>::value || is_same<T2, bool>::value || (static_cast<T1>(-1) == static_cast<T2>(-1))>
{};

VX_WARNING_POP()

// Enums (including byte) that don't overload operator==
template <typename T>
struct is_bitwise_comparable<T, T, false> : is_plain_equality_enum<T>
{};

template <typename T>
struct is_bitwise_comparable<T*, T*, false> : is_pointer_address_comparable<T, T>
{};

// Pointers to the same type, ignoring cv-qualification. This covers pointers
// to objects, void and functions.
template <typename T1, typename T2>
struct is_bitwise_comparable<T1*, T2*, false> : is_pointer_address_comparable<T1, T2>
{};

template <typename T1, typename T2>
struct is_bitwise_comparable<T1, T2, false> : false_type
{};

//==============================================================================
// predicates
//==============================================================================

namespace detail {

template <typename T>
struct functor_tag
{
    using type = T;
};

// Extracts T from equal_to<T>. These are declarations only, so this works
// whether vx::equal_to is its own template or an alias of std::equal_to.
// Matching on a tag rejects classes that derive from equal_to, which may
// replace operator().
template <typename T>
functor_tag<T> match_equal_to(functor_tag<std::equal_to<T>>);

template <typename T>
functor_tag<T> match_equal_to(functor_tag<vx::equal_to<T>>);

// T3 is the type both elements are converted to before comparing. Both
// conversions must be bit copies, and T3 must be memcmp-comparable.
template <typename T1, typename T2, typename T3>
struct is_bitwise_comparable_as : bool_constant<iter_copy_cat<T1*, T3*>::is_bitcopy_constructible && iter_copy_cat<T2*, T3*>::is_bitcopy_constructible && is_bitwise_comparable<typename remove_cv<T3>::type, typename remove_cv<T3>::type>::value>
{};

// equal_to<> is transparent
template <typename T1, typename T2>
struct is_bitwise_comparable_as<T1, T2, void> : is_bitwise_comparable<T1, T2>
{};

// unknown predicates are never eligible
template <typename T1, typename T2, typename Pred, typename = void>
struct is_bitwise_comparable_with_pred : false_type
{};

template <typename T1, typename T2, typename Pred>
struct is_bitwise_comparable_with_pred<T1, T2, Pred, void_t<decltype(match_equal_to(functor_tag<Pred>{}))>> : is_bitwise_comparable_as<T1, T2, typename decltype(match_equal_to(functor_tag<Pred>{}))::type>
{};

template <typename It1, typename It2, typename Pred>
struct memcmp_equal_is_safe_impl : bool_constant<can_memmove_between<It1, It2>::value && is_bitwise_comparable_with_pred<typename remove_cv<iter_value_t<It1>>::type, typename remove_cv<iter_value_t<It2>>::type, Pred>::value>
{};

} // namespace detail

//==============================================================================
// memcmp equal
//==============================================================================

// Whether ranges of It1 and It2 can be compared for equality with memcmp.
// Ignores top-level cv on the iterators and the predicate.
template <typename It1, typename It2, typename Pred = vx::equal_to<>>
struct memcmp_equal_is_safe : detail::memcmp_equal_is_safe_impl<typename remove_cv<It1>::type, typename remove_cv<It2>::type, typename remove_cv<Pred>::type>
{};

} // namespace traits
} // namespace vx
