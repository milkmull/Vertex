#pragma once

#include "vertex/config/attributes.hpp"
#include "vertex/cpu/atomic/_backends/emulated/lock_pool.hpp"
#include "vertex/cpu/atomic/_config/capabilities.hpp"
#include "vertex/cpu/atomic/memory_order.hpp"
#include "vertex/cpu/barrier.hpp"

namespace vx {
namespace cpu {
namespace atomic {
namespace detail {

struct fence_ops_emulated
{
    // Stops compiler reordering only; emits no CPU fence.
    static VX_FORCE_INLINE void signal_fence(memory_order order) noexcept
    {
        if (order != memory_order::relaxed)
        {
            cpu::compiler_barrier();
        }
    }

#if !defined(VX_CPU_ATOMIC_LOCK_FREE_ONLY)

    // Inter-thread fence; also a compiler barrier.
    static VX_FORCE_INLINE void thread_fence(memory_order order) noexcept
    {
        // A fence carries no data dependency, so consume is acquire.
        order = (order == memory_order::consume) ? memory_order::acquire : order;

        if (order != memory_order::relaxed)
        {
            lock_pool::scoped_lock lock(nullptr);
        }
    }

#else // defined(VX_CPU_ATOMIC_LOCK_FREE_ONLY)

    // Dummy template parameter keeps the assert dependent, so it only fires if
    // something actually calls thread_fence. Call sites don't change.
    template <typename Dummy = void>
    static VX_FORCE_INLINE void thread_fence(memory_order) noexcept
    {
        static_assert(lock_pool::unavailable<Dummy>::value,
            "thread_fence requires the lock-based emulated backend, which is disabled by "
            "VX_CPU_ATOMIC_LOCK_FREE_ONLY, and the selected backend does not provide it");
    }

#endif // !defined(VX_CPU_ATOMIC_LOCK_FREE_ONLY)
};

using fence_arch_ops = fence_ops_emulated;

} // namespace detail
} // namespace atomic
} // namespace cpu
} // namespace vx
