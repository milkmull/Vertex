#pragma once

#include "vertex/config/types.hpp"
#include "vertex/cpu/atomic/_common/core_arch_ops.hpp"
#include "vertex/cpu/atomic/_common/core_ops_fwd.hpp"
#include "vertex/cpu/atomic/_config/platform.hpp"

#if defined(VX_DETAIL_CPU_ATOMIC_BACKEND_HEADER)
    #include VX_DETAIL_CPU_ATOMIC_BACKEND_HEADER(core_ops)
#endif

namespace vx {
namespace cpu {
namespace atomic {
namespace detail {

template <size_t Size, bool Signed>
struct core_ops : public core_arch_ops<Size, Signed>
{
};

} // namespace detail
} // namespace atomic
} // namespace cpu
} // namespace vx
