#include "vertex/os/mutex.hpp"

#include <errno.h>

#if !defined(VX_HAVE_PTHREAD_MUTEX_RECURSIVE)
    #include "vertex/cpu/atomic/operations.hpp"
    #include "vertex/os/thread.hpp"
#endif

#include "vertex_impl/os/failure.hpp"

namespace vx {
namespace os {

// pthread functions return the error instead of setting errno
static success_info check(int error) noexcept
{
    if (error == 0)
    {
        return success_info{};
    }

    errno = error;
    return fail();
}

namespace mutex {

success_info create(mutex_data& m)
{
    return check(::pthread_mutex_init(&m.m_handle, nullptr));
}

void destroy(mutex_data& m) noexcept
{
    ::pthread_mutex_destroy(&m.m_handle);
}

success_info lock(mutex_data& m)
{
    return check(::pthread_mutex_lock(&m.m_handle));
}

bool try_lock(mutex_data& m) noexcept
{
    return ::pthread_mutex_trylock(&m.m_handle) == 0;
}

void unlock(mutex_data& m) noexcept
{
    ::pthread_mutex_unlock(&m.m_handle);
}

} // namespace mutex

namespace recursive_mutex {

#if defined(VX_HAVE_PTHREAD_MUTEX_RECURSIVE)

success_info create(recursive_mutex_data& m)
{
    pthread_mutexattr_t attr;
    int error = ::pthread_mutexattr_init(&attr);
    if (error != 0)
    {
        return check(error);
    }

    error = ::pthread_mutexattr_settype(&attr, PTHREAD_MUTEX_RECURSIVE);
    if (error == 0)
    {
        error = ::pthread_mutex_init(&m.m_handle, &attr);
    }

    ::pthread_mutexattr_destroy(&attr);
    return check(error);
}

void destroy(recursive_mutex_data& m) noexcept
{
    ::pthread_mutex_destroy(&m.m_handle);
}

success_info lock(recursive_mutex_data& m)
{
    return check(::pthread_mutex_lock(&m.m_handle));
}

bool try_lock(recursive_mutex_data& m) noexcept
{
    return ::pthread_mutex_trylock(&m.m_handle) == 0;
}

void unlock(recursive_mutex_data& m) noexcept
{
    ::pthread_mutex_unlock(&m.m_handle);
}

#else

// relaxed is enough: the native lock orders everything it protects
static thread_id load_owner(const thread_id& owner) noexcept
{
    return cpu::atomic::load(&owner, cpu::atomic::memory_order::relaxed);
}

static void store_owner(thread_id& owner, thread_id value) noexcept
{
    cpu::atomic::store(&owner, value, cpu::atomic::memory_order::relaxed);
}

success_info create(recursive_mutex_data& m)
{
    m.m_owner = invalid_thread_id;
    m.m_count = 0;
    return check(::pthread_mutex_init(&m.m_handle, nullptr));
}

void destroy(recursive_mutex_data& m) noexcept
{
    ::pthread_mutex_destroy(&m.m_handle);
}

success_info lock(recursive_mutex_data& m)
{
    const thread_id self = thread::this_thread::get_id();

    // only this thread can have stored its own id, so no lock is needed to check
    if (load_owner(m.m_owner) == self)
    {
        if (m.m_count == static_cast<size_t>(-1))
        {
            return err::out_of_range;
        }
        ++m.m_count;
    }
    else
    {
        const success_info result = check(::pthread_mutex_lock(&m.m_handle));
        if (!result)
        {
            return result;
        }
        store_owner(m.m_owner, self);
        m.m_count = 1;
    }

    return success_info{};
}

bool try_lock(recursive_mutex_data& m) noexcept
{
    const thread_id self = thread::this_thread::get_id();

    if (load_owner(m.m_owner) == self)
    {
        if (m.m_count == static_cast<size_t>(-1))
        {
            return false;
        }
        ++m.m_count;
        return true;
    }

    if (::pthread_mutex_trylock(&m.m_handle) != 0)
    {
        return false;
    }

    store_owner(m.m_owner, self);
    m.m_count = 1;
    return true;
}

void unlock(recursive_mutex_data& m) noexcept
{
    // ignore unlocks from a thread that does not hold the lock
    if (load_owner(m.m_owner) != thread::this_thread::get_id())
    {
        return;
    }

    if (--m.m_count == 0)
    {
        store_owner(m.m_owner, invalid_thread_id);
        ::pthread_mutex_unlock(&m.m_handle);
    }
}

#endif

} // namespace recursive_mutex
} // namespace os
} // namespace vx
