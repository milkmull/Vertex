#include "vertex/os/mutex.hpp"
#include "vertex/cpu/atomic/operations.hpp"

#include "vertex_impl/os/windows/windows.hpp"

namespace vx {
namespace os {

static_assert(sizeof(native_mutex_handle) == sizeof(SRWLOCK), "SRWLOCK mirror has the wrong size");
static_assert(alignof(native_mutex_handle) == alignof(SRWLOCK), "SRWLOCK mirror has the wrong alignment");

static PSRWLOCK srw(native_mutex_handle& handle) noexcept
{
    return reinterpret_cast<PSRWLOCK>(&handle);
}

namespace mutex {

success_info create(mutex_data& m)
{
    ::InitializeSRWLock(srw(m.m_handle));
    return success_info{};
}

void destroy(mutex_data&) noexcept
{
    // an SRWLOCK holds no resources
}

success_info lock(mutex_data& m)
{
    ::AcquireSRWLockExclusive(srw(m.m_handle));
    return success_info{};
}

bool try_lock(mutex_data& m) noexcept
{
    return ::TryAcquireSRWLockExclusive(srw(m.m_handle)) != 0;
}

void unlock(mutex_data& m) noexcept
{
    ::ReleaseSRWLockExclusive(srw(m.m_handle));
}

} // namespace mutex

namespace recursive_mutex {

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
    ::InitializeSRWLock(srw(m.m_handle));
    return success_info{};
}

void destroy(recursive_mutex_data&) noexcept
{}

success_info lock(recursive_mutex_data& m)
{
    const thread_id self = static_cast<thread_id>(::GetCurrentThreadId());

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
        ::AcquireSRWLockExclusive(srw(m.m_handle));
        store_owner(m.m_owner, self);
        m.m_count = 1;
    }

    return success_info{};
}

bool try_lock(recursive_mutex_data& m) noexcept
{
    const thread_id self = static_cast<thread_id>(::GetCurrentThreadId());

    if (load_owner(m.m_owner) == self)
    {
        if (m.m_count == static_cast<size_t>(-1))
        {
            return false;
        }
        ++m.m_count;
        return true;
    }

    if (!::TryAcquireSRWLockExclusive(srw(m.m_handle)))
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
    if (load_owner(m.m_owner) != static_cast<thread_id>(::GetCurrentThreadId()))
    {
        return;
    }

    if (--m.m_count == 0)
    {
        store_owner(m.m_owner, invalid_thread_id);
        ::ReleaseSRWLockExclusive(srw(m.m_handle));
    }
}

} // namespace recursive_mutex
} // namespace os
} // namespace vx
