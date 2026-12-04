#pragma once

#include "vertex/config/types.hpp"
#include "vertex/cpu/atomic/_core_ops/core_arch_ops.hpp"
#include "vertex/cpu/atomic/_core_ops/core_ops_fwd.hpp"
#include "vertex/cpu/atomic/platform.hpp"

#if defined(VX_PRIV_ATOMIC_BACKEND_HEADER)
// clang-format off
    #include VX_PRIV_ATOMIC_BACKEND_HEADER(vertex/cpu/atomic/_core_ops, VX_PRIV_ATOMIC_CORE_BACKEND)
// clang-format on
#endif

namespace vx {
namespace cpu {
namespace _atomic_priv {

template <size_t Size, bool Signed>
struct core_operations : public core_arch_operations<Size, Signed>
{
};

} // namespace _atomic_priv
} // namespace cpu
} // namespace vx
