#pragma once

#include "vertex/core/_traits/is_swappable_with.hpp"
#include "vertex/core/_traits/add_lvalue_reference.hpp"

namespace vx {
namespace traits {

template <typename T>
struct is_swappable : is_swappable_with<typename add_lvalue_reference<T>::type, typename add_lvalue_reference<T>::type>
{};

} // namespace traits
} // namespace vx
