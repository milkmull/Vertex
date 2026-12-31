#pragma once

#include <functional> // std::less, std::greater

#include "vertex/core/algorithm/_common/memcmp_equal.hpp"
#include "vertex/core/algorithm/_common/plain_enum.hpp"
#include "vertex/core/functional/functional.hpp"
#include "vertex/core/traits/bool_constant.hpp"
#include "vertex/core/traits/is_integral.hpp"
#include "vertex/core/traits/is_same.hpp"
#include "vertex/core/traits/is_void.hpp"
#include "vertex/core/traits/iterator_traits.hpp"
#include "vertex/core/traits/remove_cv.hpp"
#include "vertex/core/traits/unwrap_enum.hpp"

namespace vx {
namespace traits {

//==============================================================================
// memcmp lexicographical
//==============================================================================

namespace detail {

// unsigned char, bool, char8_t, and char where it is unsigned
template <typename T, bool = is_integral<T>::value && (sizeof(T) == 1)>
struct is_unsigned_byte : bool_constant<(static_cast<T>(0) < static_cast<T>(-1))>
{};

template <typename T>
struct is_unsigned_byte<T, false> : false_type
{};

template <>
struct is_unsigned_byte<bool, true> : true_type
{};

} // namespace detail

// True if memcmp's unsigned-byte ordering matches the value ordering of T1/T2.
//
// Stricter than is_bitwise_comparable. Multi-byte integers are excluded (byte
// order depends on endianness), as are signed bytes (negative values would
// sort after positive ones).
template <typename T1, typename T2>
struct is_memcmp_lexicographically_safe : bool_constant<detail::is_unsigned_byte<T1>::value && detail::is_unsigned_byte<T2>::value>
{};

// Enums (including byte) that don't overload their ordering
template <typename T>
struct is_memcmp_lexicographically_safe<T, T> : bool_constant<detail::is_unsigned_byte<typename unwrap_enum<T>::type>::value && (is_integral<T>::value || is_plain_ordered_enum<T>::value)>
{};

namespace detail {

template <typename T>
functor_tag<T> match_less(functor_tag<std::less<T>>);

template <typename T>
functor_tag<T> match_less(functor_tag<vx::less<T>>);

template <typename T>
functor_tag<T> match_greater(functor_tag<std::greater<T>>);

template <typename T>
functor_tag<T> match_greater(functor_tag<vx::greater<T>>);

// less<> and greater<> compare the elements directly. less<T> does too if both
// elements are already a T; otherwise it converts them first, so don't touch it.
template <typename Arg, typename T1, typename T2>
struct compares_directly : bool_constant<is_void<Arg>::value || (is_same<typename remove_cv<Arg>::type, T1>::value && is_same<typename remove_cv<Arg>::type, T2>::value)>
{};

template <typename Pred, typename T1, typename T2, typename = void>
struct is_less_pred : false_type
{};

template <typename Pred, typename T1, typename T2>
struct is_less_pred<Pred, T1, T2, void_t<decltype(match_less(functor_tag<Pred>{}))>> : compares_directly<typename decltype(match_less(functor_tag<Pred>{}))::type, T1, T2>
{};

template <typename Pred, typename T1, typename T2, typename = void>
struct is_greater_pred : false_type
{};

template <typename Pred, typename T1, typename T2>
struct is_greater_pred<Pred, T1, T2, void_t<decltype(match_greater(functor_tag<Pred>{}))>> : compares_directly<typename decltype(match_greater(functor_tag<Pred>{}))::type, T1, T2>
{};

// Predicates whose result can be derived from the sign of memcmp. For greater,
// the caller must reverse the sign of memcmp but NOT the length tie-break.
template <typename Pred, typename T1, typename T2>
struct is_memcmp_ordering_pred : bool_constant<is_less_pred<Pred, T1, T2>::value || is_greater_pred<Pred, T1, T2>::value>
{};

template <typename It1, typename It2, typename Pred, bool = can_memmove_between<It1, It2>::value>
struct memcmp_lexicographical_is_safe_impl : bool_constant<is_memcmp_ordering_pred<Pred, iter_element_t<It1>, iter_element_t<It2>>::value && is_memcmp_lexicographically_safe<iter_element_t<It1>, iter_element_t<It2>>::value>
{};

template <typename It1, typename It2, typename Pred>
struct memcmp_lexicographical_is_safe_impl<It1, It2, Pred, false> : false_type
{};

template <typename It1, typename It2, typename Pred, bool = memcmp_equal_is_safe<It1, It2>::value>
struct memcmp_can_skip_equal_impl : is_memcmp_ordering_pred<Pred, iter_element_t<It1>, iter_element_t<It2>>
{};

template <typename It1, typename It2, typename Pred>
struct memcmp_can_skip_equal_impl<It1, It2, Pred, false> : false_type
{};

} // namespace detail

// Whether ranges of It1 and It2 can be ordered with memcmp.
// Ignores top-level cv on the iterators and the predicate.
template <typename It1, typename It2, typename Pred = vx::less<>>
struct memcmp_lexicographical_is_safe : detail::memcmp_lexicographical_is_safe_impl<typename remove_cv<It1>::type, typename remove_cv<It2>::type, typename remove_cv<Pred>::type>
{};

// Whether equal blocks can be skipped with memcmp before ordering the rest
// element by element. Covers types whose memory order is not their value order.
template <typename It1, typename It2, typename Pred = vx::less<>>
struct memcmp_can_skip_equal : detail::memcmp_can_skip_equal_impl<typename remove_cv<It1>::type, typename remove_cv<It2>::type, typename remove_cv<Pred>::type>
{};

} // namespace traits
} // namespace vx
