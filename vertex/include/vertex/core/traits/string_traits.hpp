#pragma once

#include "vertex/core/types.hpp"
#include "vertex/core/traits/bool_constant.hpp"
#include "vertex/core/traits/declval.hpp"
#include "vertex/core/traits/is_character.hpp"
#include "vertex/core/traits/is_same.hpp"
#include "vertex/core/traits/make_void.hpp"
#include "vertex/core/traits/strip.hpp"

namespace vx {

namespace mem {

template <typename T>
class default_allocator;

} // namespace mem

namespace str {

template <typename C>
struct char_traits;

template <typename T, typename Traits = char_traits<T>>
class basic_string_view;

template <typename T, typename Traits = char_traits<T>>
class basic_cstring_view;

// Define your string types with this parameter order. Defaults live here only.
template <typename T, typename Traits = char_traits<T>, typename Allocator = mem::default_allocator<T>>
class basic_string;

template <size_t N, typename T, typename Traits = char_traits<T>>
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

// Strict: a character sequence that also declares matching traits_type.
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

template <typename T, typename Tr>
struct is_string_like_impl<str::basic_string_view<T, Tr>> : true_type
{};

template <typename T, typename Tr>
struct is_string_like_impl<str::basic_cstring_view<T, Tr>> : true_type
{};

template <size_t N, typename T, typename Tr>
struct is_string_like_impl<str::basic_static_string<N, T, Tr>> : true_type
{};

template <typename T, typename Tr, typename Allocator>
struct is_string_like_impl<str::basic_string<T, Tr, Allocator>> : true_type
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

template <typename T, typename Tr>
struct is_string_view_impl<str::basic_string_view<T, Tr>> : true_type
{};

template <typename T, typename Tr>
struct is_string_view_impl<str::basic_cstring_view<T, Tr>> : true_type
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

template <typename T, typename Tr>
struct is_null_terminated_string_like_impl<str::basic_cstring_view<T, Tr>> : true_type
{};

template <size_t N, typename T, typename Tr>
struct is_null_terminated_string_like_impl<str::basic_static_string<N, T, Tr>> : true_type
{};

template <typename T, typename Tr, typename Allocator>
struct is_null_terminated_string_like_impl<str::basic_string<T, Tr, Allocator>> : true_type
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

template <size_t N, typename T, typename Tr>
struct is_mutable_string_like_impl<str::basic_static_string<N, T, Tr>> : true_type
{};

template <typename T, typename Tr, typename Allocator>
struct is_mutable_string_like_impl<str::basic_string<T, Tr, Allocator>> : true_type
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

template <typename S1, typename S2, typename = void>
struct has_same_traits : false_type
{};

template <typename S1, typename S2>
struct has_same_traits<S1, S2, void_t<typename S1::traits_type, typename S2::traits_type>>
    : is_same<typename S1::traits_type, typename S2::traits_type>
{};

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
        is_same<typename S1::value_type, typename S2::value_type>::value &&
        has_same_traits<S1, S2>::value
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
        has_same_traits<S1, S2>::value &&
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
