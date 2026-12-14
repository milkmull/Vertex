#pragma once

#include "vertex/config/cxx_features.hpp"
#include "vertex/config/feature_detection.hpp"

// char16_t / char32_t have no builtins, so compare_u16/u32, compare_n_u16/u32,
// copy_u16/u32, copy_n_u16/u32 and length_u16/u32 always come from the generic
// backend. copy_n for char (and char8_t) is intentionally absent too: it is a
// plain memcpy and belongs to the mem layer.

//=========================================================================
// char
//=========================================================================

#if VX_HAS_BUILTIN(__builtin_strcmp)
    #define VX_DETAIL_CSTR_GCC_HAVE_STRCMP 1
#endif

#if VX_HAS_BUILTIN(__builtin_strncmp)
    #define VX_DETAIL_CSTR_GCC_HAVE_STRNCMP 1
#endif

#if VX_HAS_BUILTIN(__builtin_strcpy)
    #define VX_DETAIL_CSTR_GCC_HAVE_STRCPY 1
#endif

#if VX_HAS_BUILTIN(__builtin_strlen)
    #define VX_DETAIL_CSTR_GCC_HAVE_STRLEN 1
#endif

#if VX_HAS_BUILTIN(__builtin_strchr)
    #define VX_DETAIL_CSTR_GCC_HAVE_STRCHR 1
#endif

//=========================================================================
// wchar_t
//=========================================================================

#if VX_HAS_BUILTIN(__builtin_wcscmp)
    #define VX_DETAIL_CSTR_GCC_HAVE_WCSCMP 1
#endif

#if VX_HAS_BUILTIN(__builtin_wcsncmp)
    #define VX_DETAIL_CSTR_GCC_HAVE_WCSNCMP 1
#endif

#if VX_HAS_BUILTIN(__builtin_wcscpy)
    #define VX_DETAIL_CSTR_GCC_HAVE_WCSCPY 1
#endif

#if VX_HAS_BUILTIN(__builtin_wmemcpy)
    #define VX_DETAIL_CSTR_GCC_HAVE_WMEMCPY 1
#endif

#if VX_HAS_BUILTIN(__builtin_wcslen)
    #define VX_DETAIL_CSTR_GCC_HAVE_WCSLEN 1
#endif

#if VX_HAS_BUILTIN(__builtin_wcschr)
    #define VX_DETAIL_CSTR_GCC_HAVE_WCSCHR 1
#endif

#if VX_HAS_BUILTIN(__builtin_wmemchr)
    #define VX_DETAIL_CSTR_GCC_HAVE_WMEMCHR 1
#endif

#if VX_HAS_BUILTIN(__builtin_wmemset)
    #define VX_DETAIL_CSTR_GCC_HAVE_WMEMSET 1
#endif

//=========================================================================
// char8_t
//=========================================================================

#if VX_HAVE_STD_CHAR8_T

    #if VX_HAS_BUILTIN(__builtin_u8strcmp)
        #define VX_DETAIL_CSTR_GCC_HAVE_U8STRCMP 1
    #endif

    #if VX_HAS_BUILTIN(__builtin_u8strncmp)
        #define VX_DETAIL_CSTR_GCC_HAVE_U8STRNCMP 1
    #endif

    #if VX_HAS_BUILTIN(__builtin_u8strcpy)
        #define VX_DETAIL_CSTR_GCC_HAVE_U8STRCPY 1
    #endif

    #if VX_HAS_BUILTIN(__builtin_u8strlen)
        #define VX_DETAIL_CSTR_GCC_HAVE_U8STRLEN 1
    #endif

#endif // VX_HAVE_STD_CHAR8_T
