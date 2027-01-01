#pragma once

#include <iterator>

#include "vertex/core/requires.hpp"
#include "vertex/core/traits/bool_constant.hpp"
#include "vertex/core/traits/conditional.hpp"
#include "vertex/core/traits/is_base_of.hpp"
#include "vertex/core/traits/is_convertible.hpp"
#include "vertex/core/traits/is_object.hpp"
#include "vertex/core/traits/is_pointer.hpp"
#include "vertex/core/traits/is_same.hpp"
#include "vertex/core/traits/is_volatile.hpp"
#include "vertex/core/traits/make_void.hpp"
#include "vertex/core/traits/remove_cv.hpp"
#include "vertex/core/traits/remove_reference.hpp"

namespace vx {
namespace traits {
namespace detail {

struct no_iterator_traits
{};

// Class types: defer to std. Pointers: only object pointers have traits, so
// void* and function pointers never reach std::iterator_traits (a hard error
// before C++20).
template <typename T>
struct safe_iterator_traits : std::iterator_traits<T>
{};

template <typename T>
struct safe_iterator_traits<T*> : conditional<is_object<T>::value, std::iterator_traits<T*>, no_iterator_traits>::type
{};

} // namespace detail

template <typename T, typename = void>
struct iter_category
{};

template <typename T>
struct iter_category<T, void_t<typename detail::safe_iterator_traits<T>::iterator_category>>
{
    using type = typename detail::safe_iterator_traits<T>::iterator_category;
};

template <typename T>
using iter_category_t = typename iter_category<T>::type;

//==============================================================================

template <typename T, typename = void>
struct iter_value
{};

template <typename T>
struct iter_value<T, void_t<typename detail::safe_iterator_traits<T>::value_type>>
{
    using type = typename detail::safe_iterator_traits<T>::value_type;
};

template <typename T>
using iter_value_t = typename iter_value<T>::type;

//==============================================================================

template <typename T, typename = void>
struct iter_reference
{};

template <typename T>
struct iter_reference<T, void_t<typename detail::safe_iterator_traits<T>::reference>>
{
    using type = typename detail::safe_iterator_traits<T>::reference;
};

template <typename T>
using iter_reference_t = typename iter_reference<T>::type;

template <typename T, typename = void>
struct iter_difference
{};

//==============================================================================

template <typename T>
struct iter_difference<T, void_t<typename detail::safe_iterator_traits<T>::difference_type>>
{
    using type = typename detail::safe_iterator_traits<T>::difference_type;
};

template <typename T>
using iter_difference_t = typename iter_difference<T>::type;

//==============================================================================

template <typename T, typename = void>
struct iter_pointer
{};

template <typename T>
struct iter_pointer<T, void_t<typename detail::safe_iterator_traits<T>::pointer>>
{
    using type = typename detail::safe_iterator_traits<T>::pointer;
};

template <typename T>
using iter_pointer_t = typename iter_pointer<T>::type;

//==============================================================================
// is iterator
//==============================================================================

template <typename T, typename = void>
struct is_iterator : false_type
{};

template <typename T>
struct is_iterator<T, void_t<typename iter_category<T>::type>> : true_type
{};

//==============================================================================
// iterator categories
//==============================================================================

namespace detail {

// True if T is an iterator whose category is Tag or derives from it.
// SFINAE-friendly: false for non-iterators.
template <typename T, typename Tag, typename = void>
struct iterator_category_at_least : false_type
{};

template <typename T, typename Tag>
struct iterator_category_at_least<T, Tag, void_t<typename iter_category<T>::type>> : bool_constant<is_base_of<Tag, typename iter_category<T>::type>::value>
{};

} // namespace detail

template <typename T>
struct is_input_iterator : detail::iterator_category_at_least<T, std::input_iterator_tag>
{};

template <typename T>
struct is_forward_iterator : detail::iterator_category_at_least<T, std::forward_iterator_tag>
{};

template <typename T>
struct is_bidirectional_iterator : detail::iterator_category_at_least<T, std::bidirectional_iterator_tag>
{};

template <typename T>
struct is_random_access_iterator : detail::iterator_category_at_least<T, std::random_access_iterator_tag>
{};

//==============================================================================

// Iterator that is a class type (not a raw pointer). Useful for overloads
// where pointers get a memcpy/memmove fast path.
template <typename T>
struct is_non_pointer_iterator : bool_constant<is_iterator<T>::value && !is_pointer<typename remove_cv<T>::type>::value>
{};

//==============================================================================

// Input iterator whose value_type is exactly V. Useful for constraining
// overloads such as assign(It first, It last).
template <typename It, typename V, typename = void>
struct is_iterator_of : false_type
{};

template <typename It, typename V>
struct is_iterator_of<It, V, void_t<typename iter_value<It>::type>> : bool_constant<is_input_iterator<It>::value && is_same<typename iter_value<It>::type, V>::value>
{};

//==============================================================================
// is contiguous iterator
//==============================================================================

// True for pointers to object types. Opt in your own iterators by specializing:
// template <> struct vx::traits::is_contiguous_iterator<my_iter> : true_type {};

namespace detail {

#if defined(__cpp_lib_concepts)
template <typename T>
struct is_contiguous_iterator_impl : bool_constant<std::contiguous_iterator<T>>
{};
#else
template <typename T>
struct is_contiguous_iterator_impl : false_type
{};
#endif

template <typename T>
struct is_contiguous_iterator_impl<T*> : bool_constant<is_object<T>::value>
{};

} // namespace detail

template <typename T>
struct is_contiguous_iterator : detail::is_contiguous_iterator_impl<typename remove_cv<T>::type>
{};

//==============================================================================
// bonus helpers
//==============================================================================

template <typename It1, typename It2>
struct iterators_are_contiguous : bool_constant<is_contiguous_iterator<It1>::value && is_contiguous_iterator<It2>::value>
{};

template <typename It>
struct iterator_is_volatile : bool_constant<is_volatile<typename remove_reference<iter_reference_t<It>>::type>::value>
{};

//==============================================================================
// is contiguous iterator of
//==============================================================================

namespace detail {

template <typename It, typename T, bool = is_contiguous_iterator<It>::value>
struct is_contiguous_iterator_of_impl : bool_constant<is_same<typename remove_cv<iter_value_t<It>>::type, typename remove_cv<T>::type>::value && !iterator_is_volatile<It>::value>
{};

template <typename It, typename T>
struct is_contiguous_iterator_of_impl<It, T, false> : false_type
{};

} // namespace detail

// Contiguous iterator over elements that are exactly T, ignoring const. This means
// that mem::to_address(it) is usable as a const T*, so a range can be passed on as
// pointer and size. False for volatile elements.
template <typename It, typename T>
struct is_contiguous_iterator_of : detail::is_contiguous_iterator_of_impl<typename remove_cv<It>::type, T>
{};

} // namespace traits
} // namespace vx
