#pragma once

#include "vertex/core/_traits/is_trivially_constructible.hpp"
#include "vertex/core/_traits/add_rvalue_reference.hpp"

namespace vx {
namespace traits {

template <typename T>
struct is_trivially_move_constructible : is_trivially_constructible<T, typename add_rvalue_reference<T>::type>
{};

} // namespace traits
} // namespace vx
