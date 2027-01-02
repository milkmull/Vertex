#pragma once

#include "vertex/base/traits/add_const.hpp"
#include "vertex/base/traits/add_lvalue_reference.hpp"
#include "vertex/base/traits/is_trivially_assignable.hpp"

namespace vx {
namespace traits {

template <typename T>
struct is_trivially_copy_assignable : is_trivially_assignable<typename add_lvalue_reference<T>::type, typename add_lvalue_reference<typename add_const<T>::type>::type>
{};

} // namespace traits
} // namespace vx
