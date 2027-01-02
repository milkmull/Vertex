/*
 * Distributed under the Boost Software License, Version 1.0.
 * (See accompanying file LICENSE_1_0.txt or copy at
 * http://www.boost.org/LICENSE_1_0.txt)
 *
 * Copyright (c) 2020, 2022 Andrey Semashev
 */

// Based on: https://github.com/boostorg/atomic/blob/develop/include/boost/atomic/detail/caps_arch_gcc_aarch64.hpp

#pragma once

#include "vertex/cpu/atomic/_config/platform.hpp"

#if defined(__AARCH64EL__) || \
    (defined(__BYTE_ORDER__) && defined(__ORDER_LITTLE_ENDIAN__) && __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__) || \
    (defined(__LITTLE_ENDIAN__) && !defined(__BIG_ENDIAN__)) || \
    defined(VX_DETAIL_CPU_ATOMIC_WINDOWS)
    #define VX_DETAIL_CPU_ATOMIC_AARCH64_LITTLE_ENDIAN
#elif defined(__AARCH64EB__) || \
    defined(__ARM_BIG_ENDIAN) || \
    (defined(__BYTE_ORDER__) && defined(__ORDER_BIG_ENDIAN__) && __BYTE_ORDER__ == __ORDER_BIG_ENDIAN__) || \
    (defined(__BIG_ENDIAN__) && !defined(__LITTLE_ENDIAN__))
    #define VX_DETAIL_CPU_ATOMIC_AARCH64_BIG_ENDIAN
#else
    #include "vertex/config/endian.hpp"
    #if VX_ENDIAN_LITTLE
        #define VX_DETAIL_CPU_ATOMIC_AARCH64_LITTLE_ENDIAN
    #elif VX_ENDIAN_BIG
        #define VX_DETAIL_CPU_ATOMIC_AARCH64_BIG_ENDIAN
    #else
        #error "vertex/cpu/atomic/_backends/gcc_aarch64/caps.hpp: failed to determine AArch64 endianness"
    #endif
#endif

#if defined(__ARM_FEATURE_ATOMICS)
    // ARMv8.1 added Large System Extensions, which includes cas, swp, and a number of other read-modify-write instructions
    #define VX_DETAIL_CPU_ATOMIC_AARCH64_HAS_LSE
#endif

#if defined(__ARM_FEATURE_COMPLEX)
    // ARMv8.3 added Release Consistency processor consistent (RCpc) memory model, which includes ldapr and similar instructions.
    // Unfortunately, there seems to be no dedicated __ARM_FEATURE macro for this, so we use __ARM_FEATURE_COMPLEX, which is also defined starting ARMv8.3.
    #define VX_DETAIL_CPU_ATOMIC_AARCH64_HAS_RCPC
#endif

#define VX_DETAIL_CPU_ATOMIC_LOCK_FREE_8       2
#define VX_DETAIL_CPU_ATOMIC_LOCK_FREE_16      2
#define VX_DETAIL_CPU_ATOMIC_LOCK_FREE_32      2
#define VX_DETAIL_CPU_ATOMIC_LOCK_FREE_64      2
#define VX_DETAIL_CPU_ATOMIC_LOCK_FREE_128     2
#define VX_DETAIL_CPU_ATOMIC_LOCK_FREE_POINTER 2

#define VX_DETAIL_CPU_ATOMIC_HAVE_NATIVE_THREAD_FENCE 2
#define VX_DETAIL_CPU_ATOMIC_HAVE_NATIVE_SIGNAL_FENCE 2
