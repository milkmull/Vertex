#pragma once

#include "vertex/cpu/_config/platform.hpp"
#include VX_DETAIL_CPU_BACKEND_HEADER(pause)

namespace vx {
namespace cpu {
namespace detail {

using pause_ops = VX_DETAIL_CPU_BACKEND_TYPE(pause_ops);

} // namespace detail
} // namespace cpu
} // namespace vx
