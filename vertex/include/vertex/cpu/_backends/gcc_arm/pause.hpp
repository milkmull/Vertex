#pragma once

#include "vertex/config/attributes.hpp"

namespace vx {
namespace cpu {
namespace detail {

struct pause_ops_gcc_arm
{
    static VX_FORCE_INLINE void pause() noexcept
    {
#if defined(__aarch64__) || defined(__arm64ec__)
        // waits longer than yield, which does nothing on most cores
        __asm__ __volatile__("isb" ::: "memory");
#elif (defined(__ARM_ARCH) && __ARM_ARCH >= 8) || defined(__ARM_ARCH_8A__)
        // yield assembles from ARMv6K on, but only ARMv8 is enabled here (conservative)
        __asm__ __volatile__("yield" ::: "memory");
#else
        __asm__ __volatile__("" ::: "memory");
#endif
    }
};

} // namespace detail
} // namespace cpu
} // namespace vx
