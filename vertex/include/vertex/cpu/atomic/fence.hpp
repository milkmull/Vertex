#pragma once

#include "vertex/cpu/atomic/memory_order.hpp"
#include "vertex/cpu/atomic/_fence/fence_ops.hpp"

namespace vx {
namespace cpu {

template <memory_order Order>
VX_FORCE_INLINE void compiler_barrier() noexcept
{
    _atomic_priv::fence_operations::compiler_barrier<Order>();
}

template <memory_order Order>
VX_FORCE_INLINE void thread_fence() noexcept
{
    _atomic_priv::fence_operations::thread_fence<Order>();
}

} // namespace cpu
} // namespace vx
