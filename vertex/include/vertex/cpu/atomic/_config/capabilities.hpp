#pragma once

#include "vertex/cpu/atomic/_config/platform.hpp"

// The compiler backend improves on what the architecture backend defines, so it comes second.
#if defined(VX_DETAIL_CPU_ATOMIC_ARCH_BACKEND_HEADER)
    #include VX_DETAIL_CPU_ATOMIC_ARCH_BACKEND_HEADER(caps)
#endif

#if defined(VX_DETAIL_CPU_ATOMIC_BACKEND_HEADER)
    #include VX_DETAIL_CPU_ATOMIC_BACKEND_HEADER(caps)
#endif

#if defined(VX_DETAIL_CPU_ATOMIC_BACKEND_EMULATED)
    #include "vertex/cpu/atomic/_backends/emulated/caps.hpp"
#endif

// Only some backends have 128 bit operations.
#if !defined(VX_DETAIL_CPU_ATOMIC_LOCK_FREE_128)
    #define VX_DETAIL_CPU_ATOMIC_LOCK_FREE_128 0
#endif

//=============================================================================
// Final Checks
//=============================================================================

// Fail loudly if a backend forgot a capability.
#if !defined(VX_DETAIL_CPU_ATOMIC_LOCK_FREE_8) || !defined(VX_DETAIL_CPU_ATOMIC_LOCK_FREE_16) || \
    !defined(VX_DETAIL_CPU_ATOMIC_LOCK_FREE_32) || !defined(VX_DETAIL_CPU_ATOMIC_LOCK_FREE_64) || \
    !defined(VX_DETAIL_CPU_ATOMIC_HAVE_NATIVE_THREAD_FENCE)
    #error "vertex/cpu/atomic/_config/capabilities.hpp: backend caps header is missing a capability macro"
#endif
