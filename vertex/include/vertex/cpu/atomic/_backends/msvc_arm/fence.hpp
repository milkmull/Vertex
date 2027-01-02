/*
 * Distributed under the Boost Software License, Version 1.0.
 * (See accompanying file LICENSE_1_0.txt or copy at
 * http://www.boost.org/LICENSE_1_0.txt)
 *
 * Copyright (c) 2020-2025 Andrey Semashev
 */

// Based on: https://github.com/boostorg/atomic/blob/develop/include/boost/atomic/detail/fence_ops_msvc_arm.hpp

#pragma once

#include "vertex/base/types.hpp"
#include "vertex/config/attributes.hpp"
#include "vertex/config/compiler.hpp"
#include "vertex/cpu/atomic/_config/capabilities.hpp"
#include "vertex/cpu/atomic/_config/interlocked.hpp"
#include "vertex/cpu/atomic/memory_order.hpp"
#include "vertex/cpu/barrier.hpp"

extern "C" void __dmb(unsigned int);
#if defined(VX_COMPILER_MSVC)
    #pragma intrinsic(__dmb)
#endif

namespace vx {
namespace cpu {
namespace atomic {
namespace detail {

struct fence_arch_ops_msvc_arm
{
public:

    static VX_FORCE_INLINE void hardware_full_fence() noexcept
    {
        __dmb(0xB); // _ARM_BARRIER_ISH, see armintr.h from MSVC 11 and later
    }

    // Stops compiler reordering only; emits no CPU fence.
    static VX_FORCE_INLINE void signal_fence(memory_order order) noexcept
    {
        if (order != memory_order::relaxed)
        {
            cpu::compiler_barrier();
        }
    }

    static VX_FORCE_INLINE void thread_fence(memory_order order) noexcept
    {
        if (order != memory_order::relaxed)
        {
            cpu::compiler_barrier();
            hardware_full_fence();
            cpu::compiler_barrier();
        }
    }
};

using fence_arch_ops = fence_arch_ops_msvc_arm;

} // namespace detail
} // namespace atomic
} // namespace cpu
} // namespace vx
