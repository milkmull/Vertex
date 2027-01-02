#pragma once

#include <intrin.h>

#include "vertex/config/attributes.hpp"

namespace vx {
namespace cpu {
namespace detail {

struct pause_ops_msvc_arm
{
    static VX_FORCE_INLINE void pause() noexcept
    {
        _ReadWriteBarrier();
#if defined(_M_ARM)
        __yield();
#else
        __isb(0xF); // ISB SY, waits longer than yield
#endif
        _ReadWriteBarrier();
    }
};

} // namespace detail
} // namespace cpu
} // namespace vx
