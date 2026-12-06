#pragma once

#include "vertex/config/attributes.hpp"
#include "vertex/config/export.hpp"

namespace vx {
namespace cpu {
namespace atomic {
namespace detail {
namespace lock_pool {

#if !defined(VX_CPU_ATOMIC_LOCK_FREE_ONLY)

VX_API VX_NO_DISCARD void* acquire(const volatile void* addr) noexcept;
VX_API void release(void* handle) noexcept;

class scoped_lock
{
public:

    explicit scoped_lock(const volatile void* addr) noexcept
        : m_handle(acquire(addr))
    {
    }

    ~scoped_lock()
    {
        release(m_handle);
    }

    scoped_lock(const scoped_lock&) = delete;
    scoped_lock& operator=(const scoped_lock&) = delete;
    scoped_lock(scoped_lock&&) = delete;
    scoped_lock& operator=(scoped_lock&&) = delete;

private:

    void* m_handle;
};

#else // defined(VX_CPU_ATOMIC_LOCK_FREE_ONLY)

template <typename T>
struct unavailable
{
    static constexpr bool value = false;
};

// Stub: compiles as long as nothing instantiates it. Any core_ops_emulated
// member that actually takes the lock triggers the assert.
class scoped_lock
{
public:

    // Template so the condition is dependent and only fires on instantiation.
    template <typename T>
    explicit scoped_lock(T*) noexcept
    {
        static_assert(unavailable<T>::value,
            "Operation requires the lock-based emulated backend, which is disabled by "
            "VX_CPU_ATOMIC_LOCK_FREE_ONLY, and the selected backend does not provide it");
    }

    scoped_lock(const scoped_lock&) = delete;
    scoped_lock& operator=(const scoped_lock&) = delete;
    scoped_lock(scoped_lock&&) = delete;
    scoped_lock& operator=(scoped_lock&&) = delete;
};


#endif // !defined(VX_CPU_ATOMIC_LOCK_FREE_ONLY)

} // namespace lock_pool
} // namespace detail
} // namespace atomic
} // namespace cpu
} // namespace vx
