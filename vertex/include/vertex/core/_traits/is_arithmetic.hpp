#pragma once

#include "vertex/core/_traits/bool_constant.hpp"
#include "vertex/core/_traits/is_floating_point.hpp"
#include "vertex/core/_traits/is_integral.hpp"

namespace vx {
namespace traits {

template <class T>
struct is_arithmetic : public bool_constant<is_integral<T>::value || is_floating_point<T>::value>
{};

} // namespace traits
} // namespace vx
