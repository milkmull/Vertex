#pragma once

#include "vertex/base/error/assert.hpp"
#include "vertex/base/memory/_common/mem_ops.hpp"
#include "vertex/base/types.hpp"
#include "vertex/config/attributes.hpp"

// Raw memory functions. Allocation is in vertex/core/memory.hpp.

// Called with copy, move, set, compare or find at the start of each mem function, and
// with swap, reverse_bytes or rotate in memory/reorder.hpp.
// Lets tests check that an algorithm took its fast path. Does nothing by default.
#if !defined(VX_DETAIL_MEM_ON_CALL)
    #define VX_DETAIL_MEM_ON_CALL(op) static_cast<void>(0)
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
