#pragma once

#include "vertex/config/attributes.hpp"
#include "vertex/config/export.hpp"
#include "vertex/cpu/atomic/_config/capabilities.hpp"
#include "vertex/cpu/atomic/_config/platform.hpp"
#include "vertex/cpu/atomic/_emulation/lock_pool.hpp"
#include "vertex/cpu/atomic/memory_order.hpp"

namespace vx {
namespace cpu {
namespace atomic {
namespace detail {

#if !defined(VX_ATOMIC_LOCK_FREE_ONLY)

struct fence_ops_emulated
{
private:

    #if VX_DETAIL_CPU_ATOMIC_HAVE_NATIVE_COMPILER_BARRIER

    static void compiler_barrier_impl() noexcept
    {
        VX_DETAIL_CPU_ATOMIC_COMPILER_BARRIER();
    }

    #else

    // Opaque call the compiler must treat as a barrier. Note: LTO / whole-program
    // optimization may inline the empty body and remove the barrier.
    VX_API static void compiler_barrier_impl() noexcept;

    #endif // VX_DETAIL_CPU_ATOMIC_HAVE_NATIVE_COMPILER_BARRIER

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

#endif // !defined(VX_ATOMIC_LOCK_FREE_ONLY)

} // namespace detail
} // namespace atomic
} // namespace cpu
} // namespace vx
