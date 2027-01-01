#pragma once

#include <cstring>

#include "vertex/core/memory/_backends/msvc/caps.hpp"

#if defined(VX_DETAIL_MEM_MSVC_HAVE_BUILTIN_MEMCPY)
    #define VX_DETAIL_MEM_MSVC_MEMCPY(dst, src, bytes) __builtin_memcpy((dst), (src), (bytes))
#elif defined(VX_DETAIL_MEM_MSVC_HAVE_MEMCPY)
    #define VX_DETAIL_MEM_MSVC_MEMCPY(dst, src, bytes) ::memcpy((dst), (src), (bytes))
#endif

#if defined(VX_DETAIL_MEM_MSVC_HAVE_BUILTIN_MEMMOVE)
    #define VX_DETAIL_MEM_MSVC_MEMMOVE(dst, src, bytes) __builtin_memmove((dst), (src), (bytes))
#elif defined(VX_DETAIL_MEM_MSVC_HAVE_MEMMOVE)
    #define VX_DETAIL_MEM_MSVC_MEMMOVE(dst, src, bytes) ::memmove((dst), (src), (bytes))
#endif

#if defined(VX_DETAIL_MEM_MSVC_HAVE_BUILTIN_MEMSET)
    #define VX_DETAIL_MEM_MSVC_MEMSET(dst, value, bytes) __builtin_memset((dst), (value), (bytes))
#elif defined(VX_DETAIL_MEM_MSVC_HAVE_MEMSET)
    #define VX_DETAIL_MEM_MSVC_MEMSET(dst, value, bytes) ::memset((dst), (value), (bytes))
#endif

#if defined(VX_DETAIL_MEM_MSVC_HAVE_BUILTIN_MEMCMP)
    #define VX_DETAIL_MEM_MSVC_MEMCMP(a, b, bytes) __builtin_memcmp((a), (b), (bytes))
#elif defined(VX_DETAIL_MEM_MSVC_HAVE_MEMCMP)
    #define VX_DETAIL_MEM_MSVC_MEMCMP(a, b, bytes) ::memcmp((a), (b), (bytes))
#endif

#if defined(VX_DETAIL_MEM_MSVC_HAVE_BUILTIN_MEMCHR)
    #define VX_DETAIL_MEM_MSVC_MEMCHR(src, value, bytes) __builtin_memchr((src), (value), (bytes))
#elif defined(VX_DETAIL_MEM_MSVC_HAVE_MEMCHR)
    #define VX_DETAIL_MEM_MSVC_MEMCHR(src, value, bytes) ::memchr((src), (value), (bytes))
#endif
