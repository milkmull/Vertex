#pragma once

#include <intrin.h>

#include "vertex/config/attributes.hpp"

namespace vx {
namespace cpu {
namespace detail {

struct pause_ops_msvc_x86
{
    static VX_FORCE_INLINE void pause() noexcept
    {
        _ReadWriteBarrier();
        _mm_pause();
        _ReadWriteBarrier();
    }
};

} // namespace detail
} // namespace cpu
} // namespace vx
