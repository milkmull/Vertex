#include "vertex/os/this_thread.hpp"
#include "vertex_impl/os/windows/windows.hpp"

namespace vx {
namespace os {
namespace this_thread {

thread_id get_id() noexcept
{
    return static_cast<thread_id>(::GetCurrentThreadId());
}

} // namespace this_thread
} // namespace os
} // namespace vx
