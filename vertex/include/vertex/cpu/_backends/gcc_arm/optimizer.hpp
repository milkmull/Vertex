#pragma once

#include "vertex/config/attributes.hpp"
#include "vertex/cpu/_backends/gcc/optimizer.hpp"

namespace vx {
namespace cpu {
namespace detail {

#if defined(__aarch64__) || defined(__arm64ec__)

struct optimizer_ops_gcc_arm : public optimizer_ops_gcc
{
    template <typename T>
    static VX_FORCE_INLINE T fp_barrier(T x) noexcept
    {
        __asm__("" : "+w"(x)); // NEON register
        return x;
    }

    // the register constraint above does not take long double
    static VX_FORCE_INLINE long double fp_barrier(long double x) noexcept
    {
        __asm__("" : "+m"(x));
        return x;
    }
};

#else

using optimizer_ops_gcc_arm = optimizer_ops_gcc;

#endif

} // namespace detail
} // namespace cpu
} // namespace vx
