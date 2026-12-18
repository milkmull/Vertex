#pragma once

#include "vertex/config/attributes.hpp"
#include "vertex/core/_term/_common/term_ops.hpp"

namespace vx {
namespace term {

//=========================================================================
// exit codes
//=========================================================================

using exit_code = detail::exit_code;

enum : exit_code
{
    exit_success = EXIT_SUCCESS,
    exit_failure = EXIT_FAILURE,
};

//=========================================================================
// exit
//=========================================================================

// Normal termination: runs atexit handlers and static destructors, flushes
// and closes C streams, then returns the code to the host environment.
VX_NO_RETURN inline void exit(const detail::exit_code code) noexcept
{
    detail::term_ops::exit(code);
}

//=========================================================================
// abort
//=========================================================================

// Abnormal termination (SIGABRT). No atexit handlers or static destructors
// run; a user SIGABRT handler can still observe it.
VX_NO_RETURN inline void abort() noexcept
{
    detail::term_ops::abort();
}

//=========================================================================
// fail_fast codes
//=========================================================================

using fail_fast_code = detail::fail_fast_code;

// Values mirror the FAST_FAIL_* constants in winnt.h. Only MSVC passes the
// code to the OS (it shows up in the crash report); other compilers ignore it.
// Other FAST_FAIL_* values can still be passed, since trap takes an unsigned
// int rather than this enum.
enum : fail_fast_code
{
    fail_fast_invalid_arg = 5,
    fail_fast_fatal = 7,
};

//=========================================================================
// trap
//=========================================================================

// Terminates the process immediately, with no cleanup: no atexit handlers, no
// static destructors, no terminate handler, no stack unwinding, and (where the
// platform allows) no way for a user handler to intercept it. Use it where the
// process state can no longer be trusted, such as heap corruption or a
// violated invariant in an allocator.
VX_NO_RETURN VX_FORCE_INLINE void fail_fast(const fail_fast_code code = fail_fast_fatal) noexcept
{
    detail::term_ops::fail_fast(code);
}

} // namespace term
} // namespace vx
