#pragma once

#include "vertex/base/types.hpp"
#include "vertex/base/memory.hpp"
#include "vertex/os/heap.hpp"

namespace vx {
namespace range {
namespace detail {

// Uninitialized scratch space for up to n objects. cap may be less than n,
// including 0. Callers construct and destroy the objects themselves.
template <typename T>
class temp_buffer
{
    static constexpr size_t stack_bytes = 4096;
    static constexpr size_t stack_count = stack_bytes / sizeof(T);

public:

    explicit temp_buffer(size_t n) noexcept
    {
        if (n <= stack_count)
        {
            ptr = reinterpret_cast<T*>(m_stack);
            cap = n;
            return;
        }

        // try the heap, asking for half as much after each failure
        constexpr size_t max_count = static_cast<size_t>(-1) / 2 / sizeof(T);
        for (size_t count = n < max_count ? n : max_count; count > stack_count; count /= 2)
        {
            void* p = os::heap::allocate_aligned(count * sizeof(T), alignof(T));
            if (p)
            {
                ptr = static_cast<T*>(p);
                cap = count;
                return;
            }
        }

        ptr = reinterpret_cast<T*>(m_stack);
        cap = stack_count;
    }

    ~temp_buffer()
    {
        if (ptr != reinterpret_cast<T*>(m_stack))
        {
            os::heap::deallocate_aligned(ptr, cap * sizeof(T), alignof(T));
        }
    }

    temp_buffer(const temp_buffer&) = delete;
    temp_buffer& operator=(const temp_buffer&) = delete;

    T* ptr;
    size_t cap;

private:

    alignas(T) unsigned char m_stack[stack_bytes];
};

} // namespace detail
} // namespace range
} // namespace vx
