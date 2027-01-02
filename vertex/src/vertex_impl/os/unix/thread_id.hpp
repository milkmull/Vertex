#pragma once

#include "vertex/base/memory.hpp"
#include "vertex/os/thread_id.hpp"

#include <pthread.h>

namespace vx {
namespace os {
namespace posix {

// POSIX does not promise that pthread_t is an integer, so copy its bytes
inline thread_id to_thread_id(pthread_t handle) noexcept
{
    static_assert(sizeof(pthread_t) <= sizeof(thread_id), "pthread_t does not fit in thread_id");

    thread_id id = invalid_thread_id;
    mem::copy(&id, &handle, sizeof(handle));
    return id;
}

} // namespace posix
} // namespace os
} // namespace vx
