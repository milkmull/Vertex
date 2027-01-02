#pragma once

#include "vertex/config/attributes.hpp"

namespace vx {
namespace cpu {
namespace detail {

struct pause_ops_generic
{
    static VX_FORCE_INLINE void pause() noexcept
    {
    }
};

} // namespace detail
} // namespace cpu
} // namespace vx
