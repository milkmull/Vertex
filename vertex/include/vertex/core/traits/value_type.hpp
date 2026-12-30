#pragma once

#include "vertex/core/traits/bool_constant.hpp"
#include "vertex/core/traits/is_same.hpp"
#include "vertex/core/traits/make_void.hpp"
#include "vertex/core/traits/remove_cv.hpp"
#include "vertex/core/traits/remove_cv_ref.hpp"

namespace vx {
namespace traits {

namespace detail {

// No member `type` when T has no discernible value type (SFINAE-friendly).
template <typename T, typename = void>
struct value_type_impl
{};

// Containers, ranges, smart pointers, optional-likes: anything with a nested value_type.
template <typename T>
struct value_type_impl<T, void_t<typename T::value_type>>
{
    using type = typename T::value_type;
};

// Pointers. cv is stripped from the pointee to match iterator_traits<const int*>::value_type == int.
template <typename T>
struct value_type_impl<T*, void>
{
    using type = typename remove_cv<T>::type;
};

// Arrays (bounded and unbounded). remove_cv on the array already strips element cv,
// so these only ever see unqualified element types.
template <typename T, size_t N>
struct value_type_impl<T[N], void>
{
    using type = T;
};

template <typename T>
struct value_type_impl<T[], void>
{
    using type = T;
};

} // namespace detail

// value_type<T>::type is the element type of T, where T may be a container, array,
// pointer, or any class with a nested value_type. References and cv are ignored,
// so value_type<const std::vector<int>&>::type is int.
//
// If T has no value type, `type` is not defined. Detect with void_t or has_value_type.
//
// For iterators, prefer iter_value_t (iterator_traits<I>::value_type): proxy and
// output iterators don't reliably expose a nested value_type.
template <typename T>
struct value_type : detail::value_type_impl<typename remove_cv_ref<T>::type>
{};

template <typename T>
using value_type_t = typename value_type<T>::type;

// Detection helper.
namespace detail {

template <typename T, typename = void>
struct has_value_type_impl : false_type
{};

template <typename T>
struct has_value_type_impl<T, void_t<typename value_type<T>::type>> : true_type
{};

} // namespace detail

template <typename T>
struct has_value_type : detail::has_value_type_impl<T>
{};

namespace detail {

template <typename T, typename U, typename = void>
struct has_value_type_of_impl : false_type
{};

template <typename T, typename U>
struct has_value_type_of_impl<
    T,
    U,
    void_t<typename value_type<T>::type>> : is_same<typename value_type<T>::type, U>
{};

} // namespace detail

template <typename T, typename U>
struct has_value_type_of : detail::has_value_type_of_impl<T, U>
{};

} // namespace traits
} // namespace vx
