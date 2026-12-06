#pragma once

#include "vertex/cpu/atomic/_backends/emulated/core_ops.hpp"
#include "vertex/cpu/atomic/_common/core_arch_ops_fwd.hpp"
#include "vertex/cpu/atomic/_config/platform.hpp"
#include "vertex/cpu/atomic/storage_traits.hpp"

#if defined(VX_DETAIL_CPU_ATOMIC_ARCH_BACKEND_HEADER)
    #include VX_DETAIL_CPU_ATOMIC_ARCH_BACKEND_HEADER(core_ops)
#endif

namespace vx {
namespace cpu {
namespace atomic {
namespace detail {

// Primary template: used for any Size the selected backend doesn't specialize.
// Falls back to the lock pool, or, with VX_CPU_ATOMIC_LOCK_FREE_ONLY, to the
// stub that asserts on use.
template <size_t Size, bool Signed>
struct core_arch_ops : core_ops_emulated<Size, storage_traits<Size>::native_alignment, Signed>
{
};

} // namespace detail
} // namespace atomic
} // namespace cpu
} // namespace vx
