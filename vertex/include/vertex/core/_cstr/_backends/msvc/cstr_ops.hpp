#pragma once

#include "vertex/config/types.hpp"
#include "vertex/config/warnings.hpp"
#include "vertex/core/_cstr/_backends/generic/cstr_ops.hpp"
#include "vertex/core/_cstr/_backends/msvc/intrinsics.hpp"

namespace vx {
namespace cstr {
namespace detail {

template <typename Base>
struct cstr_ops_msvc : public Base
{
    //=========================================================================
    // char
    //=========================================================================

#if defined(VX_DETAIL_CSTR_MSVC_STRCMP)
    static inline int compare(const char* a, const char* b) noexcept
    {
        return VX_DETAIL_CSTR_MSVC_STRCMP(a, b);
    }
#endif

#if defined(VX_DETAIL_CSTR_MSVC_STRNCMP)
    static inline int compare_n(const char* a, const char* b, const size_t n) noexcept
    {
        return VX_DETAIL_CSTR_MSVC_STRNCMP(a, b, n);
    }
#endif

#if defined(VX_DETAIL_CSTR_MSVC_STRCPY)
    static inline char* copy(char* dst, const char* src) noexcept
    {
        VX_WARNING_PUSH();
        VX_WARNING_DISABLE("-Wdeprecated-declarations", 4996);
        char* const out = VX_DETAIL_CSTR_MSVC_STRCPY(dst, src);
        VX_WARNING_POP();
        return out;
    }
#endif

#if defined(VX_DETAIL_CSTR_MSVC_STRLEN)
    static inline size_t length(const char* s) noexcept
    {
        return VX_DETAIL_CSTR_MSVC_STRLEN(s);
    }
#endif

#if defined(VX_DETAIL_CSTR_MSVC_STRCHR)
    static inline const char* find(const char* s, const char c) noexcept
    {
        return VX_DETAIL_CSTR_MSVC_STRCHR(s, c);
    }
#endif


    //=========================================================================
    // wchar_t
    //=========================================================================

#if defined(VX_DETAIL_CSTR_MSVC_WCSCMP)
    static inline int compare_wc(const wchar_t* a, const wchar_t* b) noexcept
    {
        return VX_DETAIL_CSTR_MSVC_WCSCMP(a, b);
    }
#endif

#if defined(VX_DETAIL_CSTR_MSVC_WCSNCMP)
    static inline int compare_n_wc(const wchar_t* a, const wchar_t* b, const size_t n) noexcept
    {
        return VX_DETAIL_CSTR_MSVC_WCSNCMP(a, b, n);
    }
#endif

#if defined(VX_DETAIL_CSTR_MSVC_WCSCPY)
    static inline wchar_t* copy_wc(wchar_t* dst, const wchar_t* src) noexcept
    {
        VX_WARNING_PUSH();
        VX_WARNING_DISABLE("-Wdeprecated-declarations", 4996);
        wchar_t* const out = VX_DETAIL_CSTR_MSVC_WCSCPY(dst, src);
        VX_WARNING_POP();
        return out;
    }
#endif

#if defined(VX_DETAIL_CSTR_MSVC_WMEMCPY)
    static inline wchar_t* copy_n_wc(wchar_t* dst, const wchar_t* src, const size_t n) noexcept
    {
        return VX_DETAIL_CSTR_MSVC_WMEMCPY(dst, src, n);
    }
#endif

#if defined(VX_DETAIL_CSTR_MSVC_WCSLEN)
    static inline size_t length_wc(const wchar_t* s) noexcept
    {
        return VX_DETAIL_CSTR_MSVC_WCSLEN(s);
    }
#endif

#if defined(VX_DETAIL_CSTR_MSVC_WCSCHR)
    static inline const wchar_t* find_wc(const wchar_t* s, const wchar_t c) noexcept
    {
        return VX_DETAIL_CSTR_MSVC_WCSCHR(s, c);
    }
#endif

#if defined(VX_DETAIL_CSTR_MSVC_WMEMCHR)
    static inline const wchar_t* find_n_wc(const wchar_t* s, const size_t n, const wchar_t c) noexcept
    {
        return VX_DETAIL_CSTR_MSVC_WMEMCHR(s, c, n);
    }
#endif

#if defined(VX_DETAIL_CSTR_MSVC_WMEMSET)
    static inline wchar_t* assign_n_wc(wchar_t* s, const size_t n, const wchar_t c) noexcept
    {
        return VX_DETAIL_CSTR_MSVC_WMEMSET(s, c, n);
    }
#endif
};

template <typename Base>
struct cstr_compiler_ops : public cstr_ops_msvc<Base>
{};

} // namespace detail
} // namespace cstr
} // namespace vx
