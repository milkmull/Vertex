#pragma once

#include "vertex/config/cxx_features.hpp"
#include "vertex/core/traits/bool_constant.hpp"
#include "vertex/core/traits/is_assignable.hpp"
#include "vertex/core/traits/is_member_pointer.hpp"
#include "vertex/core/traits/is_same.hpp"
#include "vertex/core/traits/is_scalar.hpp"
#include "vertex/core/traits/is_volatile.hpp"
#include "vertex/core/traits/iterator_traits.hpp"
#include "vertex/core/traits/remove_cv.hpp"
#include "vertex/core/traits/unwrap_enum.hpp"
#include "vertex/core/types.hpp"

namespace vx {
namespace traits {
namespace detail {

// Single-byte types that memset can fill with any of their values
template <typename T>
struct is_char_or_byte_or_bool : bool_constant<is_same<T, bool>::value || is_same<T, char>::value || is_same<T, signed char>::value || is_same<T, unsigned char>::value
#if VX_HAVE_STD_CHAR8_T
                                     || is_same<T, char8_t>::value
#endif // VX_HAVE_STD_CHAR8_T
#if VX_HAVE_STD_BYTE
                                     || is_same<T, byte>::value
#endif // VX_HAVE_STD_BYTE
                                     >
{};

// Requirements shared by both fills: a contiguous, non-volatile destination
// that can be assigned a scalar value of type T.
template <typename It, typename T, bool = is_contiguous_iterator<It>::value>
struct is_memset_target : bool_constant<is_scalar<T>::value && !iterator_is_volatile<It>::value && is_assignable<iter_reference_t<It>, const T&>::value>
{};

template <typename It, typename T>
struct is_memset_target<It, T, false> : false_type
{};

template <typename It, typename T, bool = is_memset_target<It, T>::value>
struct is_fill_memset_safe_impl : is_char_or_byte_or_bool<typename unwrap_enum<typename remove_cv<iter_value_t<It>>::type>::type>
{};

template <typename It, typename T>
struct is_fill_memset_safe_impl<It, T, false> : false_type
{};

template <typename It, typename T, bool = is_memset_target<It, T>::value>
struct is_fill_zero_memset_safe_impl : bool_constant<is_scalar<iter_value_t<It>>::value && !is_member_pointer<iter_value_t<It>>::value>
{};

template <typename It, typename T>
struct is_fill_zero_memset_safe_impl<It, T, false> : false_type
{};

} // namespace detail

// Whether filling with any value of type T can use memset. Convert the value
// to the element type first, then take that object's byte.
template <typename It, typename T>
struct is_fill_memset_safe : detail::is_fill_memset_safe_impl<typename remove_cv<It>::type, T>
{};

// Whether filling with zero can use memset. The caller must still check at
// runtime that every byte of the value is zero (-0.0 is not).
template <typename It, typename T>
struct is_fill_zero_memset_safe : detail::is_fill_zero_memset_safe_impl<typename remove_cv<It>::type, T>
{};

} // namespace traits
} // namespace vx
