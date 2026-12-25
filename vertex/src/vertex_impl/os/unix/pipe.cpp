#include "vertex/os/pipe.hpp"
#include "vertex_impl/os/failure.hpp"

#include <fcntl.h>
#include <unistd.h>

namespace vx {
namespace os {

success_info create_pipe(pipe_handles& p)
{
    int fds[2] = { -1, -1 };

#if defined(__linux__) || defined(__FreeBSD__) || defined(__NetBSD__) || defined(__OpenBSD__)

    // atomic, so a concurrent fork + exec can't inherit the ends
    if (::pipe2(fds, O_CLOEXEC) != 0)
    {
        return fail();
    }

#else

    if (::pipe(fds) != 0)
    {
        return fail();
    }

    if (::fcntl(fds[0], F_SETFD, FD_CLOEXEC) != 0 || ::fcntl(fds[1], F_SETFD, FD_CLOEXEC) != 0)
    {
        const failure f = fail();
        ::close(fds[0]);
        ::close(fds[1]);
        return f;
    }

#endif

    p.read = fds[0];
    p.write = fds[1];
    return success_info{};
}

} // namespace os
} // namespace vx
