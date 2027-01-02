#pragma once

#include <intrin.h>

#include "vertex/config/attributes.hpp"
#include "vertex/cpu/_backends/generic/barrier.hpp"

namespace vx {
namespace cpu {
namespace detail {

// The cpu barriers depend on the architecture, so they are still unsupported here.
struct barrier_ops_msvc : public barrier_ops_generic
{
    static VX_FORCE_INLINE void compiler_barrier() noexcept
    {
        _ReadWriteBarrier();
    }
};

} // namespace detail
} // namespace cpu
} // namespace vx
