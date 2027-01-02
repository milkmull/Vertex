#pragma once

#include "vertex/base/traits/bool_constant.hpp"
#include "vertex/base/traits/is_floating_point.hpp"
#include "vertex/base/traits/is_integral.hpp"
#include "vertex/base/traits/is_null_pointer.hpp"
#include "vertex/base/traits/is_void.hpp"

namespace vx {
namespace traits {

template <typename T>
struct is_fundamental : bool_constant<is_integral<T>::value || is_floating_point<T>::value || is_void<T>::value || is_null_pointer<T>::value>
{};

} // namespace traits
} // namespace vx
