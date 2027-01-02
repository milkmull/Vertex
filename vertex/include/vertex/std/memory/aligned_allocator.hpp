#pragma once

#include "vertex/config/attributes.hpp"
#include "vertex/base/error/assert.hpp"
#include "vertex/base/bit.hpp"
#include "vertex/std/memory/default_allocator.hpp"
#include "vertex/base/memory.hpp"
#include "vertex/os/heap.hpp"
#include "vertex/base/type_traits.hpp"

namespace vx {
namespace mem {

template <typename T, size_t Alignment = alignof(T)>
class aligned_allocator
{
public:

    using value_type = T;
    using pointer = value_type*;
    using size_type = size_t;
    using difference_type = ptrdiff_t;

    using is_always_equal = traits::true_type;

    static constexpr size_t alignment = Alignment;

    static_assert(is_valid_alignment(alignment), "Alignment must be power of 2");
    static_assert(alignment >= alignof(T), "Alignment must be at least alignof(T)");

    // Rebinding keeps Alignment, so a rebind target U must satisfy
    // alignof(U) <= Alignment or the static_asserts above fire.
    template <typename U>
    struct rebind
    {
        using other = aligned_allocator<U, Alignment>;
    };

    aligned_allocator() noexcept = default;

    template <typename U>
    aligned_allocator(const aligned_allocator<U, Alignment>&) noexcept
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

        return static_cast<pointer>(os::heap::allocate_aligned<alignment>(count * sizeof(T)));
    }

    static void deallocate(pointer ptr, const size_type count) noexcept
    {
        VX_ASSERT(ptr != nullptr);
        VX_ASSERT(count != 0 && count <= max_size());
        os::heap::deallocate_aligned<alignment>(ptr, count * sizeof(T));
    }
};

template <typename T, typename U, size_t A>
constexpr bool operator==(const aligned_allocator<T, A>&, const aligned_allocator<U, A>&) noexcept
{
    return true;
}

template <typename T, typename U, size_t A>
constexpr bool operator!=(const aligned_allocator<T, A>&, const aligned_allocator<U, A>&) noexcept
{
    return false;
}

//=========================================================================
// alignment-based selection
//=========================================================================

namespace detail {

template <typename T, size_t Alignment>
struct select_allocator
{
    static_assert(is_valid_alignment(Alignment), "Alignment must be power of 2");
    static_assert(Alignment >= alignof(T), "Alignment must be at least alignof(T)");

    using type = typename traits::conditional<
        (Alignment <= max_align),
        default_allocator<T>,
        aligned_allocator<T, Alignment>>::type;
};

} // namespace detail

// "at least Alignment": malloc when it already satisfies it, header scheme otherwise
template <typename T, size_t Alignment>
using allocator_with_alignment = typename detail::select_allocator<T, Alignment>::type;

template <size_t Alignment = alignof(unsigned char)>
using byte_allocator = allocator_with_alignment<unsigned char, Alignment>;

} // namespace mem
} // namespace vx
