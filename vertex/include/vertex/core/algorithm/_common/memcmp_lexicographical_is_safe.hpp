#pragma once

#include "vertex/config/cxx_features.hpp"
#include "vertex/core/algorithm/_common/unwrap.hpp"
#include "vertex/core/functional.hpp"
#include "vertex/core/traits/bool_constant.hpp"
#include "vertex/core/traits/declval.hpp"
#include "vertex/core/traits/is_pointer.hpp"
#include "vertex/core/traits/is_volatile.hpp"
#include "vertex/core/traits/remove_const.hpp"
#include "vertex/core/traits/remove_cv.hpp"
#include "vertex/core/traits/remove_reference.hpp"
#include "vertex/core/traits/value_type.hpp"

#if VX_HAVE_STD_BYTE
    #include <cstddef>
#endif // VX_HAVE_STD_BYTE

namespace vx {
namespace range {
namespace detail {

//=========================================================================
// iterator properties
//=========================================================================

// Contiguous if unwrapping yields a raw pointer (raw pointer or .ptr())
template <typename It>
struct is_contiguous_iterator : traits::is_pointer<decltype(unwrap(traits::declval<It>()))>
{};

template <typename It1, typename It2>
struct iterators_are_contiguous : traits::bool_constant<is_contiguous_iterator<It1>::value && is_contiguous_iterator<It2>::value>
{};

// True if dereferencing yields a volatile lvalue
template <typename It>
struct iterator_is_volatile : traits::is_volatile<typename traits::remove_reference<decltype(*traits::declval<It&>())>::type>
{};

//=========================================================================
// memcmp lexicographical
//=========================================================================

// True if memcmp's unsigned-byte ordering matches the value ordering of T1/T2.
//
// Stricter than bitwise equality comparability: a type can be safe to test
// for equality with memcmp and still not be safe to order with it. Multi-byte
// integers are excluded (byte order depends on endianness), as are signed
// bytes (negative values would sort after positive ones).
template <typename T1, typename T2>
struct is_memcmp_orderable : traits::false_type
{};

template <>
struct is_memcmp_orderable<unsigned char, unsigned char> : traits::true_type
{};

#if VX_HAVE_STD_BYTE
template <>
struct is_memcmp_orderable<std::byte, std::byte> : traits::true_type
{};
#endif // VX_HAVE_STD_BYTE

// Predicates whose ordering can be derived from the sign of memcmp
template <typename Pred>
struct is_memcmp_predicate : traits::false_type
{};

template <>
struct is_memcmp_predicate<vx::less<>> : traits::true_type
{};

// The caller must reverse the sign of memcmp for greater, but must NOT reverse
// the length tie-break: a proper prefix always orders first.
template <>
struct is_memcmp_predicate<vx::greater<>> : traits::true_type
{};

// True if a lexicographical comparison of It1 and It2 ranges using Pred can
// be implemented with memcmp.
template <typename It1, typename It2, typename Pred = vx::less<>>
struct memcmp_lexicographical_is_safe : traits::bool_constant<iterators_are_contiguous<It1, It2>::value && !iterator_is_volatile<It1>::value && !iterator_is_volatile<It2>::value && is_memcmp_predicate<typename traits::remove_const<Pred>::type>::value && is_memcmp_orderable<typename traits::remove_cv<typename traits::value_type<It1>::type>::type, typename traits::remove_cv<typename traits::value_type<It2>::type>::type>::value>
{};

} // namespace detail
} // namespace range
} // namespace vx
