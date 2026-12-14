#pragma once

#include <cstdlib>

#include "vertex/config/attributes.hpp"
#include "vertex/config/macro.hpp"
#include "vertex/core/_term/_common/types.hpp"

namespace vx {
namespace term {
namespace detail {

struct term_ops_generic
{
    //=========================================================================
    // exit
    //=========================================================================

    // Normal termination: runs atexit handlers and static destructors, flushes
    // and closes C streams, then returns the code to the host environment.
    VX_NO_RETURN static inline void exit(const exit_code code) noexcept
    {
        std::exit(code);
    }

    //=========================================================================
    // abort
    //=========================================================================

    // Abnormal termination (SIGABRT). No atexit handlers or static destructors
    // run; a user SIGABRT handler can still observe it.
    VX_NO_RETURN static inline void abort() noexcept
    {
        std::abort();
    }

    //=========================================================================
    // trap
    //=========================================================================

    // No dedicated trap instruction here, so this is abort. The code is ignored.
    VX_NO_RETURN static VX_FORCE_INLINE void trap(const trap_code code) noexcept
    {
        VX_UNUSED(code);
        abort();
    }
};

} // namespace detail
} // namespace term
} // namespace vx
