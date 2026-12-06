#pragma once

#include "vertex/config/types.hpp"
#include "vertex/cpu/atomic/_config/platform.hpp"

#if defined(VX_DETAIL_CPU_ATOMIC_BACKEND)

// Compiler/OS backend (gcc_atomic, windows, ...) declares fence_operations itself.
    #include VX_DETAIL_CPU_ATOMIC_BACKEND_HEADER(fence)

#else

    #include "vertex/cpu/atomic/_common/fence_arch_ops.hpp"

namespace vx {
namespace cpu {
namespace atomic {
namespace detail {

// No compiler backend: use whatever the arch layer resolved to
// (arch backend, or the emulated fallback).
using fence_ops = fence_arch_ops;

} // namespace detail
} // namespace atomic
} // namespace cpu
} // namespace vx

#endif
