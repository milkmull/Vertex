#pragma once

#include "vertex/cpu/atomic/memory_order.hpp"
#include "vertex/cpu/atomic/_fence/fence_ops.hpp"

namespace vx {
namespace cpu {
namespace atomic {

template <memory_order Order>
VX_FORCE_INLINE void compiler_barrier() noexcept
{
    detail::fence_operations::compiler_barrier<Order>();
}

template <memory_order Order>
VX_FORCE_INLINE void thread_fence() noexcept
{
    detail::fence_operations::thread_fence<Order>();
}

} // namespace atomic
} // namespace cpu
} // namespace vx
