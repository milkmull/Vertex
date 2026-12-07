/*
 * Distributed under the Boost Software License, Version 1.0.
 * (See accompanying file LICENSE_1_0.txt or copy at
 * http://www.boost.org/LICENSE_1_0.txt)
 *
 * Copyright (c) 2020-2025 Andrey Semashev
 */

// Based on: https://github.com/boostorg/atomic/blob/develop/include/boost/atomic/detail/fence_ops_gcc_atomic.hpp

#pragma once

#include "vertex/config/attributes.hpp"
#include "vertex/cpu/atomic/_config/capabilities.hpp"
#include "vertex/cpu/atomic/_config/thread_sanitizer.hpp"
#include "vertex/cpu/atomic/memory_order.hpp"

namespace vx {
namespace cpu {
namespace atomic {
namespace detail {

struct fence_osp_gcc_atomic
{
public:

    static VX_FORCE_INLINE void signal_fence(memory_order order) noexcept
    {
        __atomic_signal_fence(VX_DETAIL_CPU_ATOMIC_GCC_ATOMIC_ORDER(order));
    }

    static VX_FORCE_INLINE void thread_fence(memory_order order) noexcept
    {
#if !defined(VX_DETAIL_CPU_ATOMIC_DETAIL_TSAN) && (defined(__x86_64__) || defined(__i386__))

        if (order != memory_order::seq_cst)
        {
            __atomic_thread_fence(VX_DETAIL_CPU_ATOMIC_GCC_ATOMIC_ORDER(order));
        }
        else
        {
            // gcc, clang, icc and probably other compilers generate mfence for a seq_cst fence,
            // while a dummy lock-prefixed instruction would be enough and faster. See the comment in fence_ops_gcc_x86.hpp.
            fence_arch_operations::thread_fence(order);
        }

#else

        __atomic_thread_fence(VX_DETAIL_CPU_ATOMIC_GCC_ATOMIC_ORDER(order));

#endif
    }
};

using fence_arch_ops = fence_osp_gcc_atomic;

} // namespace detail
} // namespace atomic
} // namespace cpu
} // namespace vx
