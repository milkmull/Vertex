#pragma once

#include "vertex/base/types.hpp"
#include "vertex/config/attributes.hpp"
#include "vertex/config/export.hpp"
#include "vertex/config/os.hpp"
#include "vertex/os/error_info.hpp"
#include "vertex/os/this_thread.hpp"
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

// Plain data: don't copy a joinable thread, and join or detach it before discarding.
// The fields start with an underscore because only the functions below may use them.
struct thread_data
{
    native_thread_handle _handle{}; // only meaningful while joinable
    thread_id _id = invalid_thread_id;

#if defined(VX_HAVE_PTHREADS)
    bool _joinable = false; // pthread_t has no portable empty value
#endif
};

// These are raw calls: preconditions are only checked by debug asserts.

// t must not be joinable, and entry must not be null. On failure, the caller still owns arg.
VX_API success_info create(thread_data& t, thread_entry entry, void* arg);

// t must be joinable. Both leave t empty on success.
VX_API success_info join(thread_data& t); // t must not be the calling thread
VX_API success_info detach(thread_data& t);

inline bool is_joinable(const thread_data& t) noexcept
{
#if defined(VX_HAVE_PTHREADS)
    return t._joinable;
#else
    return t._id != invalid_thread_id;
#endif
}

// invalid_thread_id if empty
inline thread_id get_id(const thread_data& t) noexcept
{
    return t._id;
}

// t must be joinable
inline native_thread_handle get_native_handle(const thread_data& t) noexcept
{
    return t._handle;
}

inline bool equal(thread_id a, thread_id b) noexcept
{
    return a == b;
}

// t must be joinable
inline bool is_current(const thread_data& t) noexcept
{
    return equal(get_id(t), this_thread::get_id());
}

} // namespace thread
} // namespace os
} // namespace vx
