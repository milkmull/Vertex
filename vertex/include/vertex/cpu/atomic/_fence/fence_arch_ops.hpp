#pragma once

#include "vertex/config/types.hpp"
#include "vertex/cpu/atomic/platform.hpp"

#if defined(VX_PRIV_ATOMIC_ARCH_BACKEND_HEADER)

// clang-format off
    #include VX_PRIV_ATOMIC_ARCH_BACKEND_HEADER(vertex/cpu/atomic/_fence)
// clang-format on

#else

    #include "vertex/cpu/atomic/_fence/emulated.hpp"

namespace vx {
namespace cpu {
namespace _atomic_priv {

using fence_arch_operations = emulated_fence_ops;

} // namespace _atomic_priv
} // namespace cpu
} // namespace vx

#endif
