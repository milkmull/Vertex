#pragma once

#include "vertex/config/attributes.hpp"
#include "vertex/cpu/atomic/fence.hpp"
#include "vertex/std/atomic/memory_order.hpp"

namespace vx {
namespace atomic {

// Compiler barrier only; emits no CPU fence.
VX_FORCE_INLINE void signal_fence(memory_order order) noexcept
{
    cpu::atomic::compiler_barrier(order);
}

// Inter-thread fence; also a compiler barrier.
VX_FORCE_INLINE void thread_fence(memory_order order) noexcept
{
    cpu::atomic::thread_fence(order);
}

} // namespace atomic
} // namespace vx
