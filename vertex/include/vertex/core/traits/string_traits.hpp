#pragma once

#include "vertex/core/traits/bool_constant.hpp"
#include "vertex/core/traits/is_same.hpp"
#include "vertex/core/traits/make_void.hpp"
#include "vertex/core/traits/strip.hpp"

namespace vx {

namespace str {

template <typename T>
class basic_string_view;

template <typename T>
class basic_cstring_view;

template <typename T, typename Allocator>
class basic_string;

template <size_t N, typename T>
class basic_static_string;

} // namespace str

//=========================================================================

namespace traits {
namespace detail {

template <typename>
struct is_string_like_impl : false_type
{};

template <typename T>
struct is_string_like_impl<str::basic_string_view<T>> : true_type
{};

template <typename T>
struct is_string_like_impl<str::basic_cstring_view<T>> : true_type
{};

template <size_t N, typename T>
struct is_string_like_impl<str::basic_static_string<N, T>> : true_type
{};

template <typename T, typename Allocator>
struct is_string_like_impl<str::basic_string<T, Allocator>> : true_type
{};

} // namespace detail

template <typename T>
struct is_string_like : detail::is_string_like_impl<VX_TRAITS_STRIP_T(T)>
{};

//=========================================================================

namespace detail {

template <typename>
struct is_string_view_impl : false_type
{};

template <typename T>
struct is_string_view_impl<str::basic_string_view<T>> : true_type
{};

template <typename T>
struct is_string_view_impl<str::basic_cstring_view<T>> : true_type
{};

} // namespace detail

template <typename T>
struct is_string_view : detail::is_string_view_impl<VX_TRAITS_STRIP_T(T)>
{};

//=========================================================================

namespace detail {

template <typename>
struct is_null_terminated_string_like_impl : false_type
{};

template <typename T>
struct is_null_terminated_string_like_impl<str::basic_cstring_view<T>> : true_type
{};

template <size_t N, typename T>
struct is_null_terminated_string_like_impl<str::basic_static_string<N, T>> : true_type
{};

template <typename T, typename Allocator>
struct is_null_terminated_string_like_impl<str::basic_string<T, Allocator>> : true_type
{};

} // namespace detail

template <typename T>
struct is_null_terminated_string_like : detail::is_null_terminated_string_like_impl<VX_TRAITS_STRIP_T(T)>
{};

//=========================================================================

namespace detail {

template <typename>
struct is_mutable_string_like_impl : false_type
{};

template <size_t N, typename T>
struct is_mutable_string_like_impl<str::basic_static_string<N, T>> : true_type
{};

template <typename T, typename Allocator>
struct is_mutable_string_like_impl<str::basic_string<T, Allocator>> : true_type
{};

} // namespace detail

template <typename T>
struct is_mutable_string_like : detail::is_mutable_string_like_impl<VX_TRAITS_STRIP_T(T)>
{};

//=========================================================================

namespace detail {

template <typename, typename, typename = void>
struct is_string_of_impl : false_type
{};

template <typename S, typename T>
struct is_string_of_impl<S, T, void_t<typename S::value_type>> : bool_constant<is_string_like<S>::value && is_same<typename S::value_type, T>::value>
{};

} // namespace detail

template <typename S, typename T>
struct is_string_of : detail::is_string_of_impl<VX_TRAITS_STRIP_T(S), T>
{};

//=========================================================================

namespace detail {

template <typename, typename, typename = void>
struct is_string_compatible_impl : false_type
{};

template <typename S1, typename S2>
struct is_string_compatible_impl<S1, S2, traits::void_t<typename S1::value_type, typename S2::value_type>> : bool_constant<is_string_like<S1>::value && is_string_like<S2>::value && is_same<typename S1::value_type, typename S2::value_type>::value>
{};

} // namespace detail

template <typename S1, typename S2>
struct is_string_compatible : detail::is_string_compatible_impl<VX_TRAITS_STRIP_T(S1), VX_TRAITS_STRIP_T(S2)>
{};

//=========================================================================

namespace detail {

template <typename, typename, typename = void>
struct is_string_compatible_operator_impl : false_type
{};

template <typename S1, typename S2>
struct is_string_compatible_operator_impl<S1, S2, traits::void_t<typename S1::value_type, typename S2::value_type>> : bool_constant<is_string_like<S1>::value && is_string_like<S2>::value && is_same<typename S1::value_type, typename S2::value_type>::value && !is_same<VX_STRIP_T(S1), VX_STRIP_T(S2)>::value>
{};

} // namespace detail

template <typename S1, typename S2>
struct is_string_compatible_operator : detail::is_string_compatible_operator_impl<VX_TRAITS_STRIP_T(S1), VX_TRAITS_STRIP_T(S2)>
{};

} // namespace traits
} // namespace vx
