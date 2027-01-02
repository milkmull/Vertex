#pragma once

#include "vertex/config/attributes.hpp"
#include "vertex/cpu/_backends/gcc/optimizer.hpp"

namespace vx {
namespace cpu {
namespace detail {

struct optimizer_ops_gcc_x86 : public optimizer_ops_gcc
{
    template <typename T>
    static VX_FORCE_INLINE T fp_barrier(T x) noexcept
    {
#if defined(__FMA__) || defined(__FP_FAST_FMA)
        __asm__("" : "+x"(x)); // SSE register
#endif
        return x;
    }

    // uses the x87 registers, which never fuse, but must still be rounded
    static VX_FORCE_INLINE long double fp_barrier(long double x) noexcept
    {
#if defined(__FMA__) || defined(__FP_FAST_FMA)
        __asm__("" : "+m"(x));
#endif
        return x;
    }
};

} // namespace detail
} // namespace cpu
} // namespace vx
