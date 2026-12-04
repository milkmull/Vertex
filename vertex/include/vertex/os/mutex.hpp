#pragma once

#include "vertex/config/export.hpp"
#include "vertex/config/os.hpp"
#include "vertex/std/error/error_code.hpp"

#include <stddef.h>

#if defined(VX_HAVE_PTHREADS)
    #include <pthread.h>
#endif

namespace vx {
namespace os {

//=============================================================================
// Native handle types
//=============================================================================

#if defined(VX_HAVE_PTHREADS)

using mutex_handle = pthread_mutex_t;

#elif defined(VX_OS_WINDOWS)

// Layout mirror of SRWLOCK (a single pointer, ABI-stable and documented).
// Not named SRWLOCK/_RTL_SRWLOCK so it can't collide with <windows.h>.
// Verified against the real type by static_assert in the .cpp.
struct mutex_handle
{
    void* ptr;
};

#else

// Unsupported or stub platform.
struct mutex_handle
{
    char unused;
};

#endif

//=============================================================================
// Mutex
//=============================================================================

VX_API success mutex_create(mutex_handle& mtx);
VX_API void mutex_destroy(mutex_handle& mtx);

VX_API success mutex_lock(mutex_handle& mtx);
VX_API bool mutex_try_lock(mutex_handle& mtx);
VX_API void mutex_unlock(mutex_handle& mtx);

//=============================================================================
// Recursive Mutex
//=============================================================================

#if defined(VX_HAVE_PTHREAD_MUTEX_RECURSIVE)

// Native recursive mutex (PTHREAD_MUTEX_RECURSIVE), same handle as the plain one.
using recursive_mutex_handle = pthread_mutex_t;

#else

// No native recursive mutex: plain mutex plus bookkeeping.
// The owner id is required; a count alone can't tell whether the calling
// thread is the one already holding the lock.
struct recursive_mutex_handle
{
    mutex_handle mutex;
    size_t owner; // thread id of the current owner (valid only when count > 0)
    size_t count; // recursion depth, only touched by the owning thread
};

#endif

VX_API success recursive_mutex_create(recursive_mutex_handle& mtx);
VX_API void recursive_mutex_destroy(recursive_mutex_handle& mtx);

VX_API success recursive_mutex_lock(recursive_mutex_handle& mtx);
VX_API bool recursive_mutex_try_lock(recursive_mutex_handle& mtx);
VX_API void recursive_mutex_unlock(recursive_mutex_handle& mtx);

} // namespace os
} // namespace vx
