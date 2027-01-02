#pragma once

#include "vertex/config/attributes.hpp"

namespace vx {
namespace cpu {
namespace detail {

struct optimizer_ops_gcc
{
    template <typename T>
    static VX_FORCE_INLINE void do_not_optimize(const T& value) noexcept
    {
        __asm__ __volatile__("" : : "r"(&value) : "memory");
    }

    // Passes x through memory, which works for every type and architecture.
    template <typename T>
    static VX_FORCE_INLINE T fp_barrier(T x) noexcept
    {
#if defined(__FP_FAST_FMA)
        __asm__("" : "+m"(x));
#endif
        return x;
    }
};

} // namespace detail
} // namespace cpu
} // namespace vx
