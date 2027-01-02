#pragma once

#include "vertex/base/traits/bool_constant.hpp"
#include "vertex/base/traits/is_fundamental.hpp"

namespace vx {
namespace traits {

template <class T>
struct is_compound : public bool_constant<!is_fundamental<T>::value>
{};

} // namespace traits
} // namespace vx
