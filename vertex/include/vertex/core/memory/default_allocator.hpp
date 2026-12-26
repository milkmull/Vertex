#pragma once

#include "vertex/config/attributes.hpp"
#include "vertex/core/error/assert.hpp"
#include "vertex/core/bit.hpp"
#include "vertex/core/memory.hpp"
#include "vertex/core/type_traits.hpp"

// Allocator preconditions (see allocator_traits.hpp for the full contract)
//   - allocate(0) is a precondition violation. Containers represent "empty" as a
//     null pointer and must not call the allocator. In release builds it returns
//     nullptr rather than reaching the underlying allocation function.
//   - deallocate(p, n) requires a non-null p and the same n that was allocated.

namespace vx {
namespace mem {

//=========================================================================
// default allocator
//=========================================================================

template <typename T>
class default_allocator
{
public:

    using value_type = T;
    using pointer = value_type*;
    using size_type = size_t;
    using difference_type = ptrdiff_t;

    using is_always_equal = traits::true_type;

    static constexpr size_t alignment = alignof(T);
    static_assert(alignof(T) <= max_align, "over-aligned type: use aligned_allocator<T, Alignment>");

    template <typename U>
    struct rebind
    {
        using other = default_allocator<U>;
    };

    default_allocator() noexcept = default;

    template <typename U>
    default_allocator(const default_allocator<U>&) noexcept
    {
    }

    static constexpr size_type max_size() noexcept
    {
        return max_array_size<T>();
    }

    // Returns nullptr on failure (count too large or out of memory).
    VX_NO_DISCARD VX_ALLOCATOR static pointer allocate(const size_type count) noexcept
    {
        VX_ASSERT(count != 0);

        if VX_UNLIKELY (count == 0 || count > max_size())
        {
            return nullptr;
        }

        return static_cast<pointer>(mem::allocate(count * sizeof(T)));
    }

    static void deallocate(pointer ptr, const size_type count) noexcept
    {
        VX_ASSERT(ptr != nullptr);
        VX_ASSERT(count != 0 && count <= max_size());
        mem::deallocate(ptr, count * sizeof(T));
    }
};

template <typename T, typename U>
constexpr bool operator==(const default_allocator<T>&, const default_allocator<U>&) noexcept
{
    return true;
}

template <typename T, typename U>
constexpr bool operator!=(const default_allocator<T>&, const default_allocator<U>&) noexcept
{
    return false;
}

} // namespace mem
} // namespace vx
