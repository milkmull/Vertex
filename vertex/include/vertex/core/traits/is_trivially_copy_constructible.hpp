#pragma once

#include "vertex/core/traits/add_const.hpp"
#include "vertex/core/traits/add_lvalue_reference.hpp"
#include "vertex/core/traits/is_trivially_constructible.hpp"

namespace vx {
namespace traits {

template <typename T>
struct is_trivially_copy_constructible : public is_trivially_constructible<T, typename add_lvalue_reference<typename add_const<T>::type>::type>
{};

} // namespace traits
} // namespace vx
