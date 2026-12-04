#pragma once
#include "vertex/config/intrinsics.hpp"
#include "vertex/cpu/atomic/platform.hpp"

// clang format off
#include VX_PRIV_ATOMIC_SELECTED_BACKEND_HEADER(vertex/cpu/atomic/_caps)
// clang format on

// 1 if the compiler offers a barrier intrinsic usable inline, 0 if the
// out-of-line fallback (compiler_barrier_impl in the .cpp) is required.
#if defined(VX_COMPILER_BARRIER)
    #define VX_PRIV_ATOMIC_HAS_NATIVE_COMPILER_BARRIER 1
#else
    #define VX_PRIV_ATOMIC_HAS_NATIVE_COMPILER_BARRIER 0
#endif

// Fail loudly if a backend forgot a capability.
#if !defined(VX_PRIV_ATOMIC_LOCK_FREE_1) || !defined(VX_PRIV_ATOMIC_LOCK_FREE_2) || \
    !defined(VX_PRIV_ATOMIC_LOCK_FREE_4) || !defined(VX_PRIV_ATOMIC_LOCK_FREE_8) || \
    !defined(VX_PRIV_ATOMIC_HAS_NATIVE_THREAD_FENCE)
    #error "vertex atomic: backend caps header is missing a capability macro"
#endif

// The lock pool is needed unless every native size is always lock-free AND
// users are restricted to those sizes.
#if !defined(VX_ATOMIC_LOCK_FREE_ONLY) || \
    VX_PRIV_ATOMIC_LOCK_FREE_1 != 2 || VX_PRIV_ATOMIC_LOCK_FREE_2 != 2 || \
    VX_PRIV_ATOMIC_LOCK_FREE_4 != 2 || VX_PRIV_ATOMIC_LOCK_FREE_8 != 2
    #define VX_PRIV_ATOMIC_NEEDS_LOCK_POOL
#endif
