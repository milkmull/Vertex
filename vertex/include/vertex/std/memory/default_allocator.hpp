#pragma once

#include "vertex/config/attributes.hpp"
#include "vertex/config/os.hpp"
#include "vertex/base/error/assert.hpp"
#include "vertex/base/bit.hpp"
#include "vertex/base/memory.hpp"
#include "vertex/os/heap.hpp"
#include "vertex/std/memory/allocator_traits.hpp"
#include "vertex/base/type_traits.hpp"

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

        return static_cast<pointer>(os::heap::allocate(count * sizeof(T)));
    }

    // On failure returns nullptr and ptr stays valid. ptr may be null.
    VX_NO_DISCARD static pointer reallocate(pointer ptr, const size_type old_count, const size_type new_count) noexcept
    {
        VX_ASSERT(new_count != 0);

        if VX_UNLIKELY (new_count == 0 || new_count > max_size())
        {
            return nullptr;
        }

        return static_cast<pointer>(os::heap::reallocate(ptr, old_count * sizeof(T), new_count * sizeof(T)));
    }

    static void deallocate(pointer ptr, const size_type count) noexcept
    {
        VX_ASSERT(ptr != nullptr);
        VX_ASSERT(count != 0 && count <= max_size());
        os::heap::deallocate(ptr, count * sizeof(T));
    }
};

// Off on Windows: growing vx::string with realloc measured slower there than
// allocate, copy, free (MSVC, profile_string.cpp). It was not slower on Linux and
// gave smaller code. Other systems have not been measured, so re-run the
// profiles before relying on it. reallocate() itself works everywhere.
template <typename T>
struct allocator_can_reallocate<default_allocator<T>> :
#if defined(VX_OS_WINDOWS)
    traits::false_type
#else
    traits::true_type
#endif
{};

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
