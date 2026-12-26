#pragma once

#include "vertex/config/attributes.hpp"
#include "vertex/core/error/_fail_fast/_common/fail_fast_ops.hpp"

namespace vx {
namespace err {

//=========================================================================
// fail_fast codes
//=========================================================================

using fail_fast_code = detail::fail_fast_code;

// Values mirror the FAST_FAIL_* constants in winnt.h. Only MSVC passes the
// code to the OS (it shows up in the crash report); other compilers ignore it.
// Other FAST_FAIL_* values can also be passed.
enum : fail_fast_code
{
    fail_fast_invalid_arg = 5,
    fail_fast_fatal = 7,
};

//=========================================================================
// fail_fast
//=========================================================================

// Terminates the process immediately, with no cleanup: no atexit handlers, no
// static destructors, no terminate handler, no stack unwinding, and (where the
// platform allows) no way for a user handler to intercept it. Use it where the
// process state can no longer be trusted, such as heap corruption or a
// violated invariant in an allocator.
VX_NO_RETURN VX_FORCE_INLINE void fail_fast(const fail_fast_code code = fail_fast_fatal) noexcept
{
    detail::fail_fast_ops::fail_fast(code);
}

} // namespace err
} // namespace vx
