#pragma once

#include "vertex/cpu/_config/platform.hpp"
#include VX_DETAIL_CPU_BACKEND_HEADER(optimizer)

namespace vx {
namespace cpu {
namespace detail {

using optimizer_ops = VX_DETAIL_CPU_BACKEND_TYPE(optimizer_ops);

} // namespace detail
} // namespace cpu
} // namespace vx
