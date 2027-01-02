#pragma once

#include "vertex/base/types.hpp"
#include "vertex/base/traits/bool_constant.hpp"
#include "vertex/base/traits/declval.hpp"
#include "vertex/base/traits/is_character.hpp"
#include "vertex/base/traits/is_same.hpp"
#include "vertex/base/traits/make_void.hpp"
#include "vertex/base/traits/strip.hpp"

namespace vx {

namespace mem {

template <typename T>
class default_allocator;

} // namespace mem

namespace str {

template <typename T>
class basic_string_view;

template <typename T>
class basic_cstring_view;

// Define your string types with this parameter order. Defaults live here only.
template <typename T, typename Allocator = mem::default_allocator<T>>
class basic_string;

template <typename T, size_t N>
class basic_static_string;

} // namespace str

//=========================================================================

namespace traits {
namespace detail {

// Contiguous characters: value_type is a character type, data() on a const
// object yields const value_type*, and size() exists.
template <typename S, typename = void>
struct is_char_sequence_impl : false_type
{};

// clang-format off
template <typename S>
struct is_char_sequence_impl<S, void_t<
    typename S::value_type,
    decltype(declval<const S&>().data()),
    decltype(declval<const S&>().size())
>>
    : bool_constant<
        is_character<typename S::value_type>::value &&
        is_same<
            decltype(declval<const S&>().data()),
            const typename S::value_type*
        >::value
    >
{};
// clang-format on

} // namespace detail

// Loose: raw character access only. Matches vector<char> and array<char, N>,
// where size() may include terminators or unused capacity.
template <typename T>
struct is_char_sequence : detail::is_char_sequence_impl<VX_TRAITS_STRIP_T(T)>
{};

//=========================================================================

namespace detail {

// Strict: a character sequence that also declares a matching traits_type, as the
// standard string types do. Our own string types are listed explicitly below.
template <typename S, typename = void>
struct has_string_interface : false_type
{};

// clang-format off
template <typename S>
struct has_string_interface<S, void_t<
    typename S::value_type,
    typename S::traits_type::char_type
>>
    : bool_constant<
        is_char_sequence_impl<S>::value &&
        is_same<
            typename S::traits_type::char_type,
            typename S::value_type
        >::value
    >
{};
// clang-format on

template <typename S>
struct is_string_like_impl : has_string_interface<S>
{};

template <typename T>
struct is_string_like_impl<str::basic_string_view<T>> : true_type
{};

template <typename T>
struct is_string_like_impl<str::basic_cstring_view<T>> : true_type
{};

template <typename T, size_t N>
struct is_string_like_impl<str::basic_static_string<T, N>> : true_type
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

template <typename T, size_t N>
struct is_null_terminated_string_like_impl<str::basic_static_string<T, N>> : true_type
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

// String-like with resize() and a writable [] operator
template <typename S, typename = void>
struct has_mutable_string_interface : false_type
{};

// clang-format off
template <typename S>
struct has_mutable_string_interface<S, void_t<
    typename S::value_type,
    decltype(declval<S&>().resize(size_t{})),
    decltype(&declval<S&>()[0])
>>
    : bool_constant<
        has_string_interface<S>::value &&
        is_same<
            decltype(&declval<S&>()[0]),
            typename S::value_type*
        >::value
    >
{};
// clang-format on

template <typename S>
struct is_mutable_string_like_impl : has_mutable_string_interface<S>
{};

template <typename T, size_t N>
struct is_mutable_string_like_impl<str::basic_static_string<T, N>> : true_type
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

// clang-format off
template <typename S1, typename S2>
struct is_string_compatible_impl<
    S1,
    S2,
    traits::void_t<typename S1::value_type, typename S2::value_type>
>
    : bool_constant<
        is_string_like<S1>::value &&
        is_string_like<S2>::value &&
        is_same<typename S1::value_type, typename S2::value_type>::value
    >
{};
// clang-format on

} // namespace detail

template <typename S1, typename S2>
struct is_string_compatible : detail::is_string_compatible_impl<VX_TRAITS_STRIP_T(S1), VX_TRAITS_STRIP_T(S2)>
{};

//=========================================================================

namespace detail {

template <typename, typename, typename = void>
struct is_string_compatible_operator_impl : false_type
{};

// clang-format off
template <typename S1, typename S2>
struct is_string_compatible_operator_impl<
    S1,
    S2,
    traits::void_t<typename S1::value_type, typename S2::value_type>
>
    : bool_constant<
        is_string_like<S1>::value &&
        is_string_like<S2>::value &&
        is_same<typename S1::value_type, typename S2::value_type>::value &&
        !is_same<S1, S2>::value
    >
{};
// clang-format on

} // namespace detail

template <typename S1, typename S2>
struct is_string_compatible_operator : detail::is_string_compatible_operator_impl<VX_TRAITS_STRIP_T(S1), VX_TRAITS_STRIP_T(S2)>
{};

} // namespace traits
} // namespace vx
