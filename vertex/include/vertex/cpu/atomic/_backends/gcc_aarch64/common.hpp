/*
 * Distributed under the Boost Software License, Version 1.0.
 * (See accompanying file LICENSE_1_0.txt or copy at
 * http://www.boost.org/LICENSE_1_0.txt)
 *
 * Copyright (c) 2020 Andrey Semashev
 */

// Based on: https://github.com/boostorg/atomic/blob/develop/include/boost/atomic/detail/ops_gcc_aarch64_common.hpp

#pragma once

#include "vertex/cpu/atomic/_config/capabilities.hpp"
#include "vertex/cpu/atomic/memory_order.hpp"

#define VX_DETAIL_CPU_ATOMIC_AARCH64_MO_SWITCH(mo) \
    switch (mo) \
    { \
        case memory_order::relaxed: \
            VX_DETAIL_CPU_ATOMIC_AARCH64_MO_INSN("", "") \
            break; \
\
        case memory_order::consume: \
        case memory_order::acquire: \
            VX_DETAIL_CPU_ATOMIC_AARCH64_MO_INSN("a", "") \
            break; \
\
        case memory_order::release: \
            VX_DETAIL_CPU_ATOMIC_AARCH64_MO_INSN("", "l") \
            break; \
\
        default: \
            VX_DETAIL_CPU_ATOMIC_AARCH64_MO_INSN("a", "l") \
            break; \
    }

#if defined(VX_DETAIL_CPU_ATOMIC_AARCH64_LITTLE_ENDIAN)
    #define VX_DETAIL_CPU_ATOMIC_AARCH64_ASM_ARG_LO "0"
    #define VX_DETAIL_CPU_ATOMIC_AARCH64_ASM_ARG_HI "1"
#else
    #define VX_DETAIL_CPU_ATOMIC_AARCH64_ASM_ARG_LO "1"
    #define VX_DETAIL_CPU_ATOMIC_AARCH64_ASM_ARG_HI "0"
#endif
