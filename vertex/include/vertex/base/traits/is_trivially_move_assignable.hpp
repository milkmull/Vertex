#pragma once

#include "vertex/base/traits/add_lvalue_reference.hpp"
#include "vertex/base/traits/add_rvalue_reference.hpp"
#include "vertex/base/traits/is_trivially_assignable.hpp"

namespace vx {
namespace traits {

template <typename T>
struct is_trivially_move_assignable : is_trivially_assignable<typename add_lvalue_reference<T>::type, typename add_rvalue_reference<T>::type>
{};

} // namespace traits
} // namespace vx
