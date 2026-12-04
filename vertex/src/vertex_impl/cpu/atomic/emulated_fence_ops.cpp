#include "vertex/cpu/atomic/_fence/emulated.hpp"

namespace vx {
namespace cpu {
namespace _atomic_priv {

#if !defined(VX_PRIV_ATOMIC_HAS_NATIVE_COMPILER_BARRIER)

void emulated_fence_ops::compiler_barrier_impl() noexcept
{
}

#endif // !defined(VX_PRIV_ATOMIC_HAS_NATIVE_COMPILER_BARRIER)

} // namespace _atomic_priv
} // namespace cpu
} // namespace vx
