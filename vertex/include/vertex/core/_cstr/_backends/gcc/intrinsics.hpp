#pragma once

#include <cstring>
#include <cwchar>

#include "vertex/core/_cstr/_backends/gcc/caps.hpp"

//=========================================================================
// char
//=========================================================================

#if defined(VX_DETAIL_CSTR_GCC_HAVE_STRCMP)
    #define VX_DETAIL_CSTR_GCC_STRCMP(a, b) __builtin_strcmp((a), (b))
#else
    #define VX_DETAIL_CSTR_GCC_STRCMP(a, b) std::strcmp((a), (b))
#endif

#if defined(VX_DETAIL_CSTR_GCC_HAVE_STRNCMP)
    #define VX_DETAIL_CSTR_GCC_STRNCMP(a, b, n) __builtin_strncmp((a), (b), (n))
#else
    #define VX_DETAIL_CSTR_GCC_STRNCMP(a, b, n) std::strncmp((a), (b), (n))
#endif

#if defined(VX_DETAIL_CSTR_GCC_HAVE_STRCPY)
    #define VX_DETAIL_CSTR_GCC_STRCPY(dst, src) __builtin_strcpy((dst), (src))
#else
    #define VX_DETAIL_CSTR_GCC_STRCPY(dst, src) std::strcpy((dst), (src))
#endif

#if defined(VX_DETAIL_CSTR_GCC_HAVE_STRLEN)
    #define VX_DETAIL_CSTR_GCC_STRLEN(s) __builtin_strlen((s))
#else
    #define VX_DETAIL_CSTR_GCC_STRLEN(s) std::strlen((s))
#endif

#if defined(VX_DETAIL_CSTR_GCC_HAVE_STRCHR)
    #define VX_DETAIL_CSTR_GCC_STRCHR(s, c) __builtin_strchr((s), (c))
#else
    #define VX_DETAIL_CSTR_GCC_STRCHR(s, c) std::strchr((s), (c))
#endif

//=========================================================================
// wchar_t
//=========================================================================

#if defined(VX_DETAIL_CSTR_GCC_HAVE_WCSCMP)
    #define VX_DETAIL_CSTR_GCC_WCSCMP(a, b) __builtin_wcscmp((a), (b))
#else
    #define VX_DETAIL_CSTR_GCC_WCSCMP(a, b) std::wcscmp((a), (b))
#endif

#if defined(VX_DETAIL_CSTR_GCC_HAVE_WCSNCMP)
    #define VX_DETAIL_CSTR_GCC_WCSNCMP(a, b, n) __builtin_wcsncmp((a), (b), (n))
#else
    #define VX_DETAIL_CSTR_GCC_WCSNCMP(a, b, n) std::wcsncmp((a), (b), (n))
#endif

#if defined(VX_DETAIL_CSTR_GCC_HAVE_WCSCPY)
    #define VX_DETAIL_CSTR_GCC_WCSCPY(dst, src) __builtin_wcscpy((dst), (src))
#else
    #define VX_DETAIL_CSTR_GCC_WCSCPY(dst, src) std::wcscpy((dst), (src))
#endif

#if defined(VX_DETAIL_CSTR_GCC_HAVE_WCSLEN)
    #define VX_DETAIL_CSTR_GCC_WCSLEN(s) __builtin_wcslen((s))
#else
    #define VX_DETAIL_CSTR_GCC_WCSLEN(s) std::wcslen((s))
#endif

#if defined(VX_DETAIL_CSTR_GCC_HAVE_WCSCHR)
    #define VX_DETAIL_CSTR_GCC_WCSCHR(s, c) __builtin_wcschr((s), (c))
#else
    #define VX_DETAIL_CSTR_GCC_WCSCHR(s, c) std::wcschr((s), (c))
#endif

#if defined(VX_DETAIL_CSTR_GCC_HAVE_WMEMCPY)
    #define VX_DETAIL_CSTR_GCC_WMEMCPY(dst, src, n) __builtin_wmemcpy((dst), (src), (n))
#else
    #define VX_DETAIL_CSTR_GCC_WMEMCPY(dst, src, n) std::wmemcpy((dst), (src), (n))
#endif

#if defined(VX_DETAIL_CSTR_GCC_HAVE_WMEMCHR)
    #define VX_DETAIL_CSTR_GCC_WMEMCHR(s, c, n) __builtin_wmemchr((s), (c), (n))
#else
    #define VX_DETAIL_CSTR_GCC_WMEMCHR(s, c, n) std::wmemchr((s), (c), (n))
#endif

#if defined(VX_DETAIL_CSTR_GCC_HAVE_WMEMSET)
    #define VX_DETAIL_CSTR_GCC_WMEMSET(s, c, n) __builtin_wmemset((s), (c), (n))
#else
    #define VX_DETAIL_CSTR_GCC_WMEMSET(s, c, n) std::wmemset((s), (c), (n))
#endif

//=========================================================================
// char8_t (builtin only, no CRT fallback)
//=========================================================================

#if defined(VX_DETAIL_CSTR_GCC_HAVE_U8STRCMP)
    #define VX_DETAIL_CSTR_GCC_U8STRCMP(a, b) __builtin_u8strcmp((a), (b))
#endif

#if defined(VX_DETAIL_CSTR_GCC_HAVE_U8STRNCMP)
    #define VX_DETAIL_CSTR_GCC_U8STRNCMP(a, b, n) __builtin_u8strncmp((a), (b), (n))
#endif

#if defined(VX_DETAIL_CSTR_GCC_HAVE_U8STRCPY)
    #define VX_DETAIL_CSTR_GCC_U8STRCPY(dst, src) __builtin_u8strcpy((dst), (src))
#endif

#if defined(VX_DETAIL_CSTR_GCC_HAVE_U8STRLEN)
    #define VX_DETAIL_CSTR_GCC_U8STRLEN(s) __builtin_u8strlen((s))
#endif
