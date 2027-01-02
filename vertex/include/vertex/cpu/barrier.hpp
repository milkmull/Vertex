#pragma once

#include "vertex/config/attributes.hpp"
#include "vertex/cpu/_common/barrier_ops.hpp"

// Low level barriers. Prefer atomics with a memory order, or cpu::atomic::thread_fence,
// for communication between threads: these do not make plain reads and writes atomic.

namespace vx {
namespace cpu {

// Stops the compiler from moving memory accesses across it. Emits no instructions, so the
// cpu may still reorder them.
VX_FORCE_INLINE void compiler_barrier() noexcept
{
    detail::barrier_ops::compiler_barrier();
}

//=============================================================================
// cpu barriers
//
// Each is also a compiler barrier. The comments are the only guarantees: some targets
// order more than this. Using one on an unknown compiler is a compile error. They are
// templates so that the error does not appear until then: do not pass Ops.
//=============================================================================

// Reads before it finish before reads after it.
template <typename Ops = detail::barrier_ops>
VX_FORCE_INLINE void read_barrier() noexcept
{
    Ops::read_barrier();
}

// Writes before it finish before writes after it.
template <typename Ops = detail::barrier_ops>
VX_FORCE_INLINE void write_barrier() noexcept
{
    Ops::write_barrier();
}

// All reads and writes before it finish before any after it.
template <typename Ops = detail::barrier_ops>
VX_FORCE_INLINE void full_barrier() noexcept
{
    Ops::full_barrier();
}

} // namespace cpu
} // namespace vx
