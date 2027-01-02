#include "vertex/cpu/barrier.hpp"

// Only needed on compilers without a backend
#if defined(VX_DETAIL_CPU_BACKEND_GENERIC)

namespace vx {
namespace cpu {
namespace detail {

void barrier_ops_generic::compiler_barrier() noexcept
{
}

} // namespace detail
} // namespace cpu
} // namespace vx

#endif // defined(VX_DETAIL_CPU_BACKEND_GENERIC)
