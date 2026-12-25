#pragma once

#include <iterator>

#include "vertex/core/traits/bool_constant.hpp"
#include "vertex/core/traits/declval.hpp"
#include "vertex/core/traits/iterator_traits.hpp"
#include "vertex/core/traits/make_void.hpp"
#include "vertex/core/traits/remove_cv_ref.hpp"

namespace vx {
namespace traits {
namespace detail {

using std::begin;
using std::end;

template <typename R, typename = void>
struct begin_result
{};

template <typename R>
struct begin_result<R, void_t<decltype(begin(declval<R&>()))>>
{
    using type = decltype(begin(declval<R&>()));
};

template <typename R, typename = void>
struct end_result
{};

template <typename R>
struct end_result<R, void_t<decltype(end(declval<R&>()))>>
{
    using type = decltype(end(declval<R&>()));
};

template <typename R, typename = void>
struct is_iterable_impl : false_type
{};

// clang-format off

template <typename R>
struct is_iterable_impl<R, void_t<
    typename begin_result<R>::type,
    typename end_result<R>::type,
    decltype(*declval<typename begin_result<R>::type&>()),
    decltype(++declval<typename begin_result<R>::type&>()),
    decltype(declval<typename begin_result<R>::type&>() != declval<typename end_result<R>::type&>())>> : true_type
{};

// clang-format on

} // namespace detail

// Only references are stripped, so constness is respected:
// is_iterable<const T> requires begin() const.
template <typename R>
struct is_iterable : detail::is_iterable_impl<typename remove_reference<R>::type>
{};

//==============================================================================

template <typename R>
struct range_iterator : detail::begin_result<typename remove_reference<R>::type>
{};

template <typename R>
using range_iterator_t = typename range_iterator<R>::type;

//==============================================================================

template <typename R>
struct range_sentinel : detail::end_result<typename remove_reference<R>::type>
{};

template <typename R>
using range_sentinel_t = typename range_sentinel<R>::type;

//==============================================================================

template <typename R, typename = void>
struct range_value
{};

template <typename R>
struct range_value<R, void_t<typename range_iterator<R>::type>> : iter_value<typename range_iterator<R>::type>
{};

template <typename R>
using range_value_t = typename range_value<R>::type;

//==============================================================================

template <typename R, typename = void>
struct range_reference
{};

template <typename R>
struct range_reference<R, void_t<typename range_iterator<R>::type>> : iter_reference<typename range_iterator<R>::type>
{};

template <typename R>
using range_reference_t = typename range_reference<R>::type;

//==============================================================================

namespace detail {

template <typename R, typename = void>
struct is_random_access_iterable_impl : false_type
{};

template <typename R>
struct is_random_access_iterable_impl<R, void_t<typename range_iterator<R>::type>> : bool_constant<is_iterable<R>::value && is_random_access_iterator<typename range_iterator<R>::type>::value>
{};

} // namespace detail

template <typename R>
struct is_random_access_iterable : detail::is_random_access_iterable_impl<R>
{};


} // namespace traits
} // namespace vx
