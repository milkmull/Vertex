#pragma once

#include "vertex/core/traits/bool_constant.hpp"
#include "vertex/core/traits/is_lvalue_reference.hpp"
#include "vertex/core/traits/is_rvalue_reference.hpp"

namespace vx {
namespace traits {

template <typename T>
struct is_reference : public bool_constant<is_lvalue_reference<T>::value || is_rvalue_reference<T>::value>
{};

} // namespace traits
} // namespace vx
