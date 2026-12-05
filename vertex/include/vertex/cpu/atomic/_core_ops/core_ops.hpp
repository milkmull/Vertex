#pragma once

#include "vertex/config/types.hpp"
#include "vertex/cpu/atomic/_config/platform.hpp"
#include "vertex/cpu/atomic/_core_ops/core_arch_ops.hpp"
#include "vertex/cpu/atomic/_core_ops/core_ops_fwd.hpp"

#if defined(VX_DETAIL_CPU_ATOMIC_BACKEND_HEADER)
// clang-format off
    #include VX_DETAIL_CPU_ATOMIC_BACKEND_HEADER(vertex/cpu/atomic/_core_ops, VX_DETAIL_CPU_ATOMIC_CORE_BACKEND)
// clang-format on
#endif

namespace vx {
namespace cpu {
namespace atomic {
namespace detail {

template <size_t Size, bool Signed>
struct core_operations : public core_arch_operations<Size, Signed>
{
};

} // namespace detail
} // namespace atomic
} // namespace cpu
} // namespace vx
