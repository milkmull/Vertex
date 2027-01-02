#pragma once

#include "vertex/config/attributes.hpp"

namespace vx {
namespace cpu {
namespace detail {

struct pause_ops_gcc_riscv
{
    static VX_FORCE_INLINE void pause() noexcept
    {
#if defined(__riscv_zihintpause)
        __asm__ __volatile__("pause" ::: "memory");
#else
        // The encoding of pause. Cores without Zihintpause execute it as a harmless hint.
        __asm__ __volatile__(".4byte 0x100000F" ::: "memory");
#endif
    }
};

} // namespace detail
} // namespace cpu
} // namespace vx
