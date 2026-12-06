#pragma once

#if defined(_M_IX86) && _M_IX86 >= 500
    #define VX_DETAIL_CPU_ATOMIC_X86_HAVE_CMPXCHG8B 1
#endif

#if defined(_MSC_VER) && (defined(_M_AMD64) || (defined(_M_IX86) && defined(_M_IX86_FP) && _M_IX86_FP >= 2))
    // Use mfence only if SSE2 is available
    #define VX_DETAIL_CPU_ATOMIC_X86_HAVE_MFENCE 1
#endif

#define VX_DETAIL_CPU_ATOMIC_LOCK_FREE_1 2
#define VX_DETAIL_CPU_ATOMIC_LOCK_FREE_2 2
#define VX_DETAIL_CPU_ATOMIC_LOCK_FREE_4 2

#if defined(_M_AMD64) || defined(VX_DETAIL_CPU_ATOMIC_X86_HAVE_CMPXCHG8B)
    #define VX_DETAIL_CPU_ATOMIC_LOCK_FREE_8 2
#endif

#define VX_DETAIL_CPU_ATOMIC_LOCK_FREE_POINTER 2

#define VX_DETAIL_CPU_ATOMIC_HAVE_NATIVE_THREAD_FENCE 2
#define VX_DETAIL_CPU_ATOMIC_HAVE_NATIVE_SIGNAL_FENCE 2
