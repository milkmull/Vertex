#pragma once

#include "vertex/base/traits/bool_constant.hpp"
#include "vertex/base/traits/is_const.hpp"
#include "vertex/base/traits/is_reference.hpp"

namespace vx {
namespace traits {

template <typename T>
struct is_function : public bool_constant<!is_const<const T>::value && !is_reference<T>::value>
{};

} // namespace traits
} // namespace vx
