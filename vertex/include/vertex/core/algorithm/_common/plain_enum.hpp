#pragma once

#include "vertex/base/traits/bool_constant.hpp"
#include "vertex/base/traits/declval.hpp"
#include "vertex/base/traits/is_enum.hpp"
#include "vertex/base/traits/make_void.hpp"

namespace vx {
namespace traits {
namespace detail {

// Calling an operator by name only finds overloads, never the built-in one, so
// these detect enums whose comparison was customized.

template <typename T, typename = void>
struct has_overloaded_equal : false_type
{};

template <typename T>
struct has_overloaded_equal<T, void_t<decltype(operator==(declval<const T&>(), declval<const T&>()))>> : true_type
{};

template <typename T, typename = void>
struct has_overloaded_less : false_type
{};

template <typename T>
struct has_overloaded_less<T, void_t<decltype(operator<(declval<const T&>(), declval<const T&>()))>> : true_type
{};

template <typename T, typename = void>
struct has_overloaded_greater : false_type
{};

template <typename T>
struct has_overloaded_greater<T, void_t<decltype(operator>(declval<const T&>(), declval<const T&>()))>> : true_type
{};

} // namespace detail

// Enum compared with the built-in ==, which matches comparing the bytes
template <typename T, bool = is_enum<T>::value>
struct is_plain_equality_enum : bool_constant<!detail::has_overloaded_equal<T>::value>
{};

template <typename T>
struct is_plain_equality_enum<T, false> : false_type
{};

// Enum ordered with the built-in < and >, which match the underlying values
template <typename T, bool = is_enum<T>::value>
struct is_plain_ordered_enum : bool_constant<!detail::has_overloaded_less<T>::value && !detail::has_overloaded_greater<T>::value>
{};

template <typename T>
struct is_plain_ordered_enum<T, false> : false_type
{};

} // namespace traits
} // namespace vx
