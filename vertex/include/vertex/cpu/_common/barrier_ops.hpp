#pragma once

#include "vertex/cpu/_config/platform.hpp"
#include VX_DETAIL_CPU_BACKEND_HEADER(barrier)

namespace vx {
namespace cpu {
namespace detail {

using barrier_ops = VX_DETAIL_CPU_BACKEND_TYPE(barrier_ops);

} // namespace detail
} // namespace cpu
} // namespace vx
