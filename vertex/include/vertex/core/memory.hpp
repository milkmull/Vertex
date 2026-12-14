#pragma once

#include <cstdlib>
#include <cstring>

#include "vertex/config/attributes.hpp"
#include "vertex/config/feature_detection.hpp"
#include "vertex/config/types.hpp"
#include "vertex/core/_mem/_common/mem_ops.hpp"
#include "vertex/core/limits.hpp"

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
    return std::malloc(bytes);
}

inline void deallocate_raw(void* ptr) noexcept
{
    std::free(ptr);
}

inline void deallocate(void* ptr, const size_t) noexcept
{
    std::free(ptr);
}

inline VX_NO_DISCARD void* reallocate(void* ptr, const size_t bytes) noexcept
{
    return std::realloc(ptr, bytes);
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
