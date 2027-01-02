#pragma once

#include "vertex/base/error/assert.hpp"
#include "vertex/base/error/verify.hpp"
#include "vertex/base/memory.hpp"
#include "vertex/base/types.hpp"
#include "vertex/config/attributes.hpp"
#include "vertex/config/build.hpp"

// The one place where core depends on os. Nothing else in core may include an os header.
#include "vertex/os/heap.hpp"

namespace vx {
namespace mem {

//=========================================================================
// memory management
//=========================================================================

// Returns nullptr on failure.
VX_NO_DISCARD VX_ALLOCATOR inline void* allocate(const size_t bytes) noexcept
{
    return os::heap::allocate(bytes);
}

// bytes must equal the size passed to allocate
inline void deallocate(void* ptr, const size_t bytes) noexcept
{
    os::heap::deallocate(ptr, bytes);
}

// Resizes a block from allocate(). new_bytes must not be zero. Contents are moved
// bytewise. On failure returns nullptr and the old block is left untouched.
VX_NO_DISCARD inline void* reallocate(void* ptr, const size_t old_bytes, const size_t new_bytes) noexcept
{
    return os::heap::reallocate(ptr, old_bytes, new_bytes);
}

// for when the size is unknown
inline void deallocate_raw(void* ptr) noexcept
{
    os::heap::deallocate_raw(ptr);
}

//=========================================================================
// aligned (built on allocate / deallocate)
//=========================================================================

namespace detail {

#if (INTPTR_MAX == INT64_MAX)
constexpr size_t aligned_allocation_sentinel = 0xFAFAFAFAFAFAFAFAULL;
#else
constexpr size_t aligned_allocation_sentinel = 0xFAFAFAFAUL;
#endif

#if VX_DEBUG
constexpr size_t aligned_header_size = 2 * sizeof(uintptr_t);
#else
constexpr size_t aligned_header_size = sizeof(uintptr_t);
#endif

constexpr bool is_pow_2(const size_t x) noexcept
{
    return x != 0 && (x & (x - 1)) == 0;
}

constexpr size_t alignment_padding_size(const size_t alignment) noexcept
{
    return aligned_header_size + alignment - 1;
}

inline void adjust_aligned_pointer(void*& out_ptr, size_t& bytes, const size_t padding) noexcept
{
    bytes += padding;

    const uintptr_t* const ptr = static_cast<uintptr_t*>(out_ptr);
    const uintptr_t block_addr = *(ptr - 1);

#if VX_DEBUG

    // check sentinel
    const uintptr_t sentinel = *(ptr - 2);
    VX_ASSERT(sentinel == detail::aligned_allocation_sentinel);

#endif

    const uintptr_t back_shift = reinterpret_cast<uintptr_t>(ptr) - block_addr;
    VX_VERIFY(back_shift >= aligned_header_size && back_shift <= padding);
    out_ptr = reinterpret_cast<void*>(block_addr);
}

} // namespace detail

// Returns nullptr on failure.
VX_NO_DISCARD VX_ALLOCATOR inline void* allocate_aligned(const size_t bytes, const size_t alignment) noexcept
{
    VX_ASSERT(detail::is_pow_2(alignment));

    const size_t padding = detail::alignment_padding_size(alignment);
    const size_t block_size = bytes + padding;

    if VX_UNLIKELY (block_size < bytes) // overflow
    {
        return nullptr;
    }

    const uintptr_t block_ptr = reinterpret_cast<uintptr_t>(allocate(block_size));

    if VX_UNLIKELY (block_ptr == 0)
    {
        return nullptr;
    }

    void* const ptr = reinterpret_cast<void*>((block_ptr + padding) & ~(alignment - 1));
    *(static_cast<uintptr_t*>(ptr) - 1) = block_ptr;

#if VX_DEBUG
    *(static_cast<uintptr_t*>(ptr) - 2) = detail::aligned_allocation_sentinel;
#endif

    return ptr;
}

template <size_t alignment>
VX_NO_DISCARD VX_ALLOCATOR inline void* allocate_aligned(const size_t bytes) noexcept
{
    return allocate_aligned(bytes, alignment);
}

inline void deallocate_aligned(void* ptr, size_t bytes, size_t alignment) noexcept
{
    VX_ASSERT(detail::is_pow_2(alignment));

    if (ptr)
    {
        const size_t padding = detail::alignment_padding_size(alignment);
        detail::adjust_aligned_pointer(ptr, bytes, padding);
        deallocate(ptr, bytes);
    }
}

template <size_t alignment>
void deallocate_aligned(void* ptr, size_t bytes) noexcept
{
    deallocate_aligned(ptr, bytes, alignment);
}

} // namespace mem
} // namespace vx
