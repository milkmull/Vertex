#pragma once

#include "vertex/core/traits/bool_constant.hpp"
#include "vertex/core/traits/is_const.hpp"
#include "vertex/core/traits/is_reference.hpp"

namespace vx {
namespace traits {

template <typename T>
struct is_function : public bool_constant<!is_const<const T>::value && !is_reference<T>::value>
{};

} // namespace traits
} // namespace vx
