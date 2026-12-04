#include "vertex/cpu/fence.hpp"

namespace vx {
namespace cpu {

#if !defined(VX_COMPILER_BARRIER)

void _atomic_priv::compiler_barrier_impl() noexcept
{
}

#endif // VX_COMPILER_BARRIER

} // namespace cpu
} // namespace vx
