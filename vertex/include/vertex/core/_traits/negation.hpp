#pragma once

#include "vertex/core/_traits/bool_constant.hpp"

namespace vx {
namespace traits {

template <typename T>
struct negation : bool_constant<!bool(T::value)>
{};

} // namespace traits
} // namespace vx
