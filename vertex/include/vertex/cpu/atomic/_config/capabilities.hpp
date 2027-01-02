#pragma once

#include "vertex/cpu/atomic/_config/platform.hpp"
#include VX_DETAIL_CPU_ATOMIC_SELECTED_BACKEND_HEADER(caps)

//=============================================================================
// Final Checks
//=============================================================================

// Fail loudly if a backend forgot a capability.
#if !defined(VX_DETAIL_CPU_ATOMIC_LOCK_FREE_8) || !defined(VX_DETAIL_CPU_ATOMIC_LOCK_FREE_16) || \
    !defined(VX_DETAIL_CPU_ATOMIC_LOCK_FREE_32) || !defined(VX_DETAIL_CPU_ATOMIC_LOCK_FREE_64) || \
    !defined(VX_DETAIL_CPU_ATOMIC_HAVE_NATIVE_THREAD_FENCE)
    #error "vertex/cpu/atomic/_config/capabilities.hpp: backend caps header is missing a capability macro"
#endif
