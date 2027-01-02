#include "vertex/os/thread.hpp"
#include "vertex/base/error/assert.hpp"

#include <errno.h>

#include "vertex_impl/os/failure.hpp"
#include "vertex_impl/os/unix/thread_id.hpp"

namespace vx {
namespace os {
namespace thread {

// pthread functions return the error instead of setting errno
static failure fail_with(int error) noexcept
{
    errno = error;
    return fail();
}

success_info create(thread_data& t, thread_entry entry, void* arg)
{
    VX_ASSERT(!is_joinable(t) && entry);

    pthread_t handle;
    const int error = ::pthread_create(&handle, nullptr, entry, arg);
    if (error != 0)
    {
        return fail_with(error);
    }

    t._handle = handle;
    t._id = posix::to_thread_id(handle);
    t._joinable = true;
    return success_info{};
}

success_info join(thread_data& t)
{
    VX_ASSERT(is_joinable(t) && !is_current(t));

    const int error = ::pthread_join(t._handle, nullptr);
    if (error != 0)
    {
        return fail_with(error);
    }

    t = thread_data{};
    return success_info{};
}

success_info detach(thread_data& t)
{
    VX_ASSERT(is_joinable(t));

    const int error = ::pthread_detach(t._handle);
    if (error != 0)
    {
        return fail_with(error);
    }

    t = thread_data{};
    return success_info{};
}

} // namespace thread
} // namespace os
} // namespace vx
