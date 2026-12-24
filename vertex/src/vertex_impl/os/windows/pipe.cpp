#include "vertex/os/pipe.hpp"
#include "vertex_impl/os/failure.hpp"
#include "vertex_impl/os/windows/windows.hpp"

namespace vx {
namespace os {

success_info create_pipe(pipe_handles& p)
{
    HANDLE read_end = NULL;
    HANDLE write_end = NULL;

    // null security attributes make both handles non-inheritable
    if (!::CreatePipe(&read_end, &write_end, NULL, 0))
    {
        return fail();
    }

    p.read = read_end;
    p.write = write_end;
    return success_info{};
}

} // namespace os
} // namespace vx
