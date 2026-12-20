#pragma once

#include "vertex/core/traits/add_const.hpp"
#include "vertex/core/traits/add_lvalue_reference.hpp"
#include "vertex/core/traits/is_assignable.hpp"

namespace vx {
namespace traits {

template <typename T>
struct is_copy_assignable : is_assignable<typename add_lvalue_reference<T>::type, typename add_lvalue_reference<typename add_const<T>::type>::type>
{};


} // namespace traits
} // namespace vx
