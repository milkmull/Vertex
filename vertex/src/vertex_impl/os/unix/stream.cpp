#include "vertex/os/stream.hpp"
#include "vertex/base/error/assert.hpp"
#include "vertex/os/error_code.hpp"
#include "vertex_impl/os/unix/unix.hpp"

#include <errno.h>
#include <limits.h>
#include <unistd.h>

namespace vx {
namespace os {

namespace {

error_info io_failure(int e) noexcept
{
    const native_error n = static_cast<native_error>(e);
    err::code c = to_error_code(n);

    if (c == err::none)
    {
        c = err::failed;
    }

    return error_info(c, n);
}

inline size_t clamp_chunk(size_t size) noexcept
{
    return size < static_cast<size_t>(SSIZE_MAX) ? size : static_cast<size_t>(SSIZE_MAX);
}

} // namespace

native_handle get_stream_handle(stream s)
{
    static constexpr int std_handles[] = {
        STDIN_FILENO,
        STDOUT_FILENO,
        STDERR_FILENO
    };

    const size_t i = static_cast<size_t>(s);
    VX_ASSERT(i <= 2);
    return std_handles[i];
}

rw_result read(native_handle h, uint8_t* data, size_t size)
{
    size_t total = 0;

    while (size > 0)
    {
        const ssize_t got = posix::retry_eintr([&]
            { return ::read(h, data, clamp_chunk(size)); });

        if (got < 0)
        {
            return { total, io_failure(errno) };
        }

        if (got == 0)
        {
            return { total, err::eof };
        }

        data += got;
        size -= static_cast<size_t>(got);
        total += static_cast<size_t>(got);
    }

    return { total, err::none };
}

// Writing to a pipe or socket with no reader raises SIGPIPE, which terminates
// the process by default. Ignore or block it to get an error instead.
rw_result write(native_handle h, const uint8_t* data, size_t size)
{
    size_t total = 0;

    while (size > 0)
    {
        const ssize_t written = posix::retry_eintr([&]
            { return ::write(h, data, clamp_chunk(size)); });

        if (written < 0)
        {
            return { total, io_failure(errno) };
        }

        if (written == 0)
        {
            // no progress and no error to report
            return { total, err::failed };
        }

        data += written;
        size -= static_cast<size_t>(written);
        total += static_cast<size_t>(written);
    }

    return { total, err::none };
}

} // namespace os
} // namespace vx
