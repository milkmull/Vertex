#pragma once

#include "vertex/core/traits/bool_constant.hpp"
#include "vertex/core/traits/declval.hpp"
#include "vertex/core/traits/is_pointer.hpp"
#include "vertex/core/traits/make_void.hpp"
#include "vertex/core/traits/remove_cv_ref.hpp"

namespace vx {
namespace traits {
namespace detail {

template <typename T, typename = void>
struct has_size_impl : false_type
{};

template <typename T>
struct has_size_impl<T, void_t<decltype(declval<T&>().size())>> : true_type
{};

template <typename T, std::size_t N>
struct has_size_impl<T[N], void> : true_type
{};

template <typename T, typename = void>
struct has_data_impl : false_type
{};

template <typename T>
struct has_data_impl<T, void_t<decltype(declval<T&>().data())>> : is_pointer<decltype(declval<T&>().data())>
{};

template <typename T, std::size_t N>
struct has_data_impl<T[N], void> : true_type
{};

} // namespace detail

// Member size(), or a bounded array.
template <typename T>
struct has_size : detail::has_size_impl<typename remove_reference<T>::type>
{};

// Member data() returning a pointer, or a bounded array.
template <typename T>
struct has_data : detail::has_data_impl<typename remove_reference<T>::type>
{};

template <typename T>
struct has_data_and_size : bool_constant<has_data<T>::value && has_size<T>::value>
{};

} // namespace traits
} // namespace vx
