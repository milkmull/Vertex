#pragma once

#include <cstring>
#include <cwchar>

#include "vertex/core/_cstr/_backends/msvc/caps.hpp"

#if defined(VX_DETAIL_CSTR_MSVC_HAVE_BUILTIN_STRCMP)
    #define VX_DETAIL_CSTR_MSVC_STRCMP(a, b) __builtin_strcmp((a), (b))
#elif defined(VX_DETAIL_CSTR_MSVC_HAVE_STRCMP)
    #define VX_DETAIL_CSTR_MSVC_STRCMP(a, b) ::strcmp((a), (b))
#endif

#if defined(VX_DETAIL_CSTR_MSVC_HAVE_BUILTIN_STRNCMP)
    #define VX_DETAIL_CSTR_MSVC_STRNCMP(a, b, n) __builtin_strncmp((a), (b), (n))
#elif defined(VX_DETAIL_CSTR_MSVC_HAVE_STRNCMP)
    #define VX_DETAIL_CSTR_MSVC_STRNCMP(a, b, n) ::strncmp((a), (b), (n))
#endif

#if defined(VX_DETAIL_CSTR_MSVC_HAVE_BUILTIN_STRCPY)
    #define VX_DETAIL_CSTR_MSVC_STRCPY(dst, src) __builtin_strcpy((dst), (src))
#elif defined(VX_DETAIL_CSTR_MSVC_HAVE_STRCPY)
    #define VX_DETAIL_CSTR_MSVC_STRCPY(dst, src) ::strcpy((dst), (src))
#endif

#if defined(VX_DETAIL_CSTR_MSVC_HAVE_BUILTIN_STRLEN)
    #define VX_DETAIL_CSTR_MSVC_STRLEN(s) __builtin_strlen((s))
#elif defined(VX_DETAIL_CSTR_MSVC_HAVE_STRLEN)
    #define VX_DETAIL_CSTR_MSVC_STRLEN(s) ::strlen((s))
#endif

#if defined(VX_DETAIL_CSTR_MSVC_HAVE_BUILTIN_STRCHR)
    #define VX_DETAIL_CSTR_MSVC_STRCHR(s, c) __builtin_strchr((s), (c))
#elif defined(VX_DETAIL_CSTR_MSVC_HAVE_STRCHR)
    #define VX_DETAIL_CSTR_MSVC_STRCHR(s, c) ::strchr((s), (c))
#endif

#if defined(VX_DETAIL_CSTR_MSVC_HAVE_BUILTIN_WCSCMP)
    #define VX_DETAIL_CSTR_MSVC_WCSCMP(a, b) __builtin_wcscmp((a), (b))
#elif defined(VX_DETAIL_CSTR_MSVC_HAVE_WCSCMP)
    #define VX_DETAIL_CSTR_MSVC_WCSCMP(a, b) ::wcscmp((a), (b))
#endif

#if defined(VX_DETAIL_CSTR_MSVC_HAVE_BUILTIN_WCSNCMP)
    #define VX_DETAIL_CSTR_MSVC_WCSNCMP(a, b, n) __builtin_wcsncmp((a), (b), (n))
#elif defined(VX_DETAIL_CSTR_MSVC_HAVE_WCSNCMP)
    #define VX_DETAIL_CSTR_MSVC_WCSNCMP(a, b, n) ::wcsncmp((a), (b), (n))
#endif

#if defined(VX_DETAIL_CSTR_MSVC_HAVE_BUILTIN_WCSCPY)
    #define VX_DETAIL_CSTR_MSVC_WCSCPY(dst, src) __builtin_wcscpy((dst), (src))
#elif defined(VX_DETAIL_CSTR_MSVC_HAVE_WCSCPY)
    #define VX_DETAIL_CSTR_MSVC_WCSCPY(dst, src) ::wcscpy((dst), (src))
#endif

#if defined(VX_DETAIL_CSTR_MSVC_HAVE_BUILTIN_WMEMCPY)
    #define VX_DETAIL_CSTR_MSVC_WMEMCPY(dst, src, n) __builtin_wmemcpy((dst), (src), (n))
#elif defined(VX_DETAIL_CSTR_MSVC_HAVE_WMEMCPY)
    #define VX_DETAIL_CSTR_MSVC_WMEMCPY(dst, src, n) ::wmemcpy((dst), (src), (n))
#endif

#if defined(VX_DETAIL_CSTR_MSVC_HAVE_BUILTIN_WCSLEN)
    #define VX_DETAIL_CSTR_MSVC_WCSLEN(s) __builtin_wcslen((s))
#elif defined(VX_DETAIL_CSTR_MSVC_HAVE_WCSLEN)
    #define VX_DETAIL_CSTR_MSVC_WCSLEN(s) ::wcslen((s))
#endif

#if defined(VX_DETAIL_CSTR_MSVC_HAVE_BUILTIN_WCSCHR)
    #define VX_DETAIL_CSTR_MSVC_WCSCHR(s, c) __builtin_wcschr((s), (c))
#elif defined(VX_DETAIL_CSTR_MSVC_HAVE_WCSCHR)
    #define VX_DETAIL_CSTR_MSVC_WCSCHR(s, c) ::wcschr((s), (c))
#endif

#if defined(VX_DETAIL_CSTR_MSVC_HAVE_BUILTIN_WMEMCHR)
    #define VX_DETAIL_CSTR_MSVC_WMEMCHR(s, c, n) __builtin_wmemchr((s), (c), (n))
#elif defined(VX_DETAIL_CSTR_MSVC_HAVE_WMEMCHR)
    #define VX_DETAIL_CSTR_MSVC_WMEMCHR(s, c, n) ::wmemchr((s), (c), (n))
#endif

#if defined(VX_DETAIL_CSTR_MSVC_HAVE_BUILTIN_WMEMSET)
    #define VX_DETAIL_CSTR_MSVC_WMEMSET(s, c, n) __builtin_wmemset((s), (c), (n))
#elif defined(VX_DETAIL_CSTR_MSVC_HAVE_WMEMSET)
    #define VX_DETAIL_CSTR_MSVC_WMEMSET(s, c, n) ::wmemset((s), (c), (n))
#endif
