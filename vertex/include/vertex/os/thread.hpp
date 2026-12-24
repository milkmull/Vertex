#pragma once

#include "vertex/config/attributes.hpp"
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
namespace thread {

//=============================================================================
// native types
//=============================================================================

#if defined(VX_HAVE_PTHREADS)

using native_thread_handle = pthread_t;
using thread_return = void*;
    #define VX_THREAD_CALL

#elif defined(VX_OS_WINDOWS)

using native_thread_handle = void*; // HANDLE
using thread_return = unsigned;
    #define VX_THREAD_CALL __stdcall

#else

// Unsupported or stub platform.
using native_thread_handle = char;
using thread_return = void;
    #define VX_THREAD_CALL

#endif

// The native entry point signature, so no allocation or trampoline is needed:
//     thread_return VX_THREAD_CALL my_entry(void* arg);
using thread_entry = thread_return(VX_THREAD_CALL*)(void*);

//=============================================================================
// thread
//=============================================================================

class thread_data;

// These are raw calls: preconditions are only checked by debug asserts.

// t must not be joinable, and entry must not be null. On failure, the caller still owns arg.
VX_API success_info create(thread_data& t, thread_entry entry, void* arg);

// t must be joinable. Both leave t empty on success.
VX_API success_info join(thread_data& t); // t must not be the calling thread
VX_API success_info detach(thread_data& t);

// Plain data: don't copy a joinable thread, and join or detach it before discarding.
class thread_data
{
public:

    bool is_joinable() const noexcept
    {
#if defined(VX_HAVE_PTHREADS)
        return m_joinable;
#else
        return m_id != invalid_thread_id;
#endif
    }

    // invalid_thread_id if empty
    thread_id get_id() const noexcept
    {
        return m_id;
    }

    // only meaningful while joinable
    native_thread_handle get_native_handle() const noexcept
    {
        return m_handle;
    }

private:

    friend success_info create(thread_data& t, thread_entry entry, void* arg);
    friend success_info join(thread_data& t);
    friend success_info detach(thread_data& t);

    native_thread_handle m_handle{};
    thread_id m_id = invalid_thread_id;

#if defined(VX_HAVE_PTHREADS)
    bool m_joinable = false; // pthread_t has no portable empty value
#endif
};

//=============================================================================
// this_thread
//=============================================================================

namespace this_thread {

VX_API thread_id get_id() noexcept;

} // namespace this_thread

inline bool equal(thread_id a, thread_id b) noexcept
{
    return a == b;
}

// t must be joinable
inline bool is_current(const thread_data& t) noexcept
{
    return equal(t.get_id(), this_thread::get_id());
}

} // namespace thread
} // namespace os
} // namespace vx
