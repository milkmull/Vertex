#pragma once

#include "vertex/core/_traits/bool_constant.hpp"
#include "vertex/core/_traits/is_arithmetic.hpp"
#include "vertex/core/_traits/is_enum.hpp"
#include "vertex/core/_traits/is_member_pointer.hpp"
#include "vertex/core/_traits/is_null_pointer.hpp"
#include "vertex/core/_traits/is_pointer.hpp"

namespace vx {
namespace traits {

template <typename T>
struct is_scalar : public bool_constant<is_arithmetic<T>::value || is_enum<T>::value || is_pointer<T>::value || is_member_pointer<T>::value || is_null_pointer<T>::value>
{};

} // namespace traits
} // namespace vx
