#pragma once

#include <cstdlib>

#include "vertex/config/attributes.hpp"
#include "vertex/config/build.hpp"
#include "vertex/core/error/assert.hpp"
#include "vertex/core/error/verify.hpp"
#include "vertex/core/memory/_common/mem_ops.hpp"
#include "vertex/core/types.hpp"

// Optional user header that declares the functions and defines the macros
#if defined(VX_MEM_USER_CONFIG)
    #include VX_MEM_USER_CONFIG
#endif

// Called with copy, move, set, compare or find at the start of each mem function, and
// with swap, reverse_bytes or rotate in memory/reorder.hpp.
// Lets tests check that an algorithm took its fast path. Does nothing by default.
#if !defined(VX_DETAIL_MEM_ON_CALL)
    #define VX_DETAIL_MEM_ON_CALL(op) static_cast<void>(0)
#endif

#if defined(VX_MEM_ALLOCATE) != defined(VX_MEM_DEALLOCATE)
    #error "Define both VX_MEM_ALLOCATE and VX_MEM_DEALLOCATE, or neither"
#endif

#if defined(VX_MEM_DEALLOCATE_SIZED) && !defined(VX_MEM_DEALLOCATE)
    #error "VX_MEM_DEALLOCATE_SIZED requires VX_MEM_ALLOCATE and VX_MEM_DEALLOCATE"
#endif

#if defined(VX_MEM_REALLOCATE) && !defined(VX_MEM_ALLOCATE)
    #error "VX_MEM_REALLOCATE requires VX_MEM_ALLOCATE and VX_MEM_DEALLOCATE"
#endif

#if !defined(VX_MEM_ALLOCATE)
    #define VX_MEM_ALLOCATE(bytes)        std::malloc(bytes)
    #define VX_MEM_DEALLOCATE(ptr)        std::free(ptr)
    #define VX_MEM_REALLOCATE(ptr, bytes) std::realloc(ptr, bytes)
#endif

#if !defined(VX_MEM_DEALLOCATE_SIZED)
    #define VX_MEM_DEALLOCATE_SIZED(ptr, bytes) (VX_UNUSED(bytes), VX_MEM_DEALLOCATE(ptr))
#endif

namespace vx {
namespace mem {

//=========================================================================
// max_align
//=========================================================================

#if defined(__MINGW32__) && !defined(__MINGW64__)
// Hardcoded: alignof(max_align_t) can differ between translation units
// on 32-bit MinGW due to a compiler/header bug.
constexpr size_t max_align = 16;
#else
constexpr size_t max_align = alignof(max_align_t);
#endif

#if defined(__MINGW32__) && !defined(__MINGW64__)
static_assert(max_align % alignof(max_align_t) == 0,
    "hardcoded max_align must be a multiple of alignof(max_align_t)");
#endif

template <typename T>
constexpr bool is_valid_alignment(const T alignment) noexcept
{
    return alignment > 0 && (alignment & (alignment - 1)) == 0;
}

static_assert(is_valid_alignment(max_align), "max_align must be a power of two");

//=========================================================================
// array
//=========================================================================

template <typename T, size_t N>
constexpr size_t array_size(const T (&)[N]) noexcept
{
    return N;
}

template <typename T, size_t N>
constexpr size_t literal_size(const T (&)[N]) noexcept
{
    static_assert(N > 0);
    return N - 1;
}

template <typename T>
constexpr size_t max_array_size() noexcept
{
    return static_cast<size_t>(-1) / sizeof(T);
}

//=========================================================================
// memory management
//=========================================================================

VX_NO_DISCARD VX_ALLOCATOR inline void* allocate(const size_t bytes) noexcept
{
    return VX_MEM_ALLOCATE(bytes);
}

// bytes must equal the size passed to allocate
inline void deallocate(void* ptr, const size_t bytes) noexcept
{
    VX_MEM_DEALLOCATE_SIZED(ptr, bytes);
}

// Resizes a block from allocate(). new_bytes must not be zero. Contents are moved
// bytewise. On failure returns nullptr and the old block is left untouched.
VX_NO_DISCARD inline void* reallocate(void* ptr, const size_t old_bytes, const size_t new_bytes) noexcept
{
#if defined(VX_MEM_REALLOCATE)
    VX_UNUSED(old_bytes);
    return VX_MEM_REALLOCATE(ptr, new_bytes);
#else
    // custom allocator without a reallocate hook
    void* const new_ptr = VX_MEM_ALLOCATE(new_bytes);

    if (new_ptr && ptr)
    {
        const size_t bytes = old_bytes < new_bytes ? old_bytes : new_bytes;

        if (bytes != 0)
        {
            detail::mem_ops::copy(new_ptr, ptr, bytes);
        }

        VX_MEM_DEALLOCATE_SIZED(ptr, old_bytes);
    }

    return new_ptr;
#endif
}

// for when the size is unknown
inline void deallocate_raw(void* ptr) noexcept
{
    VX_MEM_DEALLOCATE(ptr);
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

VX_NO_DISCARD VX_ALLOCATOR inline void* allocate_aligned(const size_t bytes, const size_t alignment) noexcept
{
    VX_ASSERT(detail::is_pow_2(alignment));

    const size_t padding = detail::alignment_padding_size(alignment);
    const size_t block_size = bytes + padding;
    VX_VERIFY(block_size > bytes);

    const uintptr_t block_ptr = reinterpret_cast<uintptr_t>(allocate(block_size));
    VX_VERIFY(block_ptr != 0);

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

//=========================================================================
// copy / move / set / compare / find (compiler backend)
//=========================================================================

inline void* copy(void* dst, const void* src, const size_t bytes) noexcept
{
    VX_DETAIL_MEM_ON_CALL(copy);

    // null pointers are only allowed here when there is nothing to do
    if (bytes == 0)
    {
        return dst;
    }

    VX_ASSERT(src != nullptr);
    VX_ASSERT(dst != nullptr);
    return detail::mem_ops::copy(dst, src, bytes);
}

inline void* move(void* dst, const void* src, const size_t bytes) noexcept
{
    VX_DETAIL_MEM_ON_CALL(move);

    // null pointers are only allowed here when there is nothing to do
    if (bytes == 0)
    {
        return dst;
    }

    VX_ASSERT(src != nullptr);
    VX_ASSERT(dst != nullptr);
    return detail::mem_ops::move(dst, src, bytes);
}

inline void* set(void* dst, const int value, const size_t bytes) noexcept
{
    VX_DETAIL_MEM_ON_CALL(set);

    // null pointers are only allowed here when there is nothing to do
    if (bytes == 0)
    {
        return dst;
    }

    VX_ASSERT(dst != nullptr);
    return detail::mem_ops::set(dst, value, bytes);
}

inline int compare(const void* a, const void* b, const size_t bytes) noexcept
{
    VX_DETAIL_MEM_ON_CALL(compare);

    VX_ASSERT(bytes == 0 || (a != nullptr && b != nullptr));
    return (bytes == 0) ? 0 : detail::mem_ops::compare(a, b, bytes);
}

inline const void* find(const void* src, const int value, const size_t bytes) noexcept
{
    VX_DETAIL_MEM_ON_CALL(find);

    VX_ASSERT(bytes == 0 || src != nullptr);
    return (bytes == 0) ? nullptr : detail::mem_ops::find(src, value, bytes);
}

} // namespace mem
} // namespace vx
