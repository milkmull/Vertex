#pragma once

#include "vertex/core/traits/add_lvalue_reference.hpp"
#include "vertex/core/traits/add_rvalue_reference.hpp"
#include "vertex/core/traits/is_nothrow_assignable.hpp"

namespace vx {
namespace traits {

template <typename T>
struct is_nothrow_move_assignable : is_nothrow_assignable<typename add_lvalue_reference<T>::type, typename add_rvalue_reference<T>::type>
{};

} // namespace traits
} // namespace vx
