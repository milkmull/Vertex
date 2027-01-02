/*
 * Distributed under the Boost Software License, Version 1.0.
 * (See accompanying file LICENSE_1_0.txt or copy at
 * http://www.boost.org/LICENSE_1_0.txt)
 *
 * Copyright (c) 2020-2025 Andrey Semashev
 */

// Based on: https://github.com/boostorg/atomic/blob/develop/include/boost/atomic/detail/fence_arch_ops_gcc_aarch64.hpp

#pragma once

#include "vertex/config/attributes.hpp"
#include "vertex/cpu/atomic/memory_order.hpp"
#include "vertex/cpu/barrier.hpp"

namespace vx {
namespace cpu {
namespace atomic {
namespace detail {

// Fence operations for AArch64
struct fence_arch_ops_gcc_aarch64
{
    static VX_FORCE_INLINE void thread_fence(memory_order order) noexcept
    {
        if (order != memory_order::relaxed)
        {
            if (order == memory_order::consume || order == memory_order::acquire)
            {
                __asm__ __volatile__("dmb ishld\n\t" ::: "memory");
            }
            else
            {
                __asm__ __volatile__("dmb ish\n\t" ::: "memory");
            }
        }
    }

    static VX_FORCE_INLINE void signal_fence(memory_order order) noexcept
    {
        if (order != memory_order::relaxed)
        {
            cpu::compiler_barrier();
        }
    }
};

using fence_arch_ops = fence_arch_ops_gcc_aarch64;

} // namespace detail
} // namespace atomic
} // namespace cpu
} // namespace vx
