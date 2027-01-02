#include "vertex/os/entropy.hpp"
#include "vertex/base/error/assert.hpp"
#include "vertex_impl/os/failure.hpp"
#include "vertex_impl/os/scoped.hpp"
#include "vertex_impl/os/unix/unix.hpp"

#include <fcntl.h>
#include <unistd.h>

#if defined(HAVE_GETRANDOM)
    #include <sys/random.h>
#endif

namespace vx {
namespace os {

static success_info read_urandom(uint8_t* bytes, size_t count)
{
    const scoped_handle file{ posix::retry_eintr([]
        { return ::open("/dev/urandom", O_RDONLY | O_CLOEXEC); }) };

    if (!file.is_valid())
    {
        return fail();
    }

    while (count != 0)
    {
        const ssize_t n = posix::retry_eintr([&]
            { return ::read(file.get(), bytes, count); });

        if (n < 0)
        {
            return fail();
        }
        if (n == 0)
        {
            return fail_with(err::system_error); // never ends on a working system
        }

        bytes += n;
        count -= static_cast<size_t>(n);
    }

    return success_info{};
}

success_info get_entropy(uint8_t* bytes, size_t count)
{
    VX_ASSERT(bytes != nullptr || count == 0);

#if defined(HAVE_GETRANDOM)

    while (count != 0)
    {
        // returns less than asked for if the request is large or interrupted
        const ssize_t n = posix::retry_eintr([&]
            { return ::getrandom(bytes, count, 0); });

        if (n < 0)
        {
            if (errno == ENOSYS)
            {
                break; // the kernel is older than the C library
            }

            return fail();
        }

        bytes += n;
        count -= static_cast<size_t>(n);
    }

#endif

    return count != 0 ? read_urandom(bytes, count) : success_info{};
}

} // namespace os
} // namespace vx
