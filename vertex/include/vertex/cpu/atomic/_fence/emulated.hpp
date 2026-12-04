#pragma once

#include "vertex/config/attributes.hpp"
#include "vertex/config/export.hpp"
#include "vertex/cpu/atomic/capabilities.hpp"
#include "vertex/cpu/atomic/lock_pool.hpp"
#include "vertex/cpu/atomic/platform.hpp"
#include "vertex/cpu/memory_order.hpp"

namespace vx {
namespace cpu {
namespace _atomic_priv {

struct emulated_fence_ops
{
private:

    #if !defined(VX_PRIV_ATOMIC_HAS_NATIVE_COMPILER_BARRIER)

    // Opaque call the compiler must treat as a barrier. Note: LTO / whole-program
    // optimization may inline the empty body and remove the barrier.
    VX_API static void compiler_barrier_impl() noexcept;

    #else

    static void compiler_barrier_impl() noexcept
    {
        VX_COMPILER_BARRIER();
    }

    #endif

public:

    // Stops compiler reordering only; emits no CPU fence.
    template <memory_order Order>
    static VX_FORCE_INLINE void compiler_barrier() noexcept
    {
        if constexpr (Order != memory_order::relaxed)
        {
            compiler_barrier_impl();
        }
    }

    // Inter-thread fence; also a compiler barrier.
    template <memory_order Order>
    static VX_FORCE_INLINE void thread_fence() noexcept
    {
        // A fence carries no data dependency, so consume is acquire.
        constexpr memory_order order =
            (Order == memory_order::consume) ? memory_order::acquire : Order;

        if constexpr (order != memory_order::relaxed)
        {
            _lock_pool::scoped_lock lock(nullptr);
        }
    }
};

} // namespace _atomic_priv
} // namespace cpu
} // namespace vx
