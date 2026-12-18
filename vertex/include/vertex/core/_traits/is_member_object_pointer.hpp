#pragma once

#include "vertex/core/_traits/bool_constant.hpp"
#include "vertex/core/_traits/is_member_function_pointer.hpp"
#include "vertex/core/_traits/is_member_pointer.hpp"

namespace vx {
namespace traits {

template <class T>
struct is_member_object_pointer : public bool_constant<is_member_pointer<T>::value && !is_member_function_pointer<T>::value>
{};

} // namespace traits
} // namespace vx
