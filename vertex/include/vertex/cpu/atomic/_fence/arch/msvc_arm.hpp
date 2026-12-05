#pragma once

#include "vertex/config/attributes.hpp"
#include "vertex/config/export.hpp"
#include "vertex/cpu/atomic/_config/capabilities.hpp"
#include "vertex/cpu/atomic/_config/interlocked.hpp"
#include "vertex/cpu/atomic/_config/platform.hpp"
#include "vertex/cpu/atomic/_emulation/lock_pool.hpp"
#include "vertex/cpu/atomic/memory_order.hpp"

#if VX_HAS_HEADER(<armintr.h>)
    #include <armintr.h> // __dmb()
#endif

namespace vx {
namespace cpu {
namespace atomic {
namespace detail {

// https://github.com/boostorg/atomic/blob/8903e3ab03ab2f08c287608f204770f70cd1d6e9/include/boost/atomic/detail/fence_arch_ops_msvc_arm.hpp

struct fence_arch_ops_msvc_arm
{
public:

    // Stops compiler reordering only; emits no CPU fence.
    template <memory_order Order>
    static VX_FORCE_INLINE void hardware_full_fence() noexcept
    {
        __dmb(0xB); // _ARM_BARRIER_ISH, see armintr.h from MSVC 11 and later
    }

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
        if constexpr (Order == memory_order::seq_cst)
        {
            // See the comment in fence_ops_gcc_x86.hpp as to why we're not using mfence here.
            // We're not using __faststorefence() here because it generates an atomic operation
            // on [rsp]/[esp] location, which may alias valid data and cause false data dependency.
            uint32_t dummy;
            VX_DETAIL_CPU_ATOMIC_INTERLOCKED_INCREMENT32(&dummy);
        }
        else if constexpr (Order == memory_order::relaxed)
        {
            VX_DETAIL_CPU_ATOMIC_COMPILER_BARRIER();
        }
    }
};

using fence_arch_operations = fence_arch_ops_msvc_arm;

} // namespace detail
} // namespace atomic
} // namespace cpu
} // namespace vx
