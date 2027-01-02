/*
 * Distributed under the Boost Software License, Version 1.0.
 * (See accompanying file LICENSE_1_0.txt or copy at
 * http://www.boost.org/LICENSE_1_0.txt)
 *
 * Copyright (c) 2020-2025 Andrey Semashev
 */

// Based on: https://github.com/boostorg/atomic/blob/develop/include/boost/atomic/detail/fence_ops_windows.hpp

#pragma once

#include "vertex/base/types.hpp"
#include "vertex/config/attributes.hpp"
#include "vertex/cpu/atomic/_config/capabilities.hpp"
#include "vertex/cpu/atomic/_config/interlocked.hpp"
#include "vertex/cpu/atomic/memory_order.hpp"
#include "vertex/cpu/barrier.hpp"

namespace vx {
namespace cpu {
namespace atomic {
namespace detail {

struct fence_ops_windows
{
public:

    // Any interlocked operation is a full barrier.
    static VX_FORCE_INLINE void hardware_full_fence() noexcept
    {
        uint32_t dummy = 0;
        VX_DETAIL_CPU_ATOMIC_INTERLOCKED_INCREMENT32(&dummy);
    }

    // Stops compiler reordering only.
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

            if (order == memory_order::seq_cst)
            {
                hardware_full_fence();
            }

            cpu::compiler_barrier();
        }
    }
};

using fence_ops = fence_ops_windows;

} // namespace detail
} // namespace atomic
} // namespace cpu
} // namespace vx
