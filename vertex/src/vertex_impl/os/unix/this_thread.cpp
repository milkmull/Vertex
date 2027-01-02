#include "vertex/os/this_thread.hpp"
#include "vertex_impl/os/unix/thread_id.hpp"

namespace vx {
namespace os {
namespace this_thread {

thread_id get_id() noexcept
{
    return posix::to_thread_id(::pthread_self());
}

} // namespace this_thread
} // namespace os
} // namespace vx
