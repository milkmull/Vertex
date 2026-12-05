#pragma once

#include "vertex/config/types.hpp"
#include "vertex/cpu/atomic/_config/platform.hpp"
#include "vertex/cpu/atomic/memory_order.hpp"

#if defined(VX_DETAIL_CPU_ATOMIC_ARCH_BACKEND_HEADER)

// clang-format off
    #include VX_DETAIL_CPU_ATOMIC_ARCH_BACKEND_HEADER(vertex/cpu/atomic/_fence)
// clang-format on

#elif !defined(VX_ATOMIC_LOCK_FREE_ONLY)

    #include "vertex/cpu/atomic/_fence/emulated.hpp"

namespace vx {
namespace cpu {
namespace atomic {
namespace detail {

using fence_arch_operations = fence_ops_emulated;

} // namespace detail
} // namespace atomic
} // namespace cpu
} // namespace vx

#else // VX_ATOMIC_LOCK_FREE_ONLY and no arch backend

namespace vx {
namespace cpu {
namespace atomic {
namespace detail {

struct fence_arch_operations
{
    template <typename = void>
    static void thread_fence(memory_order) noexcept
    {
        static_assert(sizeof(_atomic_priv::fence_arch_operations*) == 0,
            "vx::atomic: no lock-free thread fence is available on this platform "
            "and VX_ATOMIC_LOCK_FREE_ONLY is defined.");
    }

    template <typename = void>
    static void signal_fence(memory_order) noexcept
    {
        static_assert(sizeof(_atomic_priv::fence_arch_operations*) == 0,
            "vx::atomic: no lock-free signal fence is available on this platform "
            "and VX_ATOMIC_LOCK_FREE_ONLY is defined.");
    }
};

} // namespace detail
} // namespace atomic
} // namespace cpu
} // namespace vx

#endif
