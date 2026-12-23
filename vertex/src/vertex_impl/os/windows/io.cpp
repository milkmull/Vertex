#include "vertex/os/io.hpp"
#include "vertex/core/error_code.hpp"
#include "vertex/core/types.hpp"
#include "vertex/os/error_info.hpp"
#include "vertex/os/stream.hpp"
#include "vertex_impl/os/windows/error_helpers.hpp"
#include "vertex_impl/os/windows/windows.hpp"

namespace vx {
namespace os {

success_info open(native_handle& h, const native_cstring p, typename rw_mode::enum_type mode)
{
    DWORD access = 0;
    DWORD creation = 0;

    switch (mode)
    {
        // File must exist
        case rw_mode::none:
        case rw_mode::read:
        {
            access = GENERIC_READ;
            creation = OPEN_EXISTING;
            break;
        }
        // Always create or truncate the file
        case rw_mode::write:
        {
            access = GENERIC_WRITE;
            creation = CREATE_ALWAYS;
            break;
        }
        // Create if not exists, otherwise open existing
        case rw_mode::append:
        {
            access = FILE_APPEND_DATA;
            creation = OPEN_ALWAYS;
            break;
        }
        // File must exist
        case rw_mode::read_write_exists:
        {
            access = GENERIC_READ | GENERIC_WRITE;
            creation = OPEN_EXISTING;
            break;
        }
        // Truncate if file exists, or create a new one
        case rw_mode::read_write_create:
        {
            access = GENERIC_READ | GENERIC_WRITE;
            creation = CREATE_ALWAYS;
            break;
        }
    }

    h = ::CreateFileW(
        p,
        access,
        FILE_SHARE_READ | FILE_SHARE_WRITE, // allow read and write sharing
        NULL,
        creation,
        FILE_ATTRIBUTE_NORMAL,
        NULL);

    if (!is_valid_handle(h))
    {
        return fail();
    }

    return success_info{};
}

success_info flush(native_handle h)
{
    if (!::FlushFileBuffers(h))
    {
        // capture first: GetFileType below may overwrite the last error
        const failure f = fail();
        const DWORD e = static_cast<DWORD>(f.value.native());

        // consoles and pipes have nothing to flush and reject FlushFileBuffers
        if ((e == ERROR_INVALID_HANDLE || e == ERROR_INVALID_FUNCTION) && ::GetFileType(h) != FILE_TYPE_DISK)
        {
            return success_info{};
        }

        return f;
    }

    return success_info{};
}

success_info truncate(native_handle h, uint64_t size)
{
    // does not move the file pointer, unlike SetFilePointerEx + SetEndOfFile
    FILE_END_OF_FILE_INFO eof{};
    eof.EndOfFile.QuadPart = static_cast<LONGLONG>(size);

    if (!::SetFileInformationByHandle(h, FileEndOfFileInfo, &eof, sizeof(eof)))
    {
        return fail();
    }

    return success_info{};
}

success_info tell(const native_handle h, file_position& pos)
{
    LARGE_INTEGER off{};

    // Use SetFilePointerEx to query the current position
    if (!::SetFilePointerEx(h, off, &off, FILE_CURRENT))
    {
        return fail();
    }

    pos = static_cast<file_position>(off.QuadPart);
    return success_info{};
}

success_info seek(native_handle h, file_offset off, stream_position from)
{
    LARGE_INTEGER distance{ 0 };
    distance.QuadPart = off;

    DWORD method = 0;
    switch (from)
    {
        case stream_position::begin:
        {
            method = FILE_BEGIN;
            break;
        }
        case stream_position::current:
        {
            method = FILE_CURRENT;
            break;
        }
        case stream_position::end:
        {
            method = FILE_END;
            break;
        }
    }

    if (!::SetFilePointerEx(h, distance, &distance, method))
    {
        return fail();
    }

    return success_info{};
}

success_info file_size(const native_handle h, uint64_t& size)
{
    LARGE_INTEGER lsize{};

    if (!::GetFileSizeEx(h, &lsize))
    {
        return fail();
    }

    size = static_cast<uint64_t>(lsize.QuadPart);
    return success_info{};
}

success_info set_file_size(native_handle h, uint64_t size)
{
    if (size > static_cast<uint64_t>(INT64_MAX))
    {
        // our own validation, not an OS failure: no native code
        return err::invalid_argument;
    }

    // Does not move the file pointer, unlike SetFilePointerEx + SetEndOfFile.
    // The handle needs FILE_WRITE_DATA (so not an append-only handle).
    FILE_END_OF_FILE_INFO eof{};
    eof.EndOfFile.QuadPart = static_cast<LONGLONG>(size);

    if (!::SetFileInformationByHandle(h, FileEndOfFileInfo, &eof, sizeof(eof)))
    {
        return fail();
    }

    return success_info{};
}

} // namespace os
} // namespace vx
