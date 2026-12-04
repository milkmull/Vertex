#pragma once

#include "vertex/config/attributes.hpp"
#include "vertex/cpu/atomic/fence.hpp"
#include "vertex/std/atomic/memory_order.hpp"

namespace vx {
namespace atomic {

// Compiler barrier only; emits no CPU fence.
template <memory_order Order>
VX_FORCE_INLINE void signal_fence() noexcept
{
    cpu::compiler_barrier<Order>();
}

// Inter-thread fence; also a compiler barrier.
template <memory_order Order>
VX_FORCE_INLINE void thread_fence() noexcept
{
    cpu::thread_fence<Order>();
}

} // namespace atomic
} // namespace vx
