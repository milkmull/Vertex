#include "vertex/cpu/atomic/_backends/emulated/lock_pool.hpp"

#if !defined(VX_CPU_ATOMIC_LOCK_FREE_ONLY)

    #include "vertex/config/warnings.hpp"
    #include "vertex/cpu/cache.hpp"
    #include "vertex/cpu/pause.hpp"

    #if !defined(VX_CPU_ATOMIC_LOCK_POOL_SIZE_LOG2)
        #define VX_CPU_ATOMIC_LOCK_POOL_SIZE_LOG2 5 // 32 locks
    #endif

    // The pool sits below the os layer, so it uses the native locks directly.
    // This include is the one exception to that.
    #if defined(_WIN32)
        #include "vertex_impl/os/windows/windows.hpp"
    #elif defined(VX_HAVE_PTHREADS)
        #include <pthread.h>
    #else
        #error "vertex_impl/cpu/atomic/lock_pool.cpp: the lock pool needs Windows SRWLOCK or pthreads"
    #endif

namespace vx {
namespace cpu {
namespace atomic {
namespace detail {

    #if defined(_WIN32)

struct mutex
{
    SRWLOCK m = SRWLOCK_INIT;

    void lock() noexcept
    {
        ::AcquireSRWLockExclusive(&m);
    }

    void unlock() noexcept
    {
        #if defined(_MSC_VER)
        _Analysis_assume_lock_held_(m);
        #endif
        ::ReleaseSRWLockExclusive(&m);
    }
};

    #else

struct mutex
{
    pthread_mutex_t m = PTHREAD_MUTEX_INITIALIZER;

    void lock() noexcept
    {
        for (int i = 0; i < 5; ++i)
        {
            if (pthread_mutex_trylock(&m) == 0)
            {
                return;
            }

            pause();
        }

        pthread_mutex_lock(&m);
    }

    void unlock() noexcept
    {
        pthread_mutex_unlock(&m);
    }
};

    #endif

VX_WARNING_PUSH()
VX_WARNING_DISABLE("-Wpadded", 4324) // slot is intentionally padded to avoid false sharing

struct VX_CPU_FALSE_SHARING_ALIGNED slot
{
    mutex mtx;
};

VX_WARNING_POP()

static_assert(sizeof(slot) % VX_CPU_FALSE_SHARING_SIZE == 0, "lock pool slot must be padded");

constexpr size_t pool_size = size_t(1) << VX_CPU_ATOMIC_LOCK_POOL_SIZE_LOG2;
static_assert(VX_CPU_ATOMIC_LOCK_POOL_SIZE_LOG2 >= 0 && VX_CPU_ATOMIC_LOCK_POOL_SIZE_LOG2 <= 16,
    "VX_CPU_ATOMIC_LOCK_POOL_SIZE_LOG2 out of range");

static slot s_pool[pool_size];

static size_t index_of(const volatile void* p) noexcept
{
    // Fibonacci hash; use high bits of the product. Always 64-bit math,
    // so there's no shift-by-width edge case when pool_size == 1.
    uint64_t x = static_cast<uint64_t>(reinterpret_cast<uintptr_t>(p));
    x *= 0x9E3779B97F4A7C15ull;
    return static_cast<size_t>(x >> 32) & (pool_size - 1);
}

VX_NO_DISCARD void* lock_pool::acquire(const volatile void* addr) noexcept
{
    slot& s = s_pool[index_of(addr)];
    s.mtx.lock();
    return &s;
}

void lock_pool::release(void* handle) noexcept
{
    static_cast<slot*>(handle)->mtx.unlock();
}

} // namespace detail
} // namespace atomic
} // namespace cpu
} // namespace vx

#endif // !defined(VX_CPU_ATOMIC_LOCK_FREE_ONLY)
