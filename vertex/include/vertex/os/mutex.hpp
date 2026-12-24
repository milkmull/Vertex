#pragma once

#include "vertex/config/export.hpp"
#include "vertex/config/os.hpp"
#include "vertex/core/types.hpp"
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

class mutex_data;

VX_API success_info create(mutex_data& m);
VX_API void destroy(mutex_data& m) noexcept;

VX_API success_info lock(mutex_data& m);
VX_API bool try_lock(mutex_data& m) noexcept;
VX_API void unlock(mutex_data& m) noexcept;

// A native mutex must stay at one address, so this can't be copied or moved.
class mutex_data
{
public:

    mutex_data() = default;
    mutex_data(const mutex_data&) = delete;
    mutex_data& operator=(const mutex_data&) = delete;

    native_mutex_handle* get_native_handle() noexcept
    {
        return &m_handle;
    }

private:

    friend success_info create(mutex_data& m);
    friend void destroy(mutex_data& m) noexcept;
    friend success_info lock(mutex_data& m);
    friend bool try_lock(mutex_data& m) noexcept;
    friend void unlock(mutex_data& m) noexcept;

    native_mutex_handle m_handle{};
};

} // namespace mutex

//=============================================================================
// recursive mutex
//
// Uses PTHREAD_MUTEX_RECURSIVE where available, otherwise it is simulated
// with a plain mutex, an owner and a recursion count.
//=============================================================================

namespace recursive_mutex {

class recursive_mutex_data;

VX_API success_info create(recursive_mutex_data& m);
VX_API void destroy(recursive_mutex_data& m) noexcept;

VX_API success_info lock(recursive_mutex_data& m);
VX_API bool try_lock(recursive_mutex_data& m) noexcept;
VX_API void unlock(recursive_mutex_data& m) noexcept;

class recursive_mutex_data
{
public:

    recursive_mutex_data() = default;
    recursive_mutex_data(const recursive_mutex_data&) = delete;
    recursive_mutex_data& operator=(const recursive_mutex_data&) = delete;

    // When simulated, locking this directly bypasses the owner and count.
    native_mutex_handle* get_native_handle() noexcept
    {
        return &m_handle;
    }

private:

    friend success_info create(recursive_mutex_data& m);
    friend void destroy(recursive_mutex_data& m) noexcept;
    friend success_info lock(recursive_mutex_data& m);
    friend bool try_lock(recursive_mutex_data& m) noexcept;
    friend void unlock(recursive_mutex_data& m) noexcept;

    native_mutex_handle m_handle{};

#if !defined(VX_HAVE_PTHREAD_MUTEX_RECURSIVE)
    // Other threads read the owner while it changes, so the .cpp must access
    // it atomically. It is invalid_thread_id when unlocked.
    thread_id m_owner = invalid_thread_id;
    size_t m_count = 0; // only touched by the owner
#endif
};

} // namespace recursive_mutex
} // namespace os
} // namespace vx
