#pragma once

#include "vertex/config/attributes.hpp"
#include "vertex/config/cxx_features.hpp"
#include "vertex/config/feature_detection.hpp"
#include "vertex/core/memory.hpp"
#include "vertex/core/requires.hpp"
#include "vertex/core/string/_common/str_ops.hpp"
#include "vertex/core/string/_common/str_common.hpp"
#include "vertex/core/traits/is_character.hpp"
#include "vertex/core/traits/is_constant_evaluated.hpp"
#include "vertex/core/types.hpp"

namespace vx {
namespace str {

//=========================================================================
// compare
//=========================================================================

constexpr int compare(const char* a, const char* b) noexcept
{
    if (traits::is_constant_evaluated())
    {
        return detail::str_ops_generic::compare(a, b);
    }
    return detail::str_ops::compare(a, b);
}

constexpr int compare(const wchar_t* a, const wchar_t* b) noexcept
{
    if (traits::is_constant_evaluated())
    {
        return detail::str_ops_generic::compare_wc(a, b);
    }
    return detail::str_ops::compare_wc(a, b);
}

#if VX_HAVE_STD_CHAR8_T
constexpr int compare(const char8_t* a, const char8_t* b) noexcept
{
    if (traits::is_constant_evaluated())
    {
        return detail::str_ops_generic::compare_u8(a, b);
    }
    return detail::str_ops::compare_u8(a, b);
}
#endif

constexpr int compare(const char16_t* a, const char16_t* b) noexcept
{
    if (traits::is_constant_evaluated())
    {
        return detail::str_ops_generic::compare_u16(a, b);
    }
    return detail::str_ops::compare_u16(a, b);
}

constexpr int compare(const char32_t* a, const char32_t* b) noexcept
{
    if (traits::is_constant_evaluated())
    {
        return detail::str_ops_generic::compare_u32(a, b);
    }
    return detail::str_ops::compare_u32(a, b);
}

//=========================================================================
// compare_n
//=========================================================================

constexpr int compare_n(const char* a, const char* b, const size_type n) noexcept
{
    if (traits::is_constant_evaluated())
    {
        return detail::str_ops_generic::compare_n(a, b, n);
    }
    return detail::str_ops::compare_n(a, b, n);
}

constexpr int compare_n(const wchar_t* a, const wchar_t* b, const size_type n) noexcept
{
    if (traits::is_constant_evaluated())
    {
        return detail::str_ops_generic::compare_n_wc(a, b, n);
    }
    return detail::str_ops::compare_n_wc(a, b, n);
}

#if VX_HAVE_STD_CHAR8_T
constexpr int compare_n(const char8_t* a, const char8_t* b, const size_type n) noexcept
{
    if (traits::is_constant_evaluated())
    {
        return detail::str_ops_generic::compare_n_u8(a, b, n);
    }
    return detail::str_ops::compare_n_u8(a, b, n);
}
#endif

constexpr int compare_n(const char16_t* a, const char16_t* b, const size_type n) noexcept
{
    if (traits::is_constant_evaluated())
    {
        return detail::str_ops_generic::compare_n_u16(a, b, n);
    }
    return detail::str_ops::compare_n_u16(a, b, n);
}

constexpr int compare_n(const char32_t* a, const char32_t* b, const size_type n) noexcept
{
    if (traits::is_constant_evaluated())
    {
        return detail::str_ops_generic::compare_n_u32(a, b, n);
    }
    return detail::str_ops::compare_n_u32(a, b, n);
}

//=========================================================================
// copy_n
//=========================================================================

// Only wchar_t has a backend copy_n (wmemcpy). The other types have no string
// builtin, so the runtime path is a plain mem::copy of n * sizeof(char_t) bytes.

constexpr char* copy_n(char* dst, const char* src, const size_type n) noexcept
{
    if (traits::is_constant_evaluated())
    {
        return detail::str_ops_generic::copy_n(dst, src, n);
    }
    return static_cast<char*>(mem::copy(dst, src, n));
}

constexpr wchar_t* copy_n(wchar_t* dst, const wchar_t* src, const size_type n) noexcept
{
    if (traits::is_constant_evaluated())
    {
        return detail::str_ops_generic::copy_n_wc(dst, src, n);
    }
    return detail::str_ops::copy_n_wc(dst, src, n);
}

#if VX_HAVE_STD_CHAR8_T
constexpr char8_t* copy_n(char8_t* dst, const char8_t* src, const size_type n) noexcept
{
    if (traits::is_constant_evaluated())
    {
        return detail::str_ops_generic::copy_n_u8(dst, src, n);
    }
    return static_cast<char8_t*>(mem::copy(dst, src, n * sizeof(char8_t)));
}
#endif

constexpr char16_t* copy_n(char16_t* dst, const char16_t* src, const size_type n) noexcept
{
    if (traits::is_constant_evaluated())
    {
        return detail::str_ops_generic::copy_n_u16(dst, src, n);
    }
    return static_cast<char16_t*>(mem::copy(dst, src, n * sizeof(char16_t)));
}

constexpr char32_t* copy_n(char32_t* dst, const char32_t* src, const size_type n) noexcept
{
    if (traits::is_constant_evaluated())
    {
        return detail::str_ops_generic::copy_n_u32(dst, src, n);
    }
    return static_cast<char32_t*>(mem::copy(dst, src, n * sizeof(char32_t)));
}

//=========================================================================
// length
//=========================================================================

constexpr size_type length(const char* s) noexcept
{
    if (traits::is_constant_evaluated())
    {
        return detail::str_ops_generic::length(s);
    }
    return detail::str_ops::length(s);
}

constexpr size_type length(const wchar_t* s) noexcept
{
    if (traits::is_constant_evaluated())
    {
        return detail::str_ops_generic::length_wc(s);
    }
    return detail::str_ops::length_wc(s);
}

#if VX_HAVE_STD_CHAR8_T
constexpr size_type length(const char8_t* s) noexcept
{
    if (traits::is_constant_evaluated())
    {
        return detail::str_ops_generic::length_u8(s);
    }
    return detail::str_ops::length_u8(s);
}
#endif

constexpr size_type length(const char16_t* s) noexcept
{
    if (traits::is_constant_evaluated())
    {
        return detail::str_ops_generic::length_u16(s);
    }
    return detail::str_ops::length_u16(s);
}

constexpr size_type length(const char32_t* s) noexcept
{
    if (traits::is_constant_evaluated())
    {
        return detail::str_ops_generic::length_u32(s);
    }
    return detail::str_ops::length_u32(s);
}

//=========================================================================
// fill_n
//=========================================================================

constexpr char* fill_n(char* s, const size_type n, const char c) noexcept
{
    if (traits::is_constant_evaluated())
    {
        return detail::str_ops_generic::fill_n(s, n, c);
    }
    return static_cast<char*>(mem::set(s, static_cast<int>(c), n));
}

constexpr wchar_t* fill_n(wchar_t* s, const size_type n, const wchar_t c) noexcept
{
    if (traits::is_constant_evaluated())
    {
        return detail::str_ops_generic::fill_n_wc(s, n, c);
    }
    return detail::str_ops::fill_n_wc(s, n, c);
}

#if VX_HAVE_STD_CHAR8_T
constexpr char8_t* fill_n(char8_t* s, const size_type n, const char8_t c) noexcept
{
    if (traits::is_constant_evaluated())
    {
        return detail::str_ops_generic::fill_n_u8(s, n, c);
    }
    return static_cast<char8_t*>(mem::set(s, static_cast<int>(c), n));
}
#endif

constexpr char16_t* fill_n(char16_t* s, const size_type n, const char16_t c) noexcept
{
    if (traits::is_constant_evaluated())
    {
        return detail::str_ops_generic::fill_n_u16(s, n, c);
    }
    return detail::str_ops::fill_n_u16(s, n, c);
}

constexpr char32_t* fill_n(char32_t* s, const size_type n, const char32_t c) noexcept
{
    if (traits::is_constant_evaluated())
    {
        return detail::str_ops_generic::fill_n_u32(s, n, c);
    }
    return detail::str_ops::fill_n_u32(s, n, c);
}

//=========================================================================
// find
//=========================================================================

constexpr const char* find_char(const char* s, const char c) noexcept
{
    if (traits::is_constant_evaluated())
    {
        return detail::str_ops_generic::find(s, c);
    }
    return detail::str_ops::find(s, c);
}

constexpr const wchar_t* find_char(const wchar_t* s, const wchar_t c) noexcept
{
    if (traits::is_constant_evaluated())
    {
        return detail::str_ops_generic::find_wc(s, c);
    }
    return detail::str_ops::find_wc(s, c);
}

#if VX_HAVE_STD_CHAR8_T
constexpr const char8_t* find_char(const char8_t* s, const char8_t c) noexcept
{
    if (traits::is_constant_evaluated())
    {
        return detail::str_ops_generic::find_u8(s, c);
    }
    return detail::str_ops::find_u8(s, c);
}
#endif

constexpr const char16_t* find_char(const char16_t* s, const char16_t c) noexcept
{
    if (traits::is_constant_evaluated())
    {
        return detail::str_ops_generic::find_u16(s, c);
    }
    return detail::str_ops::find_u16(s, c);
}

constexpr const char32_t* find_char(const char32_t* s, const char32_t c) noexcept
{
    if (traits::is_constant_evaluated())
    {
        return detail::str_ops_generic::find_u32(s, c);
    }
    return detail::str_ops::find_u32(s, c);
}

//=========================================================================
// find_n
//=========================================================================

constexpr const char* find_n(const char* s, const size_type n, const char c) noexcept
{
    if (traits::is_constant_evaluated())
    {
        return detail::str_ops_generic::find_n(s, n, c);
    }
    return static_cast<const char*>(mem::find(s, static_cast<int>(c), n));
}

constexpr const wchar_t* find_n(const wchar_t* s, const size_type n, const wchar_t c) noexcept
{
    if (traits::is_constant_evaluated())
    {
        return detail::str_ops_generic::find_n_wc(s, n, c);
    }
    return detail::str_ops::find_n_wc(s, n, c);
}

#if VX_HAVE_STD_CHAR8_T
constexpr const char8_t* find_n(const char8_t* s, const size_type n, const char8_t c) noexcept
{
    if (traits::is_constant_evaluated())
    {
        return detail::str_ops_generic::find_n_u8(s, n, c);
    }
    return static_cast<const char8_t*>(mem::find(s, static_cast<int>(c), n));
}
#endif

constexpr const char16_t* find_n(const char16_t* s, const size_type n, const char16_t c) noexcept
{
    if (traits::is_constant_evaluated())
    {
        return detail::str_ops_generic::find_n_u16(s, n, c);
    }
    return detail::str_ops::find_n_u16(s, n, c);
}

constexpr const char32_t* find_n(const char32_t* s, const size_type n, const char32_t c) noexcept
{
    if (traits::is_constant_evaluated())
    {
        return detail::str_ops_generic::find_n_u32(s, n, c);
    }
    return detail::str_ops::find_n_u32(s, n, c);
}

} // namespace str
} // namespace vx
