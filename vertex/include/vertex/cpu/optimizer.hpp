#pragma once

#include "vertex/config/attributes.hpp"
#include "vertex/cpu/_common/optimizer_ops.hpp"

// Ways to hold back the optimizer for a single value.

namespace vx {
namespace cpu {

// Makes the compiler treat value as used, and as if any memory it points to could have
// changed. Use it in benchmarks so that the work being measured isn't removed.
template <typename T>
VX_FORCE_INLINE void do_not_optimize(const T& value) noexcept
{
    detail::optimizer_ops::do_not_optimize(value);
}

// Returns x unchanged, but rounded to T before it is used again. This stops the compiler
// from fusing a multiply and an add into one instruction, which rounds differently:
//
//     fp_barrier(a * b) + c // same result with and without fused multiply-add
//
// It emits no instructions, and does nothing on targets that do not fuse.
template <typename T>
VX_FORCE_INLINE T fp_barrier(T x) noexcept
{
    return detail::optimizer_ops::fp_barrier(x);
}

} // namespace cpu
} // namespace vx
