#pragma once

#include "vertex/core/traits/is_constructible.hpp"

namespace vx {
namespace traits {

template <typename T>
struct is_default_constructible : is_constructible<T>
{};

} // namespace traits
} // namespace vx
