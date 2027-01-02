#pragma once

#include "vertex/config/attributes.hpp"
#include "vertex/cpu/_common/pause_ops.hpp"

// Based on: https://github.com/libsdl-org/SDL/blob/main/include/SDL3/SDL_atomic.h#L346

namespace vx {
namespace cpu {

// Tells the cpu that this is a spin loop, which saves power and lets another hardware
// thread run. Call it once per iteration. Does nothing where there is no such instruction.
VX_FORCE_INLINE void pause() noexcept
{
    detail::pause_ops::pause();
}

} // namespace cpu
} // namespace vx
