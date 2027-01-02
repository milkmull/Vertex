#include "vertex/os/error_format.hpp"
#include "vertex/base/memory.hpp"
#include "vertex/base/string/cstring.hpp"

#include <string.h>

namespace vx {
namespace os {

namespace {

inline const char* strerror_message(
    int error,
    char* scratch,
    size_t size) noexcept
{
#if defined(__GLIBC__) && defined(_GNU_SOURCE)
    // GNU: returns a pointer to the message.
    return ::strerror_r(error, scratch, size);
#else
    // POSIX/XSI: fills the buffer and returns a status.
    return ::strerror_r(error, scratch, size) == 0
        ? scratch
        : nullptr;
#endif
}

} // namespace

// Like the Windows version: truncates to size and does not null terminate.
size_t format_error(native_error error, native_buffer buffer, size_t size)
{
    if (!buffer || size == 0)
    {
        return 0;
    }

    char scratch[1024]{};
    const char* message = strerror_message(
        static_cast<int>(error), scratch, sizeof(scratch));

    if (!message)
    {
        return 0;
    }

    const size_t count = str::length(message);
    size_t out = (count < size) ? count : size;

    // Messages can be localized: don't cut a UTF-8 sequence in half.
    if (out < count)
    {
        while (out > 0 && (static_cast<unsigned char>(message[out]) & 0xC0) == 0x80)
        {
            --out;
        }
    }

    mem::copy(buffer, message, out);
    return out;
}

} // namespace os
} // namespace vx
