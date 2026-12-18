#pragma once

#include "vertex/core/_traits/add_rvalue_reference.hpp"

namespace vx {
namespace traits {

template <typename T>
typename add_rvalue_reference<T>::type declval() noexcept; // as unevaluated operand

} // namespace traits
} // namespace vx
