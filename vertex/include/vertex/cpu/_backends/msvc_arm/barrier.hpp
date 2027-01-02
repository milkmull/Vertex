#pragma once

#include <intrin.h>

#include "vertex/config/attributes.hpp"
#include "vertex/cpu/_backends/msvc/barrier.hpp"

namespace vx {
namespace cpu {
namespace detail {

struct barrier_ops_msvc_arm : public barrier_ops_msvc
{
    static VX_FORCE_INLINE void read_barrier() noexcept
    {
        compiler_barrier();
#if defined(_M_ARM)
        __dmb(0xB); // ISH, ARMv7 has no barrier for reads only
#else
        __dmb(0x9); // ISHLD
#endif
        compiler_barrier();
    }

    static VX_FORCE_INLINE void write_barrier() noexcept
    {
        compiler_barrier();
        __dmb(0xA); // ISHST
        compiler_barrier();
    }

    static VX_FORCE_INLINE void full_barrier() noexcept
    {
        compiler_barrier();
        __dmb(0xB); // ISH
        compiler_barrier();
    }
};

} // namespace detail
} // namespace cpu
} // namespace vx
