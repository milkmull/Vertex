#pragma once

#include "vertex/config/attributes.hpp"
#include "vertex/core/error/_fail_fast/_common/types.hpp"

namespace vx {
namespace err {
namespace detail {

struct fail_fast_ops
{
    // __builtin_trap needs no header and works in freestanding builds. It has
    // nowhere to put the code, so the code is ignored.
    VX_NO_RETURN static VX_FORCE_INLINE void fail_fast(const fail_fast_code) noexcept
    {
        __builtin_trap();
    }
};

} // namespace detail
} // namespace err
} // namespace vx
