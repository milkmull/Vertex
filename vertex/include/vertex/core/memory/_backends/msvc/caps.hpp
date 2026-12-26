#pragma once

#include "vertex/config/feature_detection.hpp"

// Builtin detection for the MSVC-style backend.
//
// - clang / clang-cl / GCC: VX_HAS_BUILTIN (__has_builtin) is authoritative
//   for every function.
// - cl: has no usable __builtin_memcpy / __builtin_memmove, so those fall back
//   to the runtime functions in intrinsics.hpp (cl treats them as intrinsics
//   when optimizing). memcmp is additionally enabled by version, since the
//   MSVC STL uses __builtin_memcmp in C++17 mode.
//
// The runtime functions are always available, so every function has a fallback.

#if defined(_MSC_VER) && _MSC_VER >= 1920 && defined(_MSVC_LANG) && _MSVC_LANG >= 201703L
    #define VX_DETAIL_MEM_MSVC_STL_BUILTINS 1
#endif

#define VX_DETAIL_MEM_MSVC_HAVE_MEMCPY  1
#define VX_DETAIL_MEM_MSVC_HAVE_MEMMOVE 1
#define VX_DETAIL_MEM_MSVC_HAVE_MEMSET  1
#define VX_DETAIL_MEM_MSVC_HAVE_MEMCMP  1
#define VX_DETAIL_MEM_MSVC_HAVE_MEMCHR  1

#if VX_HAS_BUILTIN(__builtin_memcpy)
    #define VX_DETAIL_MEM_MSVC_HAVE_BUILTIN_MEMCPY 1
#endif

#if VX_HAS_BUILTIN(__builtin_memmove)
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
