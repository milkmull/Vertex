#include "vertex/os/thread.hpp"
#include "vertex/base/error/assert.hpp"

#include <process.h> // _beginthreadex

#include "vertex_impl/os/failure.hpp"
#include "vertex_impl/os/windows/windows.hpp"

namespace vx {
namespace os {
namespace thread {

success_info create(thread_data& t, thread_entry entry, void* arg)
{
    VX_ASSERT(!is_joinable(t) && entry);

    // _beginthreadex rather than CreateThread, so the CRT can set up the thread
    unsigned int id = 0;
    const uintptr_t handle = ::_beginthreadex(nullptr, 0, entry, arg, 0, &id);
    if (handle == 0)
    {
        return fail();
    }

    t._handle = reinterpret_cast<HANDLE>(handle);
    t._id = static_cast<thread_id>(id);
    return success_info{};
}

success_info join(thread_data& t)
{
    VX_ASSERT(is_joinable(t) && !is_current(t));

    if (::WaitForSingleObject(t._handle, INFINITE) != WAIT_OBJECT_0)
    {
        return fail();
    }

    ::CloseHandle(t._handle);
    t = thread_data{};
    return success_info{};
}

success_info detach(thread_data& t)
{
    VX_ASSERT(is_joinable(t));

    // the thread keeps running, its resources are freed when it exits
    if (!::CloseHandle(t._handle))
    {
        return fail();
    }

    t = thread_data{};
    return success_info{};
}

} // namespace thread
} // namespace os
} // namespace vx
