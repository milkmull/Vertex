#pragma once

#include "vertex/config/cxx_features.hpp"
#include "vertex/core/functional/functional.hpp"
#include "vertex/core/traits/bool_constant.hpp"
#include "vertex/core/traits/is_same.hpp"
#include "vertex/core/traits/iterator_traits.hpp"
#include "vertex/core/traits/remove_cv.hpp"
#include "vertex/core/types.hpp"

namespace vx {
namespace traits {

//==============================================================================
// memcmp lexicographical
//==============================================================================

// True if memcmp's unsigned-byte ordering matches the value ordering of T1/T2.
//
// Stricter than is_bitwise_comparable. Multi-byte integers are excluded (byte
// order depends on endianness), as are signed bytes (negative values would
// sort after positive ones).
template <typename T1, typename T2>
struct is_memcmp_lexicographically_safe : false_type
{};

template <>
struct is_memcmp_lexicographically_safe<unsigned char, unsigned char> : true_type
{};

#if VX_HAVE_STD_BYTE
template <>
struct is_memcmp_lexicographically_safe<byte, byte> : true_type
{};
#endif // VX_HAVE_STD_BYTE

namespace detail {

// Predicates whose result can be derived from the sign of memcmp. For greater,
// the caller must reverse the sign of memcmp but NOT the length tie-break.
template <typename Pred>
struct is_memcmp_ordering_pred : bool_constant<is_same<Pred, vx::less<>>::value || is_same<Pred, vx::greater<>>::value || is_same<Pred, vx::less<>>::value || is_same<Pred, vx::greater<>>::value>
{};

template <typename It1, typename It2, typename Pred>
struct memcmp_lexicographical_is_safe_impl : bool_constant<iterators_are_contiguous<It1, It2>::value && !iterator_is_volatile<It1>::value && !iterator_is_volatile<It2>::value && is_memcmp_ordering_pred<Pred>::value && is_memcmp_lexicographically_safe<typename remove_cv<iter_value_t<It1>>::type, typename remove_cv<iter_value_t<It2>>::type>::value>
{};

} // namespace detail

// Whether ranges of It1 and It2 can be ordered with memcmp.
// Ignores top-level cv on the iterators and the predicate.
template <typename It1, typename It2, typename Pred = vx::less<>>
struct memcmp_lexicographical_is_safe : detail::memcmp_lexicographical_is_safe_impl<typename remove_cv<It1>::type, typename remove_cv<It2>::type, typename remove_cv<Pred>::type>
{};

} // namespace traits
} // namespace vx
