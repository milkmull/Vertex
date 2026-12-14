
#pragma once

#include "vertex/config/attributes.hpp"
#include "vertex/config/feature_detection.hpp"
#include "vertex/config/types.hpp"
#include "vertex/core/_cstr/_common/cstr_ops.hpp"
#include "vertex/core/memory.hpp"

namespace vx {
namespace cstr {

//=========================================================================
// compare
//=========================================================================

constexpr int compare(const char* a, const char* b) noexcept
{
    if (VX_IS_CONSTANT_EVALUATED())
    {
        return detail::cstr_ops_generic::compare(a, b);
    }
    return detail::cstr_ops::compare(a, b);
}

constexpr int compare(const wchar_t* a, const wchar_t* b) noexcept
{
    if (VX_IS_CONSTANT_EVALUATED())
    {
        return detail::cstr_ops_generic::compare_wc(a, b);
    }
    return detail::cstr_ops::compare_wc(a, b);
}

#if VX_HAVE_STD_CHAR8_T
constexpr int compare(const char8_t* a, const char8_t* b) noexcept
{
    if (VX_IS_CONSTANT_EVALUATED())
    {
        return detail::cstr_ops_generic::compare_u8(a, b);
    }
    return detail::cstr_ops::compare_u8(a, b);
}
#endif

constexpr int compare(const char16_t* a, const char16_t* b) noexcept
{
    if (VX_IS_CONSTANT_EVALUATED())
    {
        return detail::cstr_ops_generic::compare_u16(a, b);
    }
    return detail::cstr_ops::compare_u16(a, b);
}

constexpr int compare(const char32_t* a, const char32_t* b) noexcept
{
    if (VX_IS_CONSTANT_EVALUATED())
    {
        return detail::cstr_ops_generic::compare_u32(a, b);
    }
    return detail::cstr_ops::compare_u32(a, b);
}

//=========================================================================
// compare_n
//=========================================================================

constexpr int compare_n(const char* a, const char* b, const size_t n) noexcept
{
    if (VX_IS_CONSTANT_EVALUATED())
    {
        return detail::cstr_ops_generic::compare_n(a, b, n);
    }
    return detail::cstr_ops::compare_n(a, b, n);
}

constexpr int compare_n(const wchar_t* a, const wchar_t* b, const size_t n) noexcept
{
    if (VX_IS_CONSTANT_EVALUATED())
    {
        return detail::cstr_ops_generic::compare_n_wc(a, b, n);
    }
    return detail::cstr_ops::compare_n_wc(a, b, n);
}

#if VX_HAVE_STD_CHAR8_T
constexpr int compare_n(const char8_t* a, const char8_t* b, const size_t n) noexcept
{
    if (VX_IS_CONSTANT_EVALUATED())
    {
        return detail::cstr_ops_generic::compare_n_u8(a, b, n);
    }
    return detail::cstr_ops::compare_n_u8(a, b, n);
}
#endif

constexpr int compare_n(const char16_t* a, const char16_t* b, const size_t n) noexcept
{
    if (VX_IS_CONSTANT_EVALUATED())
    {
        return detail::cstr_ops_generic::compare_n_u16(a, b, n);
    }
    return detail::cstr_ops::compare_n_u16(a, b, n);
}

constexpr int compare_n(const char32_t* a, const char32_t* b, const size_t n) noexcept
{
    if (VX_IS_CONSTANT_EVALUATED())
    {
        return detail::cstr_ops_generic::compare_n_u32(a, b, n);
    }
    return detail::cstr_ops::compare_n_u32(a, b, n);
}

//=========================================================================
// copy
//=========================================================================

constexpr char* copy(char* dst, const char* src) noexcept
{
    if (VX_IS_CONSTANT_EVALUATED())
    {
        return detail::cstr_ops_generic::copy(dst, src);
    }
    return detail::cstr_ops::copy(dst, src);
}

constexpr wchar_t* copy(wchar_t* dst, const wchar_t* src) noexcept
{
    if (VX_IS_CONSTANT_EVALUATED())
    {
        return detail::cstr_ops_generic::copy_wc(dst, src);
    }
    return detail::cstr_ops::copy_wc(dst, src);
}

#if VX_HAVE_STD_CHAR8_T
constexpr char8_t* copy(char8_t* dst, const char8_t* src) noexcept
{
    if (VX_IS_CONSTANT_EVALUATED())
    {
        return detail::cstr_ops_generic::copy_u8(dst, src);
    }
    return detail::cstr_ops::copy_u8(dst, src);
}
#endif

constexpr char16_t* copy(char16_t* dst, const char16_t* src) noexcept
{
    if (VX_IS_CONSTANT_EVALUATED())
    {
        return detail::cstr_ops_generic::copy_u16(dst, src);
    }
    return detail::cstr_ops::copy_u16(dst, src);
}

constexpr char32_t* copy(char32_t* dst, const char32_t* src) noexcept
{
    if (VX_IS_CONSTANT_EVALUATED())
    {
        return detail::cstr_ops_generic::copy_u32(dst, src);
    }
    return detail::cstr_ops::copy_u32(dst, src);
}

//=========================================================================
// copy_n
//=========================================================================

// Only wchar_t has a backend copy_n (wmemcpy). The other types have no string
// builtin, so the runtime path is a plain mem::copy of n * sizeof(char_t) bytes.

constexpr char* copy_n(char* dst, const char* src, const size_t n) noexcept
{
    if (VX_IS_CONSTANT_EVALUATED())
    {
        return detail::cstr_ops_generic::copy_n(dst, src, n);
    }
    return static_cast<char*>(mem::copy(dst, src, n));
}

constexpr wchar_t* copy_n(wchar_t* dst, const wchar_t* src, const size_t n) noexcept
{
    if (VX_IS_CONSTANT_EVALUATED())
    {
        return detail::cstr_ops_generic::copy_n_wc(dst, src, n);
    }
    return detail::cstr_ops::copy_n_wc(dst, src, n);
}

#if VX_HAVE_STD_CHAR8_T
constexpr char8_t* copy_n(char8_t* dst, const char8_t* src, const size_t n) noexcept
{
    if (VX_IS_CONSTANT_EVALUATED())
    {
        return detail::cstr_ops_generic::copy_n_u8(dst, src, n);
    }
    return static_cast<char8_t*>(mem::copy(dst, src, n * sizeof(char8_t)));
}
#endif

constexpr char16_t* copy_n(char16_t* dst, const char16_t* src, const size_t n) noexcept
{
    if (VX_IS_CONSTANT_EVALUATED())
    {
        return detail::cstr_ops_generic::copy_n_u16(dst, src, n);
    }
    return static_cast<char16_t*>(mem::copy(dst, src, n * sizeof(char16_t)));
}

constexpr char32_t* copy_n(char32_t* dst, const char32_t* src, const size_t n) noexcept
{
    if (VX_IS_CONSTANT_EVALUATED())
    {
        return detail::cstr_ops_generic::copy_n_u32(dst, src, n);
    }
    return static_cast<char32_t*>(mem::copy(dst, src, n * sizeof(char32_t)));
}

//=========================================================================
// length
//=========================================================================

constexpr size_t length(const char* s) noexcept
{
    if (VX_IS_CONSTANT_EVALUATED())
    {
        return detail::cstr_ops_generic::length(s);
    }
    return detail::cstr_ops::length(s);
}

constexpr size_t length(const wchar_t* s) noexcept
{
    if (VX_IS_CONSTANT_EVALUATED())
    {
        return detail::cstr_ops_generic::length_wc(s);
    }
    return detail::cstr_ops::length_wc(s);
}

#if VX_HAVE_STD_CHAR8_T
constexpr size_t length(const char8_t* s) noexcept
{
    if (VX_IS_CONSTANT_EVALUATED())
    {
        return detail::cstr_ops_generic::length_u8(s);
    }
    return detail::cstr_ops::length_u8(s);
}
#endif

constexpr size_t length(const char16_t* s) noexcept
{
    if (VX_IS_CONSTANT_EVALUATED())
    {
        return detail::cstr_ops_generic::length_u16(s);
    }
    return detail::cstr_ops::length_u16(s);
}

constexpr size_t length(const char32_t* s) noexcept
{
    if (VX_IS_CONSTANT_EVALUATED())
    {
        return detail::cstr_ops_generic::length_u32(s);
    }
    return detail::cstr_ops::length_u32(s);
}

//=========================================================================
// assign
//=========================================================================

constexpr char* assign(char* s, const char c) noexcept
{
    if (VX_IS_CONSTANT_EVALUATED())
    {
        return detail::cstr_ops_generic::assign(s, c);
    }
    return detail::cstr_ops::assign(s, c);
}

constexpr wchar_t* assign(wchar_t* s, const wchar_t c) noexcept
{
    if (VX_IS_CONSTANT_EVALUATED())
    {
        return detail::cstr_ops_generic::assign_wc(s, c);
    }
    return detail::cstr_ops::assign_wc(s, c);
}

#if VX_HAVE_STD_CHAR8_T
constexpr char8_t* assign(char8_t* s, const char8_t c) noexcept
{
    if (VX_IS_CONSTANT_EVALUATED())
    {
        return detail::cstr_ops_generic::assign_u8(s, c);
    }
    return detail::cstr_ops::assign_u8(s, c);
}
#endif

constexpr char16_t* assign(char16_t* s, const char16_t c) noexcept
{
    if (VX_IS_CONSTANT_EVALUATED())
    {
        return detail::cstr_ops_generic::assign_u16(s, c);
    }
    return detail::cstr_ops::assign_u16(s, c);
}

constexpr char32_t* assign(char32_t* s, const char32_t c) noexcept
{
    if (VX_IS_CONSTANT_EVALUATED())
    {
        return detail::cstr_ops_generic::assign_u32(s, c);
    }
    return detail::cstr_ops::assign_u32(s, c);
}

//=========================================================================
// assign_n
//=========================================================================

constexpr char* assign_n(char* s, const size_t n, const char c) noexcept
{
    if (VX_IS_CONSTANT_EVALUATED())
    {
        return detail::cstr_ops_generic::assign_n(s, n, c);
    }
    return static_cast<char*>(mem::set(s, static_cast<int>(c), n));
}

constexpr wchar_t* assign_n(wchar_t* s, const size_t n, const wchar_t c) noexcept
{
    if (VX_IS_CONSTANT_EVALUATED())
    {
        return detail::cstr_ops_generic::assign_n_wc(s, n, c);
    }
    return detail::cstr_ops::assign_n_wc(s, n, c);
}

#if VX_HAVE_STD_CHAR8_T
constexpr char8_t* assign_n(char8_t* s, const size_t n, const char8_t c) noexcept
{
    if (VX_IS_CONSTANT_EVALUATED())
    {
        return detail::cstr_ops_generic::assign_n_u8(s, n, c);
    }
    return static_cast<char8_t*>(mem::set(s, static_cast<int>(c), n));
}
#endif

constexpr char16_t* assign_n(char16_t* s, const size_t n, const char16_t c) noexcept
{
    if (VX_IS_CONSTANT_EVALUATED())
    {
        return detail::cstr_ops_generic::assign_n_u16(s, n, c);
    }
    return detail::cstr_ops::assign_n_u16(s, n, c);
}

constexpr char32_t* assign_n(char32_t* s, const size_t n, const char32_t c) noexcept
{
    if (VX_IS_CONSTANT_EVALUATED())
    {
        return detail::cstr_ops_generic::assign_n_u32(s, n, c);
    }
    return detail::cstr_ops::assign_n_u32(s, n, c);
}

//=========================================================================
// find
//=========================================================================

constexpr const char* find(const char* s, const char c) noexcept
{
    if (VX_IS_CONSTANT_EVALUATED())
    {
        return detail::cstr_ops_generic::find(s, c);
    }
    return detail::cstr_ops::find(s, c);
}

constexpr const wchar_t* find(const wchar_t* s, const wchar_t c) noexcept
{
    if (VX_IS_CONSTANT_EVALUATED())
    {
        return detail::cstr_ops_generic::find_wc(s, c);
    }
    return detail::cstr_ops::find_wc(s, c);
}

#if VX_HAVE_STD_CHAR8_T
constexpr const char8_t* find(const char8_t* s, const char8_t c) noexcept
{
    if (VX_IS_CONSTANT_EVALUATED())
    {
        return detail::cstr_ops_generic::find_u8(s, c);
    }
    return detail::cstr_ops::find_u8(s, c);
}
#endif

constexpr const char16_t* find(const char16_t* s, const char16_t c) noexcept
{
    if (VX_IS_CONSTANT_EVALUATED())
    {
        return detail::cstr_ops_generic::find_u16(s, c);
    }
    return detail::cstr_ops::find_u16(s, c);
}

constexpr const char32_t* find(const char32_t* s, const char32_t c) noexcept
{
    if (VX_IS_CONSTANT_EVALUATED())
    {
        return detail::cstr_ops_generic::find_u32(s, c);
    }
    return detail::cstr_ops::find_u32(s, c);
}

//=========================================================================
// find_n
//=========================================================================

constexpr const char* find_n(const char* s, const size_t n, const char c) noexcept
{
    if (VX_IS_CONSTANT_EVALUATED())
    {
        return detail::cstr_ops_generic::find_n(s, n, c);
    }
    return static_cast<const char*>(mem::find(s, static_cast<int>(c), n));
}

constexpr const wchar_t* find_n(const wchar_t* s, const size_t n, const wchar_t c) noexcept
{
    if (VX_IS_CONSTANT_EVALUATED())
    {
        return detail::cstr_ops_generic::find_n_wc(s, n, c);
    }
    return detail::cstr_ops::find_n_wc(s, n, c);
}

#if VX_HAVE_STD_CHAR8_T
constexpr const char8_t* find_n(const char8_t* s, const size_t n, const char8_t c) noexcept
{
    if (VX_IS_CONSTANT_EVALUATED())
    {
        return detail::cstr_ops_generic::find_n_u8(s, n, c);
    }
    return static_cast<const char8_t*>(mem::find(s, static_cast<int>(c), n));
}
#endif

constexpr const char16_t* find_n(const char16_t* s, const size_t n, const char16_t c) noexcept
{
    if (VX_IS_CONSTANT_EVALUATED())
    {
        return detail::cstr_ops_generic::find_n_u16(s, n, c);
    }
    return detail::cstr_ops::find_n_u16(s, n, c);
}

constexpr const char32_t* find_n(const char32_t* s, const size_t n, const char32_t c) noexcept
{
    if (VX_IS_CONSTANT_EVALUATED())
    {
        return detail::cstr_ops_generic::find_n_u32(s, n, c);
    }
    return detail::cstr_ops::find_n_u32(s, n, c);
}

} // namespace cstr
} // namespace vx
