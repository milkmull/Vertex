#pragma once

#include "vertex/config/attributes.hpp"

namespace vx {
namespace cpu {
namespace detail {

struct barrier_ops_gcc
{
    static VX_FORCE_INLINE void compiler_barrier() noexcept
    {
        __asm__ __volatile__("" ::: "memory");
    }

    static VX_FORCE_INLINE void read_barrier() noexcept
    {
        __atomic_thread_fence(__ATOMIC_ACQUIRE);
    }

    static VX_FORCE_INLINE void write_barrier() noexcept
    {
        __atomic_thread_fence(__ATOMIC_RELEASE);
    }

    static VX_FORCE_INLINE void full_barrier() noexcept
    {
        __atomic_thread_fence(__ATOMIC_SEQ_CST);
    }
};

} // namespace detail
} // namespace cpu
} // namespace vx
