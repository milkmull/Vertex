#pragma once

#include "vertex/base/time/duration.hpp"
#include "vertex/config/export.hpp"
#include "vertex/config/os.hpp"
#include "vertex/os/error_info.hpp"
#include "vertex/os/mutex.hpp"

#if defined(VX_HAVE_PTHREADS)
    #include <pthread.h>
#endif

namespace vx {
namespace os {

//=============================================================================
// native types
//=============================================================================

#if defined(VX_HAVE_PTHREADS)

using native_condition_variable_handle = pthread_cond_t;

#elif defined(VX_OS_WINDOWS)

// Layout mirror of CONDITION_VARIABLE, for the same reasons as native_mutex_handle.
// Verified against the real type by static_assert in the .cpp.
struct native_condition_variable_handle
{
    void* ptr;
};

#else

// Unsupported or stub platform.
struct native_condition_variable_handle
{
    char unused;
};

#endif

//=============================================================================
// condition variable
//=============================================================================

// Lets a thread sleep until another thread changes something that it waits for. What it
// waits for is up to the caller, and must be protected by the mutex:
//
//     waiting:                             changing:
//
//     mutex::lock(m);                      mutex::lock(m);
//     while (queue_is_empty())             push(job);
//     {                                    mutex::unlock(m);
//         condition_variable::wait(c, m);  condition_variable::notify_one(c);
//     }
//     job = pop();
//     mutex::unlock(m);
//
// Always wait in a loop like this one. A wait can also end without a reason, and another
// thread can be faster to take what was added.
namespace condition_variable {

// Plain data. A native condition variable must stay at one address, so don't copy or move it
// after create().
// The fields start with an underscore because only the functions below may use them.
struct condition_variable_data
{
    native_condition_variable_handle _handle{};
};

VX_API success_info create(condition_variable_data& c);
VX_API void destroy(condition_variable_data& c) noexcept; // no thread may be waiting

// m must be locked by this thread. It is unlocked during the wait, and locked again before
// this returns, also on failure. Every thread that waits at the same time must use the same m.
VX_API success_info wait(condition_variable_data& c, mutex::mutex_data& m);

enum class wait_result
{
    woken,
    timed_out,
    failed
};

// Like wait, but for no longer than d. If d is not positive, this does not sleep.
VX_API wait_result wait_for(condition_variable_data& c, mutex::mutex_data& m, time::duration d);

// Wakes one of the waiting threads, or all of them. Does nothing if there are none. m does
// not have to be locked.
VX_API void notify_one(condition_variable_data& c) noexcept;
VX_API void notify_all(condition_variable_data& c) noexcept;

inline native_condition_variable_handle* get_native_handle(condition_variable_data& c) noexcept
{
    return &c._handle;
}

} // namespace condition_variable
} // namespace os
} // namespace vx
