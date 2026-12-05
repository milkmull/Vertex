#pragma once

#include "vertex/config/types.hpp"
#include "vertex/cpu/atomic/_config/platform.hpp"
#include "vertex/cpu/atomic/_core_ops/core_arch_ops_fwd.hpp"
#include "vertex/cpu/atomic/storage_traits.hpp"

#if !defined(VX_ATOMIC_LOCK_FREE_ONLY)
    #include "vertex/cpu/atomic/_core_ops/emulated.hpp"
#endif

#if defined(VX_DETAIL_CPU_ATOMIC_ARCH_BACKEND_HEADER)
// clang-format off
    #include VX_DETAIL_CPU_ATOMIC_ARCH_BACKEND_HEADER(vertex/cpu/atomic/_core_ops)
// clang-format on
#endif

namespace vx {
namespace cpu {
namespace atomic {
namespace detail {

#if defined(VX_ATOMIC_LOCK_FREE_ONLY)

// Primary template: reached only when no backend specialization exists for this Size.
template <size_t Size, bool Signed>
struct core_arch_operations
{
    // Dependent on Size so it only fires on instantiation.
    static_assert(
        Size == 0,
        "vx::atomic: this type size is not lock-free on the target platform, "
        "and VX_ATOMIC_LOCK_FREE_ONLY is defined. Remove the macro to allow "
        "the lock-pool fallback, or use a smaller type.");

    static constexpr bool is_always_lock_free = false;
};

#else

template <size_t Size, bool Signed>
struct core_arch_operations : public core_ops_emulated<Size, storage_traits<Size>::native_alignment, Signed>
{
};

#endif

} // namespace detail
} // namespace atomic
} // namespace cpu
} // namespace vx
