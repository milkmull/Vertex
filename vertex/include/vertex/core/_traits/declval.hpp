#pragma once

#include "vertex/core/_traits/add_rvalue_reference.hpp"

namespace vx {
namespace traits {

template <typename T>
typename add_rvalue_reference<T>::type declval() noexcept
{
    static_assert(false, "Calling declval is ill-formed, see N4950 [declval]/2.");
}

} // namespace traits
} // namespace vx
