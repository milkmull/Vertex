
#pragma once

#include "vertex/core/traits/requires.hpp"

namespace vx {

#define VX_REQUIRES(...) VX_TRAITS_REQUIRES(__VA_ARGS__)
#define VX_FN_REQUIRES(...) VX_TRAITS_FN_REQUIRES(__VA_ARGS__)

} // namespace vx
