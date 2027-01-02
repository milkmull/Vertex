#pragma once

#include <intrin.h>

#include "vertex/config/attributes.hpp"
#include "vertex/cpu/_backends/msvc/barrier.hpp"

namespace vx {
namespace cpu {
namespace detail {

struct barrier_ops_msvc_x86 : public barrier_ops_msvc
{
    // x86 does not reorder reads with reads, or writes with writes

    static VX_FORCE_INLINE void read_barrier() noexcept
    {
        compiler_barrier();
    }

    static VX_FORCE_INLINE void write_barrier() noexcept
    {
        compiler_barrier();
    }

    static VX_FORCE_INLINE void full_barrier() noexcept
    {
        // a locked instruction is a full barrier, and faster than mfence
        long dummy = 0;
        compiler_barrier();
        _InterlockedIncrement(&dummy);
        compiler_barrier();
    }
};

} // namespace detail
} // namespace cpu
} // namespace vx
