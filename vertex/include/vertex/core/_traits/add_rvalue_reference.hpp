#pragma once

#include "vertex/core/_traits/is_reference.hpp"
#include "vertex/core/_traits/is_void.hpp"

namespace vx {
namespace traits {

namespace detail {

template <typename T, bool b>
struct add_rvalue_reference_impl_helper
{
    typedef T type;
};

template <typename T>
struct add_rvalue_reference_impl_helper<T, true>
{
    typedef T&& type;
};

template <typename T>
struct add_rvalue_reference_impl
{
    using type = typename add_rvalue_reference_impl_helper<T, (is_void<T>::value == false && is_reference<T>::value == false)>::type;
};

} // namespace detail

//==============================================================================

template <class T>
struct add_rvalue_reference
{
    using type = typename detail::add_rvalue_reference_impl<T>::type;
};

//==============================================================================

template <class T>
using add_rvalue_reference_t = typename add_rvalue_reference<T>::type;

} // namespace traits
} // namespace vx
