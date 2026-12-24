#include "vertex/os/thread.hpp"
#include "vertex/core/assert.hpp"
#include "vertex/core/memory.hpp"

#include <errno.h>

#include "vertex_impl/os/failure.hpp"

namespace vx {
namespace os {
namespace thread {

// POSIX does not promise that pthread_t is an integer, so copy its bytes
static thread_id to_thread_id(pthread_t handle) noexcept
{
    static_assert(sizeof(pthread_t) <= sizeof(thread_id), "pthread_t does not fit in thread_id");

    thread_id id = invalid_thread_id;
    mem::copy(&id, &handle, sizeof(handle));
    return id;
}

// pthread functions return the error instead of setting errno
static failure fail_with(int error) noexcept
{
    errno = error;
    return fail();
}

success_info create(thread_data& t, thread_entry entry, void* arg)
{
    VX_ASSERT(!t.is_joinable() && entry);

    pthread_t handle;
    const int error = ::pthread_create(&handle, nullptr, entry, arg);
    if (error != 0)
    {
        return fail_with(error);
    }

    t.m_handle = handle;
    t.m_id = to_thread_id(handle);
    t.m_joinable = true;
    return success_info{};
}

success_info join(thread_data& t)
{
    VX_ASSERT(t.is_joinable() && !is_current(t));

    const int error = ::pthread_join(t.m_handle, nullptr);
    if (error != 0)
    {
        return fail_with(error);
    }

    t = thread_data{};
    return success_info{};
}

success_info detach(thread_data& t)
{
    VX_ASSERT(t.is_joinable());

    const int error = ::pthread_detach(t.m_handle);
    if (error != 0)
    {
        return fail_with(error);
    }

    t = thread_data{};
    return success_info{};
}

namespace this_thread {

thread_id get_id() noexcept
{
    return to_thread_id(::pthread_self());
}

} // namespace this_thread
} // namespace thread
} // namespace os
} // namespace vx
