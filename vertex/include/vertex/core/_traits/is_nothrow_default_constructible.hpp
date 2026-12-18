#pragma once

#include "vertex/core/_traits/is_nothrow_constructible.hpp"

namespace vx {
namespace traits {

template <typename T>
struct is_nothrow_default_constructible : is_nothrow_constructible<T>
{};

} // namespace traits
} // namespace vx
