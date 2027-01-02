#pragma once

#include "vertex/base/traits/bool_constant.hpp"
#include "vertex/base/traits/is_function.hpp"
#include "vertex/base/traits/is_reference.hpp"
#include "vertex/base/traits/is_void.hpp"

namespace vx {
namespace traits {

template <class T>
struct is_object : public bool_constant<!is_reference<T>::value && !is_void<T>::value && !is_function<T>::value>
{};

} // namespace traits
} // namespace vx
