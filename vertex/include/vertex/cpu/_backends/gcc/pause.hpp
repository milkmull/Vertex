#pragma once

#include "vertex/config/attributes.hpp"

namespace vx {
namespace cpu {
namespace detail {

struct pause_ops_gcc
{
    // no instruction that works on every architecture
    static VX_FORCE_INLINE void pause() noexcept
    {
        __asm__ __volatile__("" ::: "memory");
    }
};

} // namespace detail
} // namespace cpu
} // namespace vx
