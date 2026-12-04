#pragma once

#include "vertex/config/types.hpp"

// Padding/alignment used to avoid false sharing between independently written
// objects (e.g. lock pool slots). Override with a plain integer literal that
// is a power of two; it is used directly in alignas().
#if defined(VX_CPU_CACHE_LINE_SIZE)
// user override
#elif defined(__s390__) || defined(__s390x__)
    #define VX_CPU_CACHE_LINE_SIZE 256
#elif defined(__powerpc__) || defined(__ppc__) || defined(__PPC__)
    #define VX_CPU_CACHE_LINE_SIZE 128
#elif defined(__aarch64__) && defined(__APPLE__)
    #define VX_CPU_CACHE_LINE_SIZE 128
#elif defined(__x86_64__) || defined(_M_X64)
    // Adjacent-line prefetching makes 128 the safer destructive-interference size.
    #define VX_CPU_CACHE_LINE_SIZE 128
#else
    #define VX_CPU_CACHE_LINE_SIZE 64
#endif

namespace vx {
namespace cpu {

enum : size_t
{
    cache_line_size = VX_CPU_CACHE_LINE_SIZE
};

static_assert(cache_line_size >= 16 && (cache_line_size & (cache_line_size - 1)) == 0,
    "VX_CPU_CACHE_LINE_SIZE must be a power of two");

} // namespace cpu
} // namespace vx
