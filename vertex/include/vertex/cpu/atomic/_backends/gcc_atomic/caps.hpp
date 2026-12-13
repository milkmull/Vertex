#pragma once

#include "vertex/config/intrinsics.hpp"
#include "vertex/config/type_sizes.hpp"
#include "vertex/cpu/atomic/_config/platform.hpp"

// Based on: https://github.com/boostorg/atomic/blob/develop/include/boost/atomic/detail/caps_gcc_atomic.hpp

// char is always 1 byte (CHAR_BIT == 8 is enforced by type_size.hpp)
#define VX_DETAIL_CPU_ATOMIC_GCC_ATOMIC_LOCK_FREE_1 __GCC_ATOMIC_CHAR_LOCK_FREE

#if VX_SIZEOF_SHORT == 2
    #define VX_DETAIL_CPU_ATOMIC_GCC_ATOMIC_LOCK_FREE_2 __GCC_ATOMIC_SHORT_LOCK_FREE
#elif VX_SIZEOF_INT == 2
    #define VX_DETAIL_CPU_ATOMIC_GCC_ATOMIC_LOCK_FREE_2 __GCC_ATOMIC_INT_LOCK_FREE
#elif VX_SIZEOF_LONG == 2
    #define VX_DETAIL_CPU_ATOMIC_GCC_ATOMIC_LOCK_FREE_2 __GCC_ATOMIC_LONG_LOCK_FREE
#elif VX_SIZEOF_LONG_LONG == 2
    #define VX_DETAIL_CPU_ATOMIC_GCC_ATOMIC_LOCK_FREE_2 __GCC_ATOMIC_LLONG_LOCK_FREE
#else
    #define VX_DETAIL_CPU_ATOMIC_GCC_ATOMIC_LOCK_FREE_2 0
#endif

#if VX_SIZEOF_SHORT == 4
    #define VX_DETAIL_CPU_ATOMIC_GCC_ATOMIC_LOCK_FREE_4 __GCC_ATOMIC_SHORT_LOCK_FREE
#elif VX_SIZEOF_INT == 4
    #define VX_DETAIL_CPU_ATOMIC_GCC_ATOMIC_LOCK_FREE_4 __GCC_ATOMIC_INT_LOCK_FREE
#elif VX_SIZEOF_LONG == 4
    #define VX_DETAIL_CPU_ATOMIC_GCC_ATOMIC_LOCK_FREE_4 __GCC_ATOMIC_LONG_LOCK_FREE
#elif VX_SIZEOF_LONG_LONG == 4
    #define VX_DETAIL_CPU_ATOMIC_GCC_ATOMIC_LOCK_FREE_4 __GCC_ATOMIC_LLONG_LOCK_FREE
#else
    #define VX_DETAIL_CPU_ATOMIC_GCC_ATOMIC_LOCK_FREE_4 0
#endif

#if VX_SIZEOF_SHORT == 8
    #define VX_DETAIL_CPU_ATOMIC_GCC_ATOMIC_LOCK_FREE_8 __GCC_ATOMIC_SHORT_LOCK_FREE
#elif VX_SIZEOF_INT == 8
    #define VX_DETAIL_CPU_ATOMIC_GCC_ATOMIC_LOCK_FREE_8 __GCC_ATOMIC_INT_LOCK_FREE
#elif VX_SIZEOF_LONG == 8
    #define VX_DETAIL_CPU_ATOMIC_GCC_ATOMIC_LOCK_FREE_8 __GCC_ATOMIC_LONG_LOCK_FREE
#elif VX_SIZEOF_LONG_LONG == 8
    #define VX_DETAIL_CPU_ATOMIC_GCC_ATOMIC_LOCK_FREE_8 __GCC_ATOMIC_LLONG_LOCK_FREE
#else
    #define VX_DETAIL_CPU_ATOMIC_GCC_ATOMIC_LOCK_FREE_8 0
#endif

//=============================================================================
// Compiler workarounds
//=============================================================================

// On 32-bit x86, there is a clang bug for 64-bit atomics: https://bugs.llvm.org/show_bug.cgi?id=19355. The compiler defines
// __GCC_ATOMIC_LLONG_LOCK_FREE to 1 when the target architecture supports 64-bit atomic instructions (i.e. the value should be 2).
// Additionally, any clang version requires to link with libatomic for 64-bit __atomic* intrinsics on x86. It does generate
// cmpxchg8b for __sync_val_compare_and_swap though.
// NOTE: replace the macro below with whatever your x86 arch caps header defines.
#if defined(VX_DETAIL_CPU_ATOMIC_X86_HAS_CMPXCHG8B) && defined(__clang__)
    #undef VX_DETAIL_CPU_ATOMIC_GCC_ATOMIC_LOCK_FREE_8
    #define VX_DETAIL_CPU_ATOMIC_GCC_ATOMIC_LOCK_FREE_8 0
#endif

//=============================================================================
// Merge with arch-specific values.
// Use the intrinsics' value if it is better than the arch backend's, and
// enforce monotonicity: if a larger size is lock-free, so is every smaller one.
//=============================================================================

#if !defined(VX_DETAIL_CPU_ATOMIC_LOCK_FREE_64) || (VX_DETAIL_CPU_ATOMIC_LOCK_FREE_64 < VX_DETAIL_CPU_ATOMIC_GCC_ATOMIC_LOCK_FREE_8)
    #undef VX_DETAIL_CPU_ATOMIC_LOCK_FREE_64
    #define VX_DETAIL_CPU_ATOMIC_LOCK_FREE_64 VX_DETAIL_CPU_ATOMIC_GCC_ATOMIC_LOCK_FREE_8
#endif

#if !defined(VX_DETAIL_CPU_ATOMIC_LOCK_FREE_32) || (VX_DETAIL_CPU_ATOMIC_LOCK_FREE_32 < VX_DETAIL_CPU_ATOMIC_GCC_ATOMIC_LOCK_FREE_4) || \
    (VX_DETAIL_CPU_ATOMIC_LOCK_FREE_32 < VX_DETAIL_CPU_ATOMIC_LOCK_FREE_64)
    #undef VX_DETAIL_CPU_ATOMIC_LOCK_FREE_32
    #if VX_DETAIL_CPU_ATOMIC_GCC_ATOMIC_LOCK_FREE_4 >= VX_DETAIL_CPU_ATOMIC_LOCK_FREE_64
        #define VX_DETAIL_CPU_ATOMIC_LOCK_FREE_32 VX_DETAIL_CPU_ATOMIC_GCC_ATOMIC_LOCK_FREE_4
    #else
        #define VX_DETAIL_CPU_ATOMIC_LOCK_FREE_32 VX_DETAIL_CPU_ATOMIC_LOCK_FREE_64
    #endif
#endif

#if !defined(VX_DETAIL_CPU_ATOMIC_LOCK_FREE_16) || (VX_DETAIL_CPU_ATOMIC_LOCK_FREE_16 < VX_DETAIL_CPU_ATOMIC_GCC_ATOMIC_LOCK_FREE_2) || \
    (VX_DETAIL_CPU_ATOMIC_LOCK_FREE_16 < VX_DETAIL_CPU_ATOMIC_LOCK_FREE_32)
    #undef VX_DETAIL_CPU_ATOMIC_LOCK_FREE_16
    #if VX_DETAIL_CPU_ATOMIC_GCC_ATOMIC_LOCK_FREE_2 >= VX_DETAIL_CPU_ATOMIC_LOCK_FREE_32
        #define VX_DETAIL_CPU_ATOMIC_LOCK_FREE_16 VX_DETAIL_CPU_ATOMIC_GCC_ATOMIC_LOCK_FREE_2
    #else
        #define VX_DETAIL_CPU_ATOMIC_LOCK_FREE_16 VX_DETAIL_CPU_ATOMIC_LOCK_FREE_32
    #endif
#endif

#if !defined(VX_DETAIL_CPU_ATOMIC_LOCK_FREE_8) || (VX_DETAIL_CPU_ATOMIC_LOCK_FREE_8 < VX_DETAIL_CPU_ATOMIC_GCC_ATOMIC_LOCK_FREE_1) || \
    (VX_DETAIL_CPU_ATOMIC_LOCK_FREE_8 < VX_DETAIL_CPU_ATOMIC_LOCK_FREE_16)
    #undef VX_DETAIL_CPU_ATOMIC_LOCK_FREE_8
    #if VX_DETAIL_CPU_ATOMIC_GCC_ATOMIC_LOCK_FREE_1 >= VX_DETAIL_CPU_ATOMIC_LOCK_FREE_16
        #define VX_DETAIL_CPU_ATOMIC_LOCK_FREE_8 VX_DETAIL_CPU_ATOMIC_GCC_ATOMIC_LOCK_FREE_1
    #else
        #define VX_DETAIL_CPU_ATOMIC_LOCK_FREE_8 VX_DETAIL_CPU_ATOMIC_LOCK_FREE_16
    #endif
#endif

// Pointer
#if !defined(VX_DETAIL_CPU_ATOMIC_LOCK_FREE_POINTER) || (VX_DETAIL_CPU_ATOMIC_LOCK_FREE_POINTER < __GCC_ATOMIC_POINTER_LOCK_FREE)
    #undef VX_DETAIL_CPU_ATOMIC_LOCK_FREE_POINTER
    #define VX_DETAIL_CPU_ATOMIC_LOCK_FREE_POINTER __GCC_ATOMIC_POINTER_LOCK_FREE
#endif

//=============================================================================
// Fences: __atomic_thread_fence / __atomic_signal_fence are always available
//=============================================================================

#if !defined(VX_DETAIL_CPU_ATOMIC_HAVE_NATIVE_SIGNAL_FENCE) || (VX_DETAIL_CPU_ATOMIC_HAVE_NATIVE_SIGNAL_FENCE < 2)
    #undef VX_DETAIL_CPU_ATOMIC_HAVE_NATIVE_SIGNAL_FENCE
    #define VX_DETAIL_CPU_ATOMIC_HAVE_NATIVE_SIGNAL_FENCE 2
#endif

#if !defined(VX_DETAIL_CPU_ATOMIC_HAVE_NATIVE_THREAD_FENCE) || (VX_DETAIL_CPU_ATOMIC_HAVE_NATIVE_THREAD_FENCE < 2)
    #undef VX_DETAIL_CPU_ATOMIC_HAVE_NATIVE_THREAD_FENCE
    #define VX_DETAIL_CPU_ATOMIC_HAVE_NATIVE_THREAD_FENCE 2
#endif
