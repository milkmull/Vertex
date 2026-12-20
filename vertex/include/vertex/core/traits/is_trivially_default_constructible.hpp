#pragma once

#include "vertex/core/traits/is_trivially_constructible.hpp"

namespace vx {
namespace traits {

template <typename T>
struct is_trivially_default_constructible : is_trivially_constructible<T>
{};

} // namespace traits
} // namespace vx
