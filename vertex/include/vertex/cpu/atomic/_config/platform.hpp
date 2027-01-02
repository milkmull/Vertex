#pragma once

#include "vertex/config/macro.hpp"

// Based on: https://github.com/boostorg/atomic/blob/develop/include/boost/atomic/detail/platform.hpp

#if defined(_WIN32) || defined(_WIN64)
    #define VX_DETAIL_CPU_ATOMIC_WINDOWS
#endif

//=============================================================================
// ARM version detection
//=============================================================================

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

#if !defined(VX_CPU_ATOMIC_FORCE_EMULATED)

//=============================================================================
// architecture-specific backends
//=============================================================================

    #if defined(__GNUC__) && (defined(__i386__) || defined(__x86_64__))

    //#define VX_DETAIL_CPU_ATOMIC_ARCH_BACKEND gcc_x86

    #elif defined(__GNUC__) && defined(__aarch64__)

        #define VX_DETAIL_CPU_ATOMIC_ARCH_BACKEND gcc_aarch64

    #elif defined(__GNUC__) && defined(__arm__) && (VX_DETAIL_CPU_ATOMIC_ARM_ARCH >= 6)

        #if (VX_DETAIL_CPU_ATOMIC_ARM_ARCH >= 8)
        //#define VX_DETAIL_CPU_ATOMIC_ARCH_BACKEND gcc_aarch32
        #else
        //#define VX_DETAIL_CPU_ATOMIC_ARCH_BACKEND gcc_arm
        #endif

    #elif defined(__GNUC__) && (defined(__POWERPC__) || defined(__PPC__))

    //#define VX_DETAIL_CPU_ATOMIC_ARCH_BACKEND gcc_ppc

    #elif (defined(__GNUC__) || defined(__SUNPRO_CC)) && (defined(__sparcv8plus) || defined(__sparc_v9__))

    //#define VX_DETAIL_CPU_ATOMIC_ARCH_BACKEND gcc_sparc

    #elif defined(__GNUC__) && defined(__alpha__)

    //#define VX_DETAIL_CPU_ATOMIC_ARCH_BACKEND gcc_alpha

    #elif defined(_MSC_VER) && _MSC_VER >= 1700 && (defined(_M_ARM) || defined(_M_ARM64) || defined(_M_ARM64EC))

        #define VX_DETAIL_CPU_ATOMIC_ARCH_BACKEND msvc_arm

    #elif defined(_MSC_VER) && (defined(_M_IX86) || defined(_M_AMD64))

        #define VX_DETAIL_CPU_ATOMIC_ARCH_BACKEND msvc_x86

    #endif

    //=========================================================================
    // compiler-based backends
    //=========================================================================

    // The compiler's builtins are preferred over the architecture-specific backend. Define VX_CPU_ATOMIC_FORCE_ARCH to
    // use the latter where there is one, for example to test it.
    #if defined(VX_CPU_ATOMIC_FORCE_ARCH) && defined(VX_DETAIL_CPU_ATOMIC_ARCH_BACKEND)

    // IBM XL C++ has to be checked before GCC/Clang: it pretends to be one but does not support __atomic* intrinsics.
    #elif !(defined(__ibmxl__) || defined(__IBMCPP__)) && \
        ((defined(__GNUC__) && ((__GNUC__ * 100 + __GNUC_MINOR__) >= 407)) || \
            (defined(__clang__) && ((__clang_major__ * 100 + __clang_minor__) >= 302))) && \
        ((__GCC_ATOMIC_BOOL_LOCK_FREE == 2) || \
            (__GCC_ATOMIC_CHAR_LOCK_FREE == 2) || \
            (__GCC_ATOMIC_SHORT_LOCK_FREE == 2) || \
            (__GCC_ATOMIC_INT_LOCK_FREE == 2) || \
            (__GCC_ATOMIC_LONG_LOCK_FREE == 2) || \
            (__GCC_ATOMIC_LLONG_LOCK_FREE == 2))

        #define VX_DETAIL_CPU_ATOMIC_BACKEND                  gcc_atomic
        #define VX_DETAIL_CPU_ATOMIC_HAVE_GCC_ATOMIC_BUILTINS 1

    // __sync* intrinsics are less efficient than asm-based backends, so use them only when nothing better is available.
    #elif !defined(VX_DETAIL_CPU_ATOMIC_ARCH_BACKEND) && \
        defined(__GNUC__) && ((__GNUC__ * 100 + __GNUC_MINOR__) >= 401) && \
        (defined(__GCC_HAVE_SYNC_COMPARE_AND_SWAP_1) || \
            defined(__GCC_HAVE_SYNC_COMPARE_AND_SWAP_2) || \
            defined(__GCC_HAVE_SYNC_COMPARE_AND_SWAP_4) || \
            defined(__GCC_HAVE_SYNC_COMPARE_AND_SWAP_8) || \
            defined(__GCC_HAVE_SYNC_COMPARE_AND_SWAP_16))

    //#define VX_DETAIL_CPU_ATOMIC_BACKEND gcc_sync

    #endif

//=========================================================================
// OS-based backends
//=========================================================================

    #if !defined(VX_DETAIL_CPU_ATOMIC_BACKEND) && !defined(VX_DETAIL_CPU_ATOMIC_ARCH_BACKEND)

        #if defined(__linux__) && defined(__arm__)

        //#define VX_DETAIL_CPU_ATOMIC_BACKEND linux_arm

        #elif defined(VX_DETAIL_CPU_ATOMIC_WINDOWS) || defined(_WIN32_WCE)

            #define VX_DETAIL_CPU_ATOMIC_BACKEND windows

        #endif

    #endif // !defined(VX_DETAIL_CPU_ATOMIC_BACKEND) && !defined(VX_DETAIL_CPU_ATOMIC_ARCH_BACKEND)

#endif // !defined(VX_CPU_ATOMIC_FORCE_EMULATED)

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

// Root of the backend directories, relative to the include path.
// clang-format off
#define VX_DETAIL_CPU_ATOMIC_BACKENDS_DIR vertex/cpu/atomic/_backends
// clang-format on

// Expands to e.g. "vertex/cpu/atomic/_backends/gcc_atomic/core_ops.hpp"
#define VX_DETAIL_CPU_ATOMIC_BACKEND_PATH(backend, file) <vertex/cpu/atomic/_backends/backend/file.hpp>

// Pick the backend name once, so consumers don't need to care which kind was chosen.
#if defined(VX_DETAIL_CPU_ATOMIC_BACKEND)
    #define VX_DETAIL_CPU_ATOMIC_SELECTED_BACKEND VX_DETAIL_CPU_ATOMIC_BACKEND
#elif defined(VX_DETAIL_CPU_ATOMIC_ARCH_BACKEND)
    #define VX_DETAIL_CPU_ATOMIC_SELECTED_BACKEND VX_DETAIL_CPU_ATOMIC_ARCH_BACKEND
#else
    #define VX_DETAIL_CPU_ATOMIC_SELECTED_BACKEND emulated
#endif

// Header for the selected backend: caps, fence, core_ops, lock_pool, ...
#define VX_DETAIL_CPU_ATOMIC_SELECTED_BACKEND_HEADER(file) VX_DETAIL_CPU_ATOMIC_BACKEND_PATH(VX_DETAIL_CPU_ATOMIC_SELECTED_BACKEND, file)

// Header for the compiler-based backend specifically (if you still need to distinguish).
#if defined(VX_DETAIL_CPU_ATOMIC_BACKEND)
    #define VX_DETAIL_CPU_ATOMIC_BACKEND_HEADER(file) VX_DETAIL_CPU_ATOMIC_BACKEND_PATH(VX_DETAIL_CPU_ATOMIC_BACKEND, file)
#endif

// Header for the arch-specific backend specifically.
#if defined(VX_DETAIL_CPU_ATOMIC_ARCH_BACKEND)
    #define VX_DETAIL_CPU_ATOMIC_ARCH_BACKEND_HEADER(file) VX_DETAIL_CPU_ATOMIC_BACKEND_PATH(VX_DETAIL_CPU_ATOMIC_ARCH_BACKEND, file)
#endif

//=============================================================================
// Memory Order
//=============================================================================

// Use the compiler's values when available so the enum can be passed straight to __atomic_* builtins.
#if defined(__ATOMIC_RELAXED) && defined(__ATOMIC_CONSUME) && defined(__ATOMIC_ACQUIRE) && \
    defined(__ATOMIC_RELEASE) && defined(__ATOMIC_ACQ_REL) && defined(__ATOMIC_SEQ_CST)

    #define VX_DETAIL_CPU_ATOMIC_MEMORY_ORDER_RELAXED __ATOMIC_RELAXED
    #define VX_DETAIL_CPU_ATOMIC_MEMORY_ORDER_CONSUME __ATOMIC_CONSUME
    #define VX_DETAIL_CPU_ATOMIC_MEMORY_ORDER_ACQUIRE __ATOMIC_ACQUIRE
    #define VX_DETAIL_CPU_ATOMIC_MEMORY_ORDER_RELEASE __ATOMIC_RELEASE
    #define VX_DETAIL_CPU_ATOMIC_MEMORY_ORDER_ACQ_REL __ATOMIC_ACQ_REL
    #define VX_DETAIL_CPU_ATOMIC_MEMORY_ORDER_SEQ_CST __ATOMIC_SEQ_CST

#else

    #define VX_DETAIL_CPU_ATOMIC_MEMORY_ORDER_RELAXED 0
    #define VX_DETAIL_CPU_ATOMIC_MEMORY_ORDER_CONSUME 1
    #define VX_DETAIL_CPU_ATOMIC_MEMORY_ORDER_ACQUIRE 2
    #define VX_DETAIL_CPU_ATOMIC_MEMORY_ORDER_RELEASE 3
    #define VX_DETAIL_CPU_ATOMIC_MEMORY_ORDER_ACQ_REL 4
    #define VX_DETAIL_CPU_ATOMIC_MEMORY_ORDER_SEQ_CST 5

#endif

// Converts a vx::cpu::atomic::memory_order to the int the __atomic_* builtins expect.
#define VX_DETAIL_CPU_ATOMIC_GCC_ATOMIC_ORDER(order) (static_cast<int>(order))
