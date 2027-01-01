#pragma once

#include <cstring>

#include "vertex/core/memory/_backends/gcc/caps.hpp"

#if defined(VX_DETAIL_MEM_GCC_HAVE_MEMCPY)
    #define VX_DETAIL_MEM_GCC_MEMCPY(dst, src, bytes) __builtin_memcpy((dst), (src), (bytes))
#else
    #define VX_DETAIL_MEM_GCC_MEMCPY(dst, src, bytes) std::memcpy((dst), (src), (bytes))
#endif

#if defined(VX_DETAIL_MEM_GCC_HAVE_MEMMOVE)
    #define VX_DETAIL_MEM_GCC_MEMMOVE(dst, src, bytes) __builtin_memmove((dst), (src), (bytes))
#else
    #define VX_DETAIL_MEM_GCC_MEMMOVE(dst, src, bytes) std::memmove((dst), (src), (bytes))
#endif

#if defined(VX_DETAIL_MEM_GCC_HAVE_MEMSET)
    #define VX_DETAIL_MEM_GCC_MEMSET(dst, value, bytes) __builtin_memset((dst), (value), (bytes))
#else
    #define VX_DETAIL_MEM_GCC_MEMSET(dst, value, bytes) std::memset((dst), (value), (bytes))
#endif

#if defined(VX_DETAIL_MEM_GCC_HAVE_MEMCMP)
    #define VX_DETAIL_MEM_GCC_MEMCMP(a, b, bytes) __builtin_memcmp((a), (b), (bytes))
#else
    #define VX_DETAIL_MEM_GCC_MEMCMP(a, b, bytes) std::memcmp((a), (b), (bytes))
#endif

#if defined(VX_DETAIL_MEM_GCC_HAVE_MEMCHR)
    #define VX_DETAIL_MEM_GCC_MEMCHR(src, value, bytes) __builtin_memchr((src), (value), (bytes))
#else
    #define VX_DETAIL_MEM_GCC_MEMCHR(src, value, bytes) std::memchr((src), (value), (bytes))
#endif
