#pragma once

#include "vertex/base/types.hpp"

// There are two different sizes here, and they are not always equal:
//
//   VX_CPU_CACHE_LINE_SIZE     Size of one cache line. Align to this so that data starts
//                              on a line, or to keep data that is used together in as few
//                              lines as possible.
//
//   VX_CPU_FALSE_SHARING_SIZE  Distance that keeps data written by different threads from
//                              slowing each other down. Larger than a line on cpus that
//                              fetch lines in pairs.
//
// These are compile time values for the architecture, not measurements of the cpu the
// program runs on. Both can be overridden with a plain integer literal that is a power of
// two (they are used directly in alignas). Code that shares types with a different value
// has a different layout, so override them for the whole program.

//=============================================================================
// cache line size
//=============================================================================

#if defined(VX_CPU_CACHE_LINE_SIZE)
// user override
#elif defined(__s390__) || defined(__s390x__)
    #define VX_CPU_CACHE_LINE_SIZE 256
#elif defined(__powerpc64__) || defined(__ppc64__) || defined(__PPC64__)
    #define VX_CPU_CACHE_LINE_SIZE 128
#elif defined(__aarch64__) && defined(__APPLE__)
    #define VX_CPU_CACHE_LINE_SIZE 128
#else
    #define VX_CPU_CACHE_LINE_SIZE 64
#endif

//=============================================================================
// false sharing size
//=============================================================================

#if defined(VX_CPU_FALSE_SHARING_SIZE)
// user override
#elif VX_CPU_CACHE_LINE_SIZE < 128 && \
    (defined(__x86_64__) || defined(_M_X64) || defined(__aarch64__) || defined(_M_ARM64) || defined(_M_ARM64EC))
    // many of these cpus prefetch the neighboring line too
    #define VX_CPU_FALSE_SHARING_SIZE 128
#else
    #define VX_CPU_FALSE_SHARING_SIZE VX_CPU_CACHE_LINE_SIZE
#endif

//=============================================================================
// alignment
//=============================================================================

// struct VX_CPU_CACHE_ALIGNED name { ... };
#define VX_CPU_CACHE_ALIGNED alignas(VX_CPU_CACHE_LINE_SIZE)

// struct VX_CPU_FALSE_SHARING_ALIGNED name { ... };
#define VX_CPU_FALSE_SHARING_ALIGNED alignas(VX_CPU_FALSE_SHARING_SIZE)

namespace vx {
namespace cpu {

constexpr size_t cache_line_size = VX_CPU_CACHE_LINE_SIZE;
constexpr size_t false_sharing_size = VX_CPU_FALSE_SHARING_SIZE;

static_assert(cache_line_size >= 16 && (cache_line_size & (cache_line_size - 1)) == 0,
    "VX_CPU_CACHE_LINE_SIZE must be a power of two");
static_assert(false_sharing_size >= cache_line_size && (false_sharing_size & (false_sharing_size - 1)) == 0,
    "VX_CPU_FALSE_SHARING_SIZE must be a power of two and at least one cache line");

inline bool is_cache_aligned(const volatile void* ptr) noexcept
{
    return (reinterpret_cast<uintptr_t>(ptr) & (cache_line_size - 1)) == 0;
}

} // namespace cpu
} // namespace vx
