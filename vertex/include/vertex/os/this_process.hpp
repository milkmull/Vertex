#pragma once

#include "vertex/config/attributes.hpp"
#include "vertex/config/export.hpp"
#include "vertex/os/exit_code.hpp"
#include "vertex/os/process_id.hpp"

namespace vx {
namespace os {

//=============================================================================
// this_process
//=============================================================================

namespace this_process {

VX_API process_id get_pid() noexcept;

// Ends the process normally: runs static destructors and atexit handlers, and flushes the
// C streams. Local variables are not destroyed.
VX_NO_RETURN VX_API void exit(exit_code code);

// Ends the process without any cleanup.
VX_NO_RETURN VX_API void exit_now(exit_code code) noexcept;

// Ends the process as a crash, which a debugger or crash handler can catch. No cleanup.
// If memory can no longer be trusted, use err::fail_fast instead.
VX_NO_RETURN VX_API void abort() noexcept;

} // namespace this_process
} // namespace os
} // namespace vx
