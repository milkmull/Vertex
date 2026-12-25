#include "vertex/os/error_code.hpp"

#include <errno.h>

namespace vx {
namespace os {

// Grouped to match the Windows mapping. Anything without a matching code becomes
// err::system_error.
err::code to_error_code(native_error e) noexcept
{
    const int value = static_cast<int>(e);

    // may alias each other, so they can't both be case labels
    if (value == ENOTSUP)
    {
        return err::unsupported_operation;
    }
#if EOPNOTSUPP != ENOTSUP
    if (value == EOPNOTSUPP)
    {
        return err::unsupported_operation;
    }
#endif

    switch (value)
    {
        case 0:
        {
            return err::none;
        }
        case ENOENT:
        case ENODEV:
        case ENXIO:
        {
            return err::resource_not_found;
        }
        case EEXIST:
        {
            return err::resource_already_exists;
        }
        case EACCES:
        case EPERM:
        case EROFS:
        case EBUSY:
        case ETXTBSY:
        {
            return err::permission_denied;
        }
        case ENOMEM:
        case ENOBUFS:
        case EMFILE:
        case ENFILE:
        {
            return err::out_of_memory;
        }
        case EFBIG:
        case EOVERFLOW:
        case E2BIG:
        case ERANGE:
        {
            return err::size_error;
        }
        case EINVAL:
        case EBADF:
        case EFAULT:
        case ENAMETOOLONG:
        case ENOTDIR:
        case EISDIR:
        {
            return err::invalid_argument;
        }
        case EILSEQ:
        {
            return err::invalid_data;
        }
        case ENOEXEC:
        {
            return err::unsupported_format;
        }
        case ENOSYS:
        case ESPIPE:
        {
            return err::unsupported_operation;
        }
        default:
        {
            return err::system_error;
        }
    }
}

native_error get_last_error()
{
    return static_cast<native_error>(errno);
}

void set_last_error(native_error error)
{
    errno = static_cast<int>(error);
}

} // namespace os
} // namespace vx
