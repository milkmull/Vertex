#include "vertex/cpu/atomic/_backends/emulated/fence.hpp"

namespace vx {
namespace cpu {
namespace atomic {
namespace detail {

#if !VX_DETAIL_CPU_ATOMIC_HAVE_NATIVE_COMPILER_BARRIER

void fence_ops_emulated::compiler_barrier_impl() noexcept
{
}

#endif // !VX_DETAIL_CPU_ATOMIC_HAVE_NATIVE_COMPILER_BARRIER

} // namespace detail
} // namespace atomic
} // namespace cpu
} // namespace vx
