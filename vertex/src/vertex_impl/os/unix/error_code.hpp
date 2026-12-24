#include "vertex/os/error_code.hpp"

#include <errno.h>

namespace vx {
namespace os {

err::code to_error_code(native_error e) noexcept
{
    switch (static_cast<int>(e))
    {
        case 0:
        {
            return err::none;
        }
        case ENOENT:
        {
            return err::resource_not_found;
        }
        case EEXIST:
        {
            return err::resource_already_exists;
        }
        case EACCES:
        case EPERM:
        {
            return err::permission_denied;
        }
        case ENOMEM:
        {
            return err::out_of_memory;
        }
        case EINVAL:
        {
            return err::invalid_argument;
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
