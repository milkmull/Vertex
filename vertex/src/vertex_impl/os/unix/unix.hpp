#pragma once

// Shared helpers only. Each source file includes the system headers it uses.
#include <errno.h>
#include <sys/types.h>

//=============================================================================
// helpers
//=============================================================================

// Named posix rather than unix: "unix" is a predefined macro in GNU dialects.
namespace vx {
namespace os {
namespace posix {

static_assert(sizeof(off_t) == 8, "64-bit file offsets required (_FILE_OFFSET_BITS=64)");

// Repeats a call that returns -1 while it is interrupted by a signal.
// Do not use for close(): the descriptor state is unspecified after EINTR.
template <typename F>
auto retry_eintr(F&& f) noexcept -> decltype(f())
{
    decltype(f()) result;

    do
    {
        result = f();

    } while (result == -1 && errno == EINTR);

    return result;
}

} // namespace posix
} // namespace os
} // namespace vx
