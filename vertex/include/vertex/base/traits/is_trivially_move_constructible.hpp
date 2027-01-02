#pragma once

#include "vertex/base/traits/add_rvalue_reference.hpp"
#include "vertex/base/traits/is_trivially_constructible.hpp"

namespace vx {
namespace traits {

template <typename T>
struct is_trivially_move_constructible : is_trivially_constructible<T, typename add_rvalue_reference<T>::type>
{};

} // namespace traits
} // namespace vx
