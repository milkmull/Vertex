#pragma once

#include "vertex/config/types.hpp"
#include "vertex/cpu/atomic/_core_ops/core_arch_ops_fwd.hpp"
#include "vertex/cpu/atomic/_core_ops/emulated.hpp"
#include "vertex/cpu/atomic/platform.hpp"
#include "vertex/cpu/atomic/storage.hpp"

#if defined(VX_PRIV_ATOMIC_ARCH_BACKEND_HEADER)
// clang-format off
    #include VX_PRIV_ATOMIC_ARCH_BACKEND_HEADER(vertex/cpu/atomic/_core_ops)
// clang-format on
#endif

namespace vx {
namespace cpu {
namespace _atomic_priv {

template <size_t Size, bool Signed>
struct core_arch_operations : public emulated_core_ops<Size, storage_traits<Size>::native_alignment, Signed>
{
};

} // namespace _atomic_priv
} // namespace cpu
} // namespace vx
