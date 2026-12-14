#pragma once

#include "vertex/config/feature_detection.hpp"

// memcpy, memmove, memcmp are used by the MSVC STL on cl in C++17, so
// they are enabled by version. The rest are only used if VX_HAS_BUILTIN
// detects them.

#if defined(_MSC_VER) && _MSC_VER >= 1920 && defined(_MSVC_LANG) && _MSVC_LANG >= 201703L
    #define VX_DETAIL_MEM_MSVC_STL_BUILTINS 1
#endif

#define VX_DETAIL_MEM_MSVC_HAVE_MEMCPY  1
#define VX_DETAIL_MEM_MSVC_HAVE_MEMMOVE 1
#define VX_DETAIL_MEM_MSVC_HAVE_MEMSET  1
#define VX_DETAIL_MEM_MSVC_HAVE_MEMCMP  1
#define VX_DETAIL_MEM_MSVC_HAVE_MEMCHR  1

#if defined(VX_DETAIL_MEM_MSVC_STL_BUILTINS) || VX_HAS_BUILTIN(__builtin_memcpy)
    #define VX_DETAIL_MEM_MSVC_HAVE_BUILTIN_MEMCPY 1
#endif

#if defined(VX_DETAIL_MEM_MSVC_STL_BUILTINS) || VX_HAS_BUILTIN(__builtin_memmove)
    #define VX_DETAIL_MEM_MSVC_HAVE_BUILTIN_MEMMOVE 1
#endif

#if VX_HAS_BUILTIN(__builtin_memset)
    #define VX_DETAIL_MEM_MSVC_HAVE_BUILTIN_MEMSET 1
#endif

#if defined(VX_DETAIL_MEM_MSVC_STL_BUILTINS) || VX_HAS_BUILTIN(__builtin_memcmp)
    #define VX_DETAIL_MEM_MSVC_HAVE_BUILTIN_MEMCMP 1
#endif

#if VX_HAS_BUILTIN(__builtin_memchr)
    #define VX_DETAIL_MEM_MSVC_HAVE_BUILTIN_MEMCHR 1
#endif
