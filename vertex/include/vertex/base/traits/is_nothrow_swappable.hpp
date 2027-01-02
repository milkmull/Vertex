#pragma once

#include "vertex/base/traits/add_lvalue_reference.hpp"
#include "vertex/base/traits/is_nothrow_swappable_with.hpp"

namespace vx {
namespace traits {

template <typename T>
struct is_nothrow_swappable : public is_nothrow_swappable_with<typename add_lvalue_reference<T>::type, typename add_lvalue_reference<T>::type>
{};

} // namespace traits
} // namespace vx
