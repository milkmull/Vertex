#pragma once

#include "vertex/config/types.hpp"
#include "vertex/cpu/atomic/_config/platform.hpp"

#if defined(VX_DETAIL_CPU_ATOMIC_BACKEND_HEADER)

// clang-format off
    #include VX_DETAIL_CPU_ATOMIC_BACKEND_HEADER(vertex/cpu/atomic/_fence)
// clang-format on

#else

    #include "vertex/cpu/atomic/_fence/fence_arch_ops.hpp"

namespace vx {
namespace cpu {
namespace atomic {
namespace detail {

using fence_operations = fence_arch_operations;

} // namespace detail
} // namespace atomic
} // namespace cpu
} // namespace vx

#endif
