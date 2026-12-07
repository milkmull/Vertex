/*
 * Distributed under the Boost Software License, Version 1.0.
 * (See accompanying file LICENSE_1_0.txt or copy at
 * http://www.boost.org/LICENSE_1_0.txt)
 *
 * Copyright (c) 2020-2025 Andrey Semashev
 */

// Based on: https://github.com/boostorg/atomic/blob/develop/include/boost/atomic/detail/fence_ops_msvc_arm.hpp

#pragma once

#include "vertex/config/attributes.hpp"
#include "vertex/config/compiler.hpp"
#include "vertex/config/types.hpp"
#include "vertex/cpu/atomic/_config/capabilities.hpp"
#include "vertex/cpu/atomic/_config/interlocked.hpp"
#include "vertex/cpu/atomic/memory_order.hpp"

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

    // Stops compiler reordering only; emits no CPU fence.
    static VX_FORCE_INLINE void hardware_full_fence(memory_order order) noexcept
    {
        __dmb(0xB); // _ARM_BARRIER_ISH, see armintr.h from MSVC 11 and later
    }

    static VX_FORCE_INLINE void compiler_barrier(memory_order order) noexcept
    {
        if (order != memory_order::relaxed)
        {
            VX_DETAIL_CPU_ATOMIC_COMPILER_BARRIER();
        }
    }

    static VX_FORCE_INLINE void thread_fence(memory_order order) noexcept
    {
        if (order == memory_order::seq_cst)
        {
            // See the comment in fence_ops_gcc_x86.hpp as to why we're not using mfence here.
            // We're not using __faststorefence() here because it generates an atomic operation
            // on [rsp]/[esp] location, which may alias valid data and cause false data dependency.
            uint32_t dummy;
            VX_DETAIL_CPU_ATOMIC_INTERLOCKED_INCREMENT32(&dummy);
        }
        else if (order == memory_order::relaxed)
        {
            VX_DETAIL_CPU_ATOMIC_COMPILER_BARRIER();
        }
    }
};

using fence_arch_ops = fence_arch_ops_msvc_arm;

} // namespace detail
} // namespace atomic
} // namespace cpu
} // namespace vx
