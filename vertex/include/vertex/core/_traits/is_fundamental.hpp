#pragma once

#include "vertex/core/_traits/bool_constant.hpp"
#include "vertex/core/_traits/is_integral.hpp"
#include "vertex/core/_traits/is_void.hpp"

namespace vx {
namespace traits {

template <class T>
struct is_fundamental : public bool_constant<is_integral<T>::value || is_void<T>::value>
{};

} // namespace traits
} // namespace vx
