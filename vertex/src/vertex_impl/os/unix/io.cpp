#include "vertex/os/io.hpp"
#include "vertex_impl/os/failure.hpp"
#include "vertex_impl/os/unix/unix.hpp"

#include <errno.h>
#include <fcntl.h>
#include <stdint.h>
#include <sys/stat.h>
#include <unistd.h>

namespace vx {
namespace os {

success_info open(native_handle& h, const native_cstring p, typename rw_mode::enum_type mode)
{
    initialize_handle(h);
    int flags = O_RDONLY;

    switch (mode)
    {
        // File must exist
        case rw_mode::none:
        case rw_mode::read:
        {
            flags = O_RDONLY;
            break;
        }
        // Always create or truncate the file
        case rw_mode::write:
        {
            flags = O_WRONLY | O_CREAT | O_TRUNC;
            break;
        }
        // Create if not exists, otherwise open existing
        case rw_mode::append:
        {
            flags = O_WRONLY | O_CREAT | O_APPEND;
            break;
        }
        // File must exist
        case rw_mode::read_write_exists:
        {
            flags = O_RDWR;
            break;
        }
        // Truncate if file exists, or create a new one
        case rw_mode::read_write_create:
        {
            flags = O_RDWR | O_CREAT | O_TRUNC;
            break;
        }
        // the values that start with an underscore are only for testing flags
        default:
        {
            return fail_with(err::invalid_argument);
        }
    }

    // O_CLOEXEC: non-inheritable, as on Windows. 0666 is filtered by the umask.
    const int fd = posix::retry_eintr([&]
        { return ::open(p, flags | O_CLOEXEC, 0666); });

    if (fd < 0)
    {
        return fail();
    }

    h = fd;
    return success_info{};
}

success_info flush(native_handle h)
{
    if (posix::retry_eintr([&]
            { return ::fsync(h); }) != 0)
    {
        const failure f = fail();
        const int e = static_cast<int>(f.value.native());

        // pipes, sockets and terminals have nothing to flush
        struct stat st{};
        if ((e == EINVAL || e == EROFS || e == ENOTSUP) && ::fstat(h, &st) == 0 && !S_ISREG(st.st_mode))
        {
            return success_info{};
        }

        return f;
    }

    return success_info{};
}

success_info tell(const native_handle h, file_position& pos)
{
    const off_t off = ::lseek(h, 0, SEEK_CUR);

    if (off < 0)
    {
        return fail();
    }

    pos = static_cast<file_position>(off);
    return success_info{};
}

success_info seek(native_handle h, file_offset off, stream_position from)
{
    int whence = SEEK_SET;
    switch (from)
    {
        case stream_position::begin:
        {
            whence = SEEK_SET;
            break;
        }
        case stream_position::current:
        {
            whence = SEEK_CUR;
            break;
        }
        case stream_position::end:
        {
            whence = SEEK_END;
            break;
        }
    }

    if (::lseek(h, static_cast<off_t>(off), whence) < 0)
    {
        const failure f = fail();

        // seeking before the start: report it the same way Windows does
        if (f.value.native() == static_cast<native_error>(EINVAL))
        {
            return success_info(err::out_of_range, f.value.native());
        }

        return f;
    }

    return success_info{};
}

success_info file_size(native_handle h, uint64_t& size)
{
    struct stat st{};

    if (::fstat(h, &st) != 0)
    {
        return fail();
    }

    if (!S_ISREG(st.st_mode))
    {
        // our own validation: st_size means nothing for other file types
        return err::unsupported_operation;
    }

    size = static_cast<uint64_t>(st.st_size);
    return success_info{};
}

success_info set_file_size(native_handle h, uint64_t size)
{
    // does not move the file offset
    if (posix::retry_eintr([&]
            { return ::ftruncate(h, static_cast<off_t>(size)); }) != 0)
    {
        return fail();
    }

    return success_info{};
}

} // namespace os
} // namespace vx
