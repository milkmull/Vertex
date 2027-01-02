#pragma once

#include "vertex/config/attributes.hpp"
#include "vertex/cpu/_common/barrier_ops.hpp"

namespace vx {
namespace cpu {
namespace detail {

struct optimizer_ops_generic
{
    template <typename T>
    static VX_FORCE_INLINE void do_not_optimize(const T& value) noexcept
    {
        VX_MAYBE_UNUSED static const volatile void* volatile sink;
        sink = &value;
        barrier_ops::compiler_barrier();
    }

    template <typename T>
    static VX_FORCE_INLINE T fp_barrier(T x) noexcept
    {
        return x;
    }
};

} // namespace detail
} // namespace cpu
} // namespace vx
