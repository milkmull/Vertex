#pragma once

#include <cstdlib>

#include "vertex/config/attributes.hpp"
#include "vertex/config/build.hpp"
#include "vertex/core/_mem/_common/mem_ops.hpp"
#include "vertex/core/limits.hpp"
#include "vertex/core/types.hpp"
#include "vertex/core/verify.hpp"

// Optional user header that declares the functions and defines the macros
#if defined(VX_MEM_USER_CONFIG)
    #include VX_MEM_USER_CONFIG
#endif

#if defined(VX_MEM_ALLOCATE) != defined(VX_MEM_DEALLOCATE)
    #error "Define both VX_MEM_ALLOCATE and VX_MEM_DEALLOCATE, or neither"
#endif

#if defined(VX_MEM_DEALLOCATE_SIZED) && !defined(VX_MEM_DEALLOCATE)
    #error "VX_MEM_DEALLOCATE_SIZED requires VX_MEM_ALLOCATE and VX_MEM_DEALLOCATE"
#endif

#if !defined(VX_MEM_ALLOCATE)
    #define VX_MEM_ALLOCATE(bytes) std::malloc(bytes)
    #define VX_MEM_DEALLOCATE(ptr) std::free(ptr)
#endif

#if !defined(VX_MEM_DEALLOCATE_SIZED)
    #define VX_MEM_DEALLOCATE_SIZED(ptr, bytes) (VX_UNUSED(bytes), VX_MEM_DEALLOCATE(ptr))
#endif

namespace vx {
namespace mem {

//=========================================================================
// max_align
//=========================================================================

enum : size_t
{
#if defined(__MINGW32__) && !defined(__MINGW64__)
    // Hardcoded: alignof(max_align_t) can differ between translation units
    // on 32-bit MinGW due to a compiler/header bug.
    max_align = 16,
#else
    max_align = alignof(max_align_t),
#endif
};

#if defined(__MINGW32__) && !defined(__MINGW64__)
static_assert(max_align % alignof(max_align_t) == 0,
    "hardcoded max_align must be a multiple of alignof(max_align_t)");
#endif

static_assert((max_align & (max_align - 1)) == 0, "max_align must be a power of two");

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
    return vx::numeric_limits<size_t>::max() / sizeof(T);
}

//=========================================================================
// memory management
//=========================================================================

VX_ALLOCATOR VX_NO_DISCARD inline void* allocate(const size_t bytes) noexcept
{
    return VX_MEM_ALLOCATE(bytes);
}

// bytes must equal the size passed to allocate
inline void deallocate(void* ptr, const size_t bytes) noexcept
{
    VX_MEM_DEALLOCATE_SIZED(ptr, bytes);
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

enum : size_t
{
#if (INTPTR_MAX == INT64_MAX)
    aligned_allocation_sentinel = 0xFAFAFAFAFAFAFAFAULL,
#else
    aligned_allocation_sentinel = 0xFAFAFAFAUL,
#endif

#if VX_DEBUG
    aligned_header_size = 2 * sizeof(uintptr_t)
#else
    aligned_header_size = sizeof(uintptr_t)
#endif
};

constexpr bool is_pow_2(const size_t x) noexcept
{
    return x != 0 && (x & (x - 1)) == 0;
}

constexpr size_t alignment_padding_size(const size_t alignment) noexcept
{
    return aligned_header_size + alignment - 1;
}

template <size_t alignment>
void adjust_aligned_pointer(void*& out_ptr, size_t& bytes) noexcept
{
    constexpr size_t padding = alignment_padding_size(alignment);
    bytes += padding;

    const uintptr_t* const ptr = static_cast<uintptr_t*>(out_ptr);
    const uintptr_t block_addr = *(ptr - 1);

#if VX_DEBUG

    // check sentinel
    const uintptr_t sentinel = *(ptr - 2);
    VX_ASSERT(sentinel == static_cast<uintptr_t>(aligned_allocation_sentinel));

#endif

    const uintptr_t back_shift = reinterpret_cast<uintptr_t>(ptr) - block_addr;
    VX_VERIFY(back_shift >= aligned_header_size && back_shift <= padding);
    out_ptr = reinterpret_cast<void*>(block_addr);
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

template <size_t alignment>
VX_ALLOCATOR VX_NO_DISCARD inline void* allocate_aligned(const size_t bytes) noexcept
{
    VX_ASSERT(detail::is_pow_2(alignment), "alignment must be power of 2");

    constexpr size_t padding = detail::alignment_padding_size(alignment);
    const size_t block_size = bytes + padding;
    if (block_size <= bytes)
    {
        return nullptr;
    }

    const uintptr_t block_ptr = reinterpret_cast<uintptr_t>(allocate(block_size));
    VX_VERIFY(block_ptr != 0);

    void* const ptr = reinterpret_cast<void*>((block_ptr + padding) & ~(alignment - 1));
    *(static_cast<uintptr_t*>(ptr) - 1) = block_ptr;

#if VX_DEBUG
    *(static_cast<uintptr_t*>(ptr) - 2) = detail::aligned_allocation_sentinel;
#endif

    return ptr;
}

VX_ALLOCATOR inline VX_NO_DISCARD void* allocate_aligned(const size_t bytes, const size_t alignment) noexcept
{
    VX_ASSERT(detail::is_pow_2(alignment));

    const size_t padding = detail::alignment_padding_size(alignment);
    const size_t block_size = bytes + padding;
    VX_VERIFY(block_size <= bytes);

    const uintptr_t block_ptr = reinterpret_cast<uintptr_t>(allocate(block_size));
    VX_VERIFY(block_ptr != 0);

    void* const ptr = reinterpret_cast<void*>((block_ptr + padding) & ~(alignment - 1));
    *(static_cast<uintptr_t*>(ptr) - 1) = block_ptr;

#if VX_DEBUG
    *(static_cast<uintptr_t*>(ptr) - 2) = detail::aligned_allocation_sentinel;
#endif

    return ptr;
}

inline void deallocate_aligned(void* ptr, const size_t bytes, const size_t alignment) noexcept
{
    VX_ASSERT(detail::is_pow_2(alignment));

    if (!ptr)
    {
        return;
    }

    const uintptr_t* const header = static_cast<uintptr_t*>(ptr);

#if VX_DEBUG
    VX_ASSERT(header[-2] == detail::aligned_allocation_sentinel);
#endif

    deallocate(reinterpret_cast<void*>(header[-1]), bytes + detail::alignment_padding_size(alignment));
}

template <size_t alignment>
void deallocate_aligned(void* ptr, size_t bytes) noexcept
{
    static_assert(detail::is_pow_2(alignment), "alignment must be power of 2");

    if (ptr)
    {
        detail::adjust_aligned_pointer<alignment>(ptr, bytes);
        deallocate(ptr, bytes);
    }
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

//=========================================================================
// copy / move / set / compare / find (compiler backend)
//=========================================================================

inline void* copy(void* dst, const void* src, const size_t bytes) noexcept
{
    return detail::mem_ops::copy(dst, src, bytes);
}

inline void* move(void* dst, const void* src, const size_t bytes) noexcept
{
    return detail::mem_ops::move(dst, src, bytes);
}

inline void* set(void* dst, const int value, const size_t bytes) noexcept
{
    return detail::mem_ops::set(dst, value, bytes);
}

inline int compare(const void* a, const void* b, const size_t bytes) noexcept
{
    return detail::mem_ops::compare(a, b, bytes);
}

inline const void* find(const void* src, const int value, const size_t bytes) noexcept
{
    return detail::mem_ops::find(src, value, bytes);
}

} // namespace mem
} // namespace vx
