#pragma once

#include "vertex/config/attributes.hpp"

namespace vx {
namespace cpu {
namespace detail {

struct pause_ops_gcc_ppc
{
    // "or 27,27,27" is the yield pseudo-instruction
    static VX_FORCE_INLINE void pause() noexcept
    {
#if defined(__APPLE__)
        __asm__ __volatile__("or r27,r27,r27" ::: "memory");
#else
        __asm__ __volatile__("or 27,27,27" ::: "memory");
#endif
    }
};

} // namespace detail
} // namespace cpu
} // namespace vx
