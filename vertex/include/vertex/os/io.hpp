#pragma once

#include "vertex/base/flags.hpp"
#include "vertex/base/types.hpp"
#include "vertex/config/export.hpp"
#include "vertex/base/error/error_code.hpp"
#include "vertex/os/error_info.hpp"
#include "vertex/os/handle.hpp"
#include "vertex/os/native_string.hpp"
#include "vertex/os/stream.hpp"

namespace vx {
namespace os {

enum class stream_position
{
    begin,
    current,
    end
};

// https://man7.org/linux/man-pages/man3/fopen.3.html

VX_FLAGS_DECLARE_BEGIN(rw_mode)
{
    none = 0,

    read = VX_BIT(1),              // file must exist
    write = VX_BIT(2),             // always create or truncate the file
    append = VX_BIT(3),            // create if not exists, otherwise open existing
    read_write_exists = VX_BIT(4), // file must exist
    read_write_create = VX_BIT(5), // truncate if file exists, or create a new one

    _can_read = read | read_write_exists | read_write_create,
    _can_write = write | read_write_exists | read_write_create | append,
    _can_read_write = _can_read | _can_write

} VX_FLAGS_DECLARE_END(rw_mode)

//=========================================================================
// streams
//
// On failure, native() on the returned info holds the OS error, or
// no_error() if the failure did not come from the OS (e.g. argument
// validation, or a read/write that made no progress).
//=========================================================================

// On success, h receives the opened handle.
VX_API success_info open(native_handle& h, const native_cstring p, typename rw_mode::enum_type mode);

inline void close(native_handle h) noexcept
{
    close_handle(h);
}

VX_API success_info flush(native_handle h);

VX_API success_info file_size(native_handle h, uint64_t& size);
VX_API success_info set_file_size(native_handle h, uint64_t size);

inline success_info truncate(native_handle h, uint64_t size)
{
    return set_file_size(h, size);
}

using file_position = int64_t;
using file_offset = int64_t;

VX_API success_info tell(const native_handle h, file_position& pos);
VX_API success_info seek(native_handle h, file_offset off, stream_position from);

#if defined(VX_OS_WINDOWS)
constexpr native_cstring null_file = VX_OS_NATIVE_LITERAL("NUL");
#else
constexpr native_cstring null_file = VX_OS_NATIVE_LITERAL("/dev/null");
#endif

inline success_info open_null_in(native_handle& h)
{
    return open(h, null_file, rw_mode::read);
}

inline success_info open_null_out(native_handle& h)
{
    return open(h, null_file, rw_mode::write);
}

inline success_info open_null_err(native_handle& h)
{
    return open(h, null_file, rw_mode::write);
}

} // namespace os
} // namespace vx
