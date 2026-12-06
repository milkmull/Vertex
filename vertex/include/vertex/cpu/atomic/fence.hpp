#pragma once

#include "vertex/cpu/atomic/memory_order.hpp"
#include "vertex/cpu/atomic/_fence/fence_ops.hpp"

namespace vx {
namespace cpu {
namespace atomic { 

VX_FORCE_INLINE void compiler_barrier(memory_order order) noexcept
{
    detail::fence_operations::compiler_barrier(order);
}

VX_FORCE_INLINE void thread_fence(memory_order order) noexcept
{
    detail::fence_operations::thread_fence(order);
}

} // namespace atomic
} // namespace cpu
} // namespace vx
