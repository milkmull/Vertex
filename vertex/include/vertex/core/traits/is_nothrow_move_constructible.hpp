#pragma once

#include "vertex/core/traits/add_rvalue_reference.hpp"
#include "vertex/core/traits/is_nothrow_constructible.hpp"

namespace vx {
namespace traits {

template <typename T>
struct is_nothrow_move_constructible : is_nothrow_constructible<T, typename add_rvalue_reference<T>::type>
{};

} // namespace traits
} // namespace vx
