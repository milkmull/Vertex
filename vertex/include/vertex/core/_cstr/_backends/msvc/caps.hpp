#pragma once

#include "vertex/config/feature_detection.hpp"

// strlen, wcslen, wmemchr are used by the MSVC STL on cl in C++17, so
// they are enabled by version. The rest are only used if VX_HAS_BUILTIN
// detects them.

// char8_t / char16_t / char32_t have no C library equivalents, so they always
// come from the generic backend.

#if defined(_MSC_VER) && _MSC_VER >= 1920 && defined(_MSVC_LANG) && _MSVC_LANG >= 201703L
    #define VX_DETAIL_CSTR_MSVC_STL_BUILTINS 1
#endif

#define VX_DETAIL_CSTR_MSVC_HAVE_STRCMP  1
#define VX_DETAIL_CSTR_MSVC_HAVE_STRNCMP 1
#define VX_DETAIL_CSTR_MSVC_HAVE_STRCPY  1
#define VX_DETAIL_CSTR_MSVC_HAVE_STRLEN  1
#define VX_DETAIL_CSTR_MSVC_HAVE_STRCHR  1
#define VX_DETAIL_CSTR_MSVC_HAVE_WCSCMP  1
#define VX_DETAIL_CSTR_MSVC_HAVE_WCSNCMP 1
#define VX_DETAIL_CSTR_MSVC_HAVE_WCSCPY  1
#define VX_DETAIL_CSTR_MSVC_HAVE_WMEMCPY 1
#define VX_DETAIL_CSTR_MSVC_HAVE_WCSLEN  1
#define VX_DETAIL_CSTR_MSVC_HAVE_WCSCHR  1
#define VX_DETAIL_CSTR_MSVC_HAVE_WMEMCHR 1
#define VX_DETAIL_CSTR_MSVC_HAVE_WMEMSET 1

#if VX_HAS_BUILTIN(__builtin_strcmp)
    #define VX_DETAIL_CSTR_MSVC_HAVE_BUILTIN_STRCMP 1
#endif

#if VX_HAS_BUILTIN(__builtin_strncmp)
    #define VX_DETAIL_CSTR_MSVC_HAVE_BUILTIN_STRNCMP 1
#endif

#if VX_HAS_BUILTIN(__builtin_strcpy)
    #define VX_DETAIL_CSTR_MSVC_HAVE_BUILTIN_STRCPY 1
#endif

#if defined(VX_DETAIL_CSTR_MSVC_STL_BUILTINS) || VX_HAS_BUILTIN(__builtin_strlen)
    #define VX_DETAIL_CSTR_MSVC_HAVE_BUILTIN_STRLEN 1
#endif

#if VX_HAS_BUILTIN(__builtin_strchr)
    #define VX_DETAIL_CSTR_MSVC_HAVE_BUILTIN_STRCHR 1
#endif

#if VX_HAS_BUILTIN(__builtin_wcscmp)
    #define VX_DETAIL_CSTR_MSVC_HAVE_BUILTIN_WCSCMP 1
#endif

#if VX_HAS_BUILTIN(__builtin_wcsncmp)
    #define VX_DETAIL_CSTR_MSVC_HAVE_BUILTIN_WCSNCMP 1
#endif

#if VX_HAS_BUILTIN(__builtin_wcscpy)
    #define VX_DETAIL_CSTR_MSVC_HAVE_BUILTIN_WCSCPY 1
#endif

#if VX_HAS_BUILTIN(__builtin_wmemcpy)
    #define VX_DETAIL_CSTR_MSVC_HAVE_BUILTIN_WMEMCPY 1
#endif

#if defined(VX_DETAIL_CSTR_MSVC_STL_BUILTINS) || VX_HAS_BUILTIN(__builtin_wcslen)
    #define VX_DETAIL_CSTR_MSVC_HAVE_BUILTIN_WCSLEN 1
#endif

#if VX_HAS_BUILTIN(__builtin_wcschr)
    #define VX_DETAIL_CSTR_MSVC_HAVE_BUILTIN_WCSCHR 1
#endif

#if defined(VX_DETAIL_CSTR_MSVC_STL_BUILTINS) || VX_HAS_BUILTIN(__builtin_wmemchr)
    #define VX_DETAIL_CSTR_MSVC_HAVE_BUILTIN_WMEMCHR 1
#endif

#if VX_HAS_BUILTIN(__builtin_wmemset)
    #define VX_DETAIL_CSTR_MSVC_HAVE_BUILTIN_WMEMSET 1
#endif
