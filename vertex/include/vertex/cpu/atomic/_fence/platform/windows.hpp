#pragma once

#include "vertex/config/attributes.hpp"
#include "vertex/config/export.hpp"
#include "vertex/cpu/atomic/_config/capabilities.hpp"
#include "vertex/cpu/atomic/_config/interlocked.hpp"
#include "vertex/cpu/atomic/_config/platform.hpp"
#include "vertex/cpu/atomic/_emulation/lock_pool.hpp"
#include "vertex/cpu/atomic/memory_order.hpp"

namespace vx {
namespace cpu {
namespace atomic {
namespace detail {

struct fence_ops_windows
{
public:

    // https://github.com/boostorg/atomic/blob/8903e3ab03ab2f08c287608f204770f70cd1d6e9/include/boost/atomic/detail/fence_ops_windows.hpp#L52

    // Stops compiler reordering only; emits no CPU fence.
    template <memory_order Order>
    static VX_FORCE_INLINE void hardware_full_fence() noexcept
    {
        uint32_t dummy;
        VX_DETAIL_CPU_ATOMIC_INTERLOCKED_INCREMENT32(&dummy);
    }

    // Stops compiler reordering only; emits no CPU fence.
    template <memory_order Order>
    static VX_FORCE_INLINE void compiler_barrier() noexcept
    {
        if constexpr (Order != memory_order::relaxed)
        {
            VX_DETAIL_CPU_ATOMIC_COMPILER_BARRIER();
        }
    }

    template <memory_order Order>
    static VX_FORCE_INLINE void thread_fence() noexcept
    {
        if constexpr (Order != memory_order::relaxed)
        {
            VX_DETAIL_CPU_ATOMIC_COMPILER_BARRIER();

            if constexpr (Order == memory_order::seq_cst)
            {
                hardware_full_fence<Order>();
            }

            VX_DETAIL_CPU_ATOMIC_COMPILER_BARRIER();
        }
    }
};

using fence_operations = fence_ops_windows;

} // namespace detail
} // namespace atomic
} // namespace cpu
} // namespace vx
