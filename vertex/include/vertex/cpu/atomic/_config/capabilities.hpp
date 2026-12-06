#pragma once

#include "vertex/cpu/atomic/_config/platform.hpp"

// clang-format off
#include VX_DETAIL_CPU_ATOMIC_SELECTED_BACKEND_HEADER(vertex/cpu/atomic/_caps)
// clang-format on

#if defined(__INTEL_COMPILER)
    #define VX_DETAIL_CPU_ATOMIC_COMPILER_BARRIER() __memory_barrier()
#elif defined(__clang__)
    #define VX_DETAIL_CPU_ATOMIC_COMPILER_BARRIER() __atomic_signal_fence(__ATOMIC_SEQ_CST)
#elif defined(_MSC_VER) && !defined(_WIN32_WCE)
extern "C" void _ReadWriteBarrier(void);
    #pragma intrinsic(_ReadWriteBarrier)
    #define VX_DETAIL_CPU_ATOMIC_COMPILER_BARRIER() _ReadWriteBarrier()
#endif

// 1 if the compiler offers a barrier intrinsic usable inline, 0 if the
// out-of-line fallback (compiler_barrier_impl in the .cpp) is required.
#if defined(VX_DETAIL_CPU_ATOMIC_COMPILER_BARRIER)
    #define VX_DETAIL_CPU_ATOMIC_HAVE_NATIVE_COMPILER_BARRIER 1
#else
    #define VX_DETAIL_CPU_ATOMIC_COMPILER_BARRIER()
    #define VX_DETAIL_CPU_ATOMIC_HAVE_NATIVE_COMPILER_BARRIER 0
#endif

// Fail loudly if a backend forgot a capability.
#if !defined(VX_DETAIL_CPU_ATOMIC_LOCK_FREE_1) || !defined(VX_DETAIL_CPU_ATOMIC_LOCK_FREE_2) || \
    !defined(VX_DETAIL_CPU_ATOMIC_LOCK_FREE_4) || !defined(VX_DETAIL_CPU_ATOMIC_LOCK_FREE_8) || \
    !defined(VX_DETAIL_CPU_ATOMIC_HAVE_NATIVE_THREAD_FENCE)
    #error "vertex atomic: backend caps header is missing a capability macro"
#endif
