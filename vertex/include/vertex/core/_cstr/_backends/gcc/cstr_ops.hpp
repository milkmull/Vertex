#pragma once

#include "vertex/config/types.hpp"
#include "vertex/core/_cstr/_backends/gcc/caps.hpp"
#include "vertex/core/_cstr/_backends/gcc/intrinsics.hpp"

namespace vx {
namespace cstr {
namespace detail {

template <typename Base>
struct cstr_ops_gcc : public Base
{
    //=========================================================================
    // char
    //=========================================================================

#if defined(VX_DETAIL_CSTR_GCC_STRCMP)
    static inline int compare(const char* a, const char* b) noexcept
    {
        return VX_DETAIL_CSTR_GCC_STRCMP(a, b);
    }
#endif

#if defined(VX_DETAIL_CSTR_GCC_STRNCMP)
    static inline int compare_n(const char* a, const char* b, const size_t n) noexcept
    {
        return VX_DETAIL_CSTR_GCC_STRNCMP(a, b, n);
    }
#endif

#if defined(VX_DETAIL_CSTR_GCC_STRCPY)
    static inline char* copy(char* dst, const char* src) noexcept
    {
        return VX_DETAIL_CSTR_GCC_STRCPY(dst, src);
    }
#endif

#if defined(VX_DETAIL_CSTR_GCC_STRLEN)
    static inline size_t length(const char* s) noexcept
    {
        return VX_DETAIL_CSTR_GCC_STRLEN(s);
    }
#endif

#if defined(VX_DETAIL_CSTR_GCC_STRCHR)
    static inline const char* find(const char* s, const char c) noexcept
    {
        return VX_DETAIL_CSTR_GCC_STRCHR(s, c);
    }
#endif

    //=========================================================================
    // wchar_t
    //=========================================================================

#if defined(VX_DETAIL_CSTR_GCC_WCSCMP)
    static inline int compare_wc(const wchar_t* a, const wchar_t* b) noexcept
    {
        return VX_DETAIL_CSTR_GCC_WCSCMP(a, b);
    }
#endif

#if defined(VX_DETAIL_CSTR_GCC_WCSNCMP)
    static inline int compare_n_wc(const wchar_t* a, const wchar_t* b, const size_t n) noexcept
    {
        return VX_DETAIL_CSTR_GCC_WCSNCMP(a, b, n);
    }
#endif

#if defined(VX_DETAIL_CSTR_GCC_WCSCPY)
    static inline wchar_t* copy_wc(wchar_t* dst, const wchar_t* src) noexcept
    {
        return VX_DETAIL_CSTR_GCC_WCSCPY(dst, src);
    }
#endif

#if defined(VX_DETAIL_CSTR_GCC_WMEMCPY)
    static inline wchar_t* copy_n_wc(wchar_t* dst, const wchar_t* src, const size_t n) noexcept
    {
        return VX_DETAIL_CSTR_GCC_WMEMCPY(dst, src, n);
    }
#endif

#if defined(VX_DETAIL_CSTR_GCC_WCSLEN)
    static inline size_t length_wc(const wchar_t* s) noexcept
    {
        return VX_DETAIL_CSTR_GCC_WCSLEN(s);
    }
#endif

#if defined(VX_DETAIL_CSTR_GCC_WCSCHR)
    static inline const wchar_t* find_wc(const wchar_t* s, const wchar_t c) noexcept
    {
        return VX_DETAIL_CSTR_GCC_WCSCHR(s, c);
    }
#endif

#if defined(VX_DETAIL_CSTR_GCC_WMEMCHR)
    static inline const wchar_t* find_n_wc(const wchar_t* s, const size_t n, const wchar_t c) noexcept
    {
        return VX_DETAIL_CSTR_GCC_WMEMCHR(s, c, n);
    }
#endif

#if defined(VX_DETAIL_CSTR_GCC_WMEMSET)
    static inline wchar_t* assign_n_wc(wchar_t* s, const size_t n, const wchar_t c) noexcept
    {
        return VX_DETAIL_CSTR_GCC_WMEMSET(s, c, n);
    }
#endif

    //=========================================================================
    // char8_t
    //=========================================================================

#if defined(VX_DETAIL_CSTR_GCC_U8STRCMP)
    static inline int compare_u8(const char8_t* a, const char8_t* b) noexcept
    {
        return VX_DETAIL_CSTR_GCC_U8STRCMP(a, b);
    }
#endif

#if defined(VX_DETAIL_CSTR_GCC_U8STRNCMP)
    static inline int compare_n_u8(const char8_t* a, const char8_t* b, const size_t n) noexcept
    {
        return VX_DETAIL_CSTR_GCC_U8STRNCMP(a, b, n);
    }
#endif

#if defined(VX_DETAIL_CSTR_GCC_U8STRCPY)
    static inline char8_t* copy_u8(char8_t* dst, const char8_t* src) noexcept
    {
        return VX_DETAIL_CSTR_GCC_U8STRCPY(dst, src);
    }
#endif

#if defined(VX_DETAIL_CSTR_GCC_U8STRLEN)
    static inline size_t length_u8(const char8_t* s) noexcept
    {
        return VX_DETAIL_CSTR_GCC_U8STRLEN(s);
    }
#endif
};

template <typename Base>
struct cstr_compiler_ops : public cstr_ops_gcc<Base>
{};

} // namespace detail
} // namespace cstr
} // namespace vx
