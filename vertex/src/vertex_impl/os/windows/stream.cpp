#include "vertex/os/stream.hpp"
#include "vertex/base/error/assert.hpp"
#include "vertex/base/types.hpp"
#include "vertex/os/error_code.hpp"
#include "vertex/os/error_info.hpp"
#include "vertex/os/handle.hpp"
#include "vertex_impl/os/windows/windows.hpp"

namespace vx {
namespace os {

// WriteFile on a console handle can fail with ERROR_NOT_ENOUGH_MEMORY for large
// requests, so cap the chunk size well below MAXDWORD. Regular files and pipes
// just take a few more loop iterations.
static constexpr DWORD s_max_write_chunk = 32 * 1024;

// Failure of a WriteFile call. Captures the native error so callers can still
// inspect it (e.g. native() == ERROR_BROKEN_PIPE) after it decays to a plain error.
static error_info write_failure() noexcept
{
    const native_error n = get_last_error(); // first thing, before anything can clobber it
    err::code c = to_error_code(n);

    // a broken pipe is eof for readers, but a plain failure for writers
    if (c == err::eof)
    {
        c = err::system_error;
    }
    else if (c == err::none)
    {
        c = err::failed; // WriteFile failed without setting a last error
    }

    return error_info(c, n);
}

// Failure of a ReadFile call. Captures the native error so callers can still
// inspect it after it decays to a plain error.
static error_info read_failure() noexcept
{
    const native_error n = get_last_error(); // first thing, before anything can clobber it
    const DWORD e = static_cast<DWORD>(n);

    err::code c = to_error_code(n);

    // the write end of a pipe closing shows up as a broken pipe on the read side: that is eof
    if (e == ERROR_BROKEN_PIPE)
    {
        c = err::eof;
    }
    else if (c == err::none)
    {
        c = err::failed; // ReadFile failed without setting a last error
    }

    return error_info(c, n);
}

native_handle get_stream_handle(stream s)
{
    static constexpr DWORD std_handles[] = {
        STD_INPUT_HANDLE,
        STD_OUTPUT_HANDLE,
        STD_ERROR_HANDLE
    };

    const size_t i = static_cast<size_t>(s);
    VX_ASSERT(i <= 2);
    return ::GetStdHandle(std_handles[i]);
}

rw_result read(native_handle h, uint8_t* data, size_t size)
{
    size_t total = 0;

    while (size > 0)
    {
        DWORD got = 0;

        const DWORD chunk = size > static_cast<size_t>(MAXDWORD)
            ? MAXDWORD
            : static_cast<DWORD>(size);

        if (!::ReadFile(h, data, chunk, &got, nullptr))
        {
            return { total, read_failure() };
        }

        if (got == 0)
        {
            return { total, err::eof };
        }

        data += got;
        size -= got;
        total += static_cast<size_t>(got);
    }

    return { total, err::none };
}

rw_result write(native_handle h, const uint8_t* data, size_t size)
{
    size_t total = 0;

    while (size > 0)
    {
        DWORD written = 0;

        const DWORD chunk = size > s_max_write_chunk
            ? s_max_write_chunk
            : static_cast<DWORD>(size);

        if (!::WriteFile(h, data, chunk, &written, nullptr))
        {
            return { total, write_failure() };
        }

        if (written == 0)
        {
            // WriteFile succeeded but made no progress. The last error is stale,
            // so report a plain failure with no native code.
            return { total, err::failed };
        }

        data += written;
        size -= written;
        total += static_cast<size_t>(written);
    }

    return { total, err::none };
}

} // namespace os
} // namespace vx
