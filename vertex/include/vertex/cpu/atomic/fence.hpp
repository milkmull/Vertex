#pragma once

#include "vertex/cpu/atomic/memory_order.hpp"
#include "vertex/cpu/atomic/_common/fence_ops.hpp"

namespace vx {
namespace cpu {
namespace atomic { 

VX_FORCE_INLINE void signal_fence(memory_order order) noexcept
{
    detail::fence_ops::signal_fence(order);
}

VX_FORCE_INLINE void thread_fence(memory_order order) noexcept
{
    detail::fence_ops::thread_fence(order);
}

} // namespace atomic
} // namespace cpu
} // namespace vx
