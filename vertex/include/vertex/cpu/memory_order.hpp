#pragma once

#include "vertex/config/intrinsics.hpp"

namespace vx {
namespace cpu {

//=============================================================================
// memory_order
//=============================================================================

enum class memory_order : int
{
#if defined(VX_ATOMIC_BUILTINS_AVAILABLE)

    relaxed = VX_ATOMIC_ORDER_RELAXED,
    acquire = VX_ATOMIC_ORDER_ACQUIRE,
    release = VX_ATOMIC_ORDER_RELEASE,
    acq_rel = VX_ATOMIC_ORDER_ACQ_REL,
    seq_cst = VX_ATOMIC_ORDER_SEQ_CST

#else

    relaxed = 0,
    acquire = 1,
    release = 2,
    acq_rel = 3,
    seq_cst = 4

#endif
};

} // namespace cpu
} // namespace vx
