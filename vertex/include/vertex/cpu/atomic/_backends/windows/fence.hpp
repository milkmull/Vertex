/*
 * Distributed under the Boost Software License, Version 1.0.
 * (See accompanying file LICENSE_1_0.txt or copy at
 * http://www.boost.org/LICENSE_1_0.txt)
 *
 * Copyright (c) 2020-2025 Andrey Semashev
 */

// Based on: https://github.com/boostorg/atomic/blob/develop/include/boost/atomic/detail/fence_ops_windows.hpp

#pragma once

#include "vertex/config/attributes.hpp"
#include "vertex/config/types.hpp"
#include "vertex/cpu/atomic/_config/capabilities.hpp"
#include "vertex/cpu/atomic/_config/interlocked.hpp"
#include "vertex/cpu/atomic/memory_order.hpp"

namespace vx {
namespace cpu {
namespace atomic {
namespace detail {

struct fence_ops_windows
{
public:

    // Stops compiler reordering only; emits no CPU fence.
    static VX_FORCE_INLINE void hardware_full_fence(memory_order order) noexcept
    {
        uint32_t dummy;
        VX_DETAIL_CPU_ATOMIC_INTERLOCKED_INCREMENT32(&dummy);
    }

    // Stops compiler reordering only.
    static VX_FORCE_INLINE void compiler_barrier(memory_order order) noexcept
    {
        if (order != memory_order::relaxed)
        {
            VX_DETAIL_CPU_ATOMIC_COMPILER_BARRIER();
        }
    }

    static VX_FORCE_INLINE void thread_fence(memory_order order) noexcept
    {
        if (order != memory_order::relaxed)
        {
            VX_DETAIL_CPU_ATOMIC_COMPILER_BARRIER();

            if (order == memory_order::seq_cst)
            {
                hardware_full_fence(order);
            }

            VX_DETAIL_CPU_ATOMIC_COMPILER_BARRIER();
        }
    }
};

using fence_operations = fence_ops_windows;

} // namespace detail
} // namespace atomic
} // namespace cpu
} // namespace vx
