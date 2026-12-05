#pragma once

#include "vertex/config/attributes.hpp"
#include "vertex/config/export.hpp"
#include "vertex/config/types.hpp"
#include "vertex/cpu/atomic/_config/capabilities.hpp"
#include "vertex/cpu/atomic/_config/platform.hpp"

namespace vx {
namespace cpu {
namespace atomic {
namespace detail {

#if !defined(VX_ATOMIC_LOCK_FREE_ONLY)

namespace lock_pool {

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

} // namespace lock_pool

#endif // !defined(VX_ATOMIC_LOCK_FREE_ONLY)

} // namespace detail
} // namespace atomic
} // namespace cpu
} // namespace vx
