#pragma once

/*
 * Derived from Boost.Atomic, boost/atomic/detail/platform.hpp:
 *   https://github.com/boostorg/atomic/blob/8903e3ab03ab2f08c287608f204770f70cd1d6e9/include/boost/atomic/detail/platform.hpp
 *
 * Copyright (c) 2009 Helge Bahmann
 * Copyright (c) 2014-2018, 2020 Andrey Semashev
 *
 * Distributed under the Boost Software License, Version 1.0.
 * (See accompanying file LICENSE_1_0.txt or copy at
 * http://www.boost.org/LICENSE_1_0.txt)
 */

#include "vertex/config/macro.hpp"

#if defined(_WIN32) || defined(_WIN64)
    #define VX_DETAIL_CPU_ATOMIC_WINDOWS
#endif

//=============================================================================
// ARM version detection
//=============================================================================

#if 0

    #if defined(__GNUC__) && defined(__arm__)

    // Newer gcc versions define __ARM_ARCH. Older ones don't, so deduce the ARM arch version from version-specific macros.
        #if defined(__ARM_ARCH)
            #define VX_DETAIL_CPU_ATOMIC_ARM_ARCH __ARM_ARCH
        #elif defined(__ARM_ARCH_8A__)
            #define VX_DETAIL_CPU_ATOMIC_ARM_ARCH 8
        #elif defined(__ARM_ARCH_7__) || defined(__ARM_ARCH_7A__) || \
            defined(__ARM_ARCH_7R__) || defined(__ARM_ARCH_7M__) || \
            defined(__ARM_ARCH_7EM__) || defined(__ARM_ARCH_7S__)
            #define VX_DETAIL_CPU_ATOMIC_ARM_ARCH 7
        #elif defined(__ARM_ARCH_6__) || defined(__ARM_ARCH_6J__) || \
            defined(__ARM_ARCH_6K__) || defined(__ARM_ARCH_6Z__) || \
            defined(__ARM_ARCH_6ZK__)
            #define VX_DETAIL_CPU_ATOMIC_ARM_ARCH 6
        #else
        // Older versions don't support atomic ops
            #define VX_DETAIL_CPU_ATOMIC_ARM_ARCH 0
        #endif

    #endif // defined(__GNUC__) && defined(__arm__)

#endif // 0

#if !defined(VX_CPU_ATOMIC_FORCE_FALLBACK)

//=============================================================================
// architecture-specific backends
//=============================================================================

    #if 0

        #if defined(__GNUC__) && (defined(__i386__) || defined(__x86_64__))

            #define VX_DETAIL_CPU_ATOMIC_ARCH_BACKEND gcc_x86

        #elif defined(__GNUC__) && defined(__aarch64__)

            #define VX_DETAIL_CPU_ATOMIC_ARCH_BACKEND gcc_aarch64

        #elif defined(__GNUC__) && defined(__arm__) && (VX_DETAIL_CPU_ATOMIC_ARM_ARCH >= 6)

            #if (VX_DETAIL_CPU_ATOMIC_ARM_ARCH >= 8)
                #define VX_DETAIL_CPU_ATOMIC_ARCH_BACKEND gcc_aarch32
            #else
                #define VX_DETAIL_CPU_ATOMIC_ARCH_BACKEND gcc_arm
            #endif

        #elif defined(__GNUC__) && (defined(__POWERPC__) || defined(__PPC__))

            #define VX_DETAIL_CPU_ATOMIC_ARCH_BACKEND gcc_ppc

        #elif (defined(__GNUC__) || defined(__SUNPRO_CC)) && (defined(__sparcv8plus) || defined(__sparc_v9__))

            #define VX_DETAIL_CPU_ATOMIC_ARCH_BACKEND gcc_sparc

        #elif defined(__GNUC__) && defined(__alpha__)

            #define VX_DETAIL_CPU_ATOMIC_ARCH_BACKEND gcc_alpha

        #elif defined(_MSC_VER) && _MSC_VER >= 1700 && (defined(_M_ARM) || defined(_M_ARM64) || defined(_M_ARM64EC))

            #define VX_DETAIL_CPU_ATOMIC_ARCH_BACKEND msvc_arm

        #elif defined(_MSC_VER) && (defined(_M_IX86) || defined(_M_AMD64))

            #define VX_DETAIL_CPU_ATOMIC_ARCH_BACKEND msvc_x86

        #endif

    #endif // 0

    //=========================================================================
    // compiler-based backends
    //=========================================================================

    // IBM XL C++ has to be checked before GCC/Clang: it pretends to be one but does not support __atomic* intrinsics.
    #if !(defined(__ibmxl__) || defined(__IBMCPP__)) && \
        ((defined(__GNUC__) && ((__GNUC__ * 100 + __GNUC_MINOR__) >= 407)) || \
            (defined(__clang__) && ((__clang_major__ * 100 + __clang_minor__) >= 302))) && \
        ((__GCC_ATOMIC_BOOL_LOCK_FREE == 2) || \
            (__GCC_ATOMIC_CHAR_LOCK_FREE == 2) || \
            (__GCC_ATOMIC_SHORT_LOCK_FREE == 2) || \
            (__GCC_ATOMIC_INT_LOCK_FREE == 2) || \
            (__GCC_ATOMIC_LONG_LOCK_FREE == 2) || \
            (__GCC_ATOMIC_LLONG_LOCK_FREE == 2))

        #define VX_DETAIL_CPU_ATOMIC_BACKEND gcc_atomic

    // __sync* intrinsics are less efficient than asm-based backends, so use them only when nothing better is available.
    #elif !defined(VX_DETAIL_CPU_ATOMIC_ARCH_BACKEND) && \
        defined(__GNUC__) && ((__GNUC__ * 100 + __GNUC_MINOR__) >= 401) && \
        (defined(__GCC_HAVE_SYNC_COMPARE_AND_SWAP_1) || \
            defined(__GCC_HAVE_SYNC_COMPARE_AND_SWAP_2) || \
            defined(__GCC_HAVE_SYNC_COMPARE_AND_SWAP_4) || \
            defined(__GCC_HAVE_SYNC_COMPARE_AND_SWAP_8) || \
            defined(__GCC_HAVE_SYNC_COMPARE_AND_SWAP_16))

        #define VX_DETAIL_CPU_ATOMIC_BACKEND gcc_sync

    #endif

//=========================================================================
// OS-based backends
//=========================================================================

    #if !defined(VX_DETAIL_CPU_ATOMIC_BACKEND) && !defined(VX_DETAIL_CPU_ATOMIC_ARCH_BACKEND)

        #if defined(__linux__) && defined(__arm__)

        //#define VX_DETAIL_CPU_ATOMIC_BACKEND linux_arm

        #elif defined(VX_DETAIL_CPU_ATOMIC_WINDOWS) || defined(_WIN32_WCE)

        //#define VX_DETAIL_CPU_ATOMIC_BACKEND windows

        #endif

    #endif // !defined(VX_DETAIL_CPU_ATOMIC_BACKEND) && !defined(VX_DETAIL_CPU_ATOMIC_ARCH_BACKEND)

#endif // !defined(VX_CPU_ATOMIC_FORCE_FALLBACK)

//=============================================================================
// Fallbacks
//=============================================================================

// lock-based implementation, used when no backend above matched
#if !defined(VX_DETAIL_CPU_ATOMIC_BACKEND) && !defined(VX_DETAIL_CPU_ATOMIC_ARCH_BACKEND)
    #define VX_DETAIL_CPU_ATOMIC_BACKEND_EMULATED
#endif

//=============================================================================
// Backend header selection
//=============================================================================

#if defined(VX_DETAIL_CPU_ATOMIC_ARCH_BACKEND)
    #define VX_DETAIL_CPU_ATOMIC_ARCH_BACKEND_HEADER(prefix) <VX_CONCAT(prefix/arch/, VX_DETAIL_CPU_ATOMIC_ARCH_BACKEND).hpp>
#endif

#if defined(VX_DETAIL_CPU_ATOMIC_BACKEND)
    #define VX_DETAIL_CPU_ATOMIC_BACKEND_HEADER(prefix) <VX_CONCAT(prefix/platform/, VX_DETAIL_CPU_ATOMIC_BACKEND).hpp>
#endif

#if defined(VX_DETAIL_CPU_ATOMIC_BACKEND)
    #define VX_DETAIL_CPU_ATOMIC_SELECTED_BACKEND_HEADER(prefix) VX_DETAIL_CPU_ATOMIC_BACKEND_HEADER(prefix)
#elif defined(VX_DETAIL_CPU_ATOMIC_ARCH_BACKEND)
    #define VX_DETAIL_CPU_ATOMIC_SELECTED_BACKEND_HEADER(prefix) VX_DETAIL_CPU_ATOMIC_ARCH_BACKEND_HEADER(prefix)
#else
    #define VX_DETAIL_CPU_ATOMIC_SELECTED_BACKEND_HEADER(prefix) <prefix/emulated.hpp>
#endif
