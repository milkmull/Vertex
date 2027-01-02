#pragma once

#include "vertex/base/types.hpp"
#include "vertex/config/export.hpp"
#include "vertex/config/os.hpp"
#include "vertex/os/error_info.hpp"
#include "vertex/os/thread_id.hpp"

#if defined(VX_HAVE_PTHREADS)
    #include <pthread.h>
#endif

namespace vx {
namespace os {

//=============================================================================
// native types
//=============================================================================

#if defined(VX_HAVE_PTHREADS)

using native_mutex_handle = pthread_mutex_t;

#elif defined(VX_OS_WINDOWS)

// Layout mirror of SRWLOCK (a single pointer, ABI-stable and documented).
// Not named SRWLOCK/_RTL_SRWLOCK so it can't collide with <windows.h>.
// Verified against the real type by static_assert in the .cpp.
struct native_mutex_handle
{
    void* ptr;
};

#else

// Unsupported or stub platform.
struct native_mutex_handle
{
    char unused;
};

#endif

//=============================================================================
// mutex
//=============================================================================

namespace mutex {

// Plain data. A native mutex must stay at one address, so don't copy or move it after
// create().
// The fields start with an underscore because only the functions below may use them.
struct mutex_data
{
    native_mutex_handle _handle{};
};

VX_API success_info create(mutex_data& m);
VX_API void destroy(mutex_data& m) noexcept;

VX_API success_info lock(mutex_data& m);
VX_API bool try_lock(mutex_data& m) noexcept;
VX_API void unlock(mutex_data& m) noexcept;

inline native_mutex_handle* get_native_handle(mutex_data& m) noexcept
{
    return &m._handle;
}

} // namespace mutex

//=============================================================================
// recursive mutex
//
// Uses PTHREAD_MUTEX_RECURSIVE where available, otherwise it is simulated
// with a plain mutex, an owner and a recursion count.
//=============================================================================

namespace recursive_mutex {

// Plain data, with the same rules as mutex_data.
struct recursive_mutex_data
{
    native_mutex_handle _handle{};

#if !defined(VX_HAVE_PTHREAD_MUTEX_RECURSIVE)
    // Other threads read the owner while it changes, so the .cpp must access
    // it atomically. It is invalid_thread_id when unlocked.
    thread_id _owner = invalid_thread_id;
    size_t _count = 0; // only touched by the owner
#endif
};

VX_API success_info create(recursive_mutex_data& m);
VX_API void destroy(recursive_mutex_data& m) noexcept;

VX_API success_info lock(recursive_mutex_data& m);
VX_API bool try_lock(recursive_mutex_data& m) noexcept;
VX_API void unlock(recursive_mutex_data& m) noexcept;

// When simulated, locking this directly bypasses the owner and count.
inline native_mutex_handle* get_native_handle(recursive_mutex_data& m) noexcept
{
    return &m._handle;
}

} // namespace recursive_mutex
} // namespace os
} // namespace vx
