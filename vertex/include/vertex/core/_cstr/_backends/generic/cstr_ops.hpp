#pragma once

#include "vertex/config/cxx_features.hpp"
#include "vertex/config/feature_detection.hpp"
#include "vertex/config/types.hpp"

namespace vx {
namespace cstr {
namespace detail {

struct cstr_ops_generic
{
    //=========================================================================
    // compare
    //=========================================================================

private:

    template <typename char_t, typename key_t>
    static constexpr int compare_impl(const char_t* a, const char_t* b) noexcept
    {
        while ((*a != char_t()) && (*a == *b))
        {
            ++a;
            ++b;
        }

        const key_t x = static_cast<key_t>(*a);
        const key_t y = static_cast<key_t>(*b);
        return (x < y) ? -1 : (x > y) ? 1
                                      : 0;
    }

public:

    // char is compared as unsigned char to match strcmp
    static constexpr int compare(const char* a, const char* b) noexcept
    {
        return compare_impl<char, unsigned char>(a, b);
    }

    static constexpr int compare_wc(const wchar_t* a, const wchar_t* b) noexcept
    {
        return compare_impl<wchar_t, wchar_t>(a, b);
    }

#if VX_HAVE_STD_CHAR8_T
    static constexpr int compare_u8(const char8_t* a, const char8_t* b) noexcept
    {
        return compare_impl<char8_t, char8_t>(a, b);
    }
#endif

    static constexpr int compare_u16(const char16_t* a, const char16_t* b) noexcept
    {
        return compare_impl<char16_t, char16_t>(a, b);
    }

    static constexpr int compare_u32(const char32_t* a, const char32_t* b) noexcept
    {
        return compare_impl<char32_t, char32_t>(a, b);
    }

    //=========================================================================
    // compare_n
    //=========================================================================

private:

    template <typename char_t, typename key_t>
    static constexpr int compare_n_impl(const char_t* a, const char_t* b, size_t n) noexcept
    {
        for (; 0 < n; --n, ++a, ++b)
        {
            if (*a != *b)
            {
                return (static_cast<key_t>(*a) < static_cast<key_t>(*b)) ? -1 : 1;
            }
            if (*a == char_t())
            {
                break;
            }
        }
        return 0;
    }

public:

    static constexpr int compare_n(const char* a, const char* b, const size_t n) noexcept
    {
        return compare_n_impl<char, unsigned char>(a, b, n);
    }

    static constexpr int compare_n_wc(const wchar_t* a, const wchar_t* b, const size_t n) noexcept
    {
        return compare_n_impl<wchar_t, wchar_t>(a, b, n);
    }

#if VX_HAVE_STD_CHAR8_T
    static constexpr int compare_n_u8(const char8_t* a, const char8_t* b, const size_t n) noexcept
    {
        return compare_n_impl<char8_t, char8_t>(a, b, n);
    }
#endif

    static constexpr int compare_n_u16(const char16_t* a, const char16_t* b, const size_t n) noexcept
    {
        return compare_n_impl<char16_t, char16_t>(a, b, n);
    }

    static constexpr int compare_n_u32(const char32_t* a, const char32_t* b, const size_t n) noexcept
    {
        return compare_n_impl<char32_t, char32_t>(a, b, n);
    }

    //=========================================================================
    // copy
    //=========================================================================

private:

    template <typename char_t>
    static constexpr char_t* copy_impl(char_t* dst, const char_t* src) noexcept
    {
        char_t* out = dst;
        while ((*dst++ = *src++) != char_t()) {}
        return out;
    }

public:

    static constexpr char* copy(char* dst, const char* src) noexcept
    {
        return copy_impl(dst, src);
    }

    static constexpr wchar_t* copy_wc(wchar_t* dst, const wchar_t* src) noexcept
    {
        return copy_impl(dst, src);
    }

#if VX_HAVE_STD_CHAR8_T
    static constexpr char8_t* copy_u8(char8_t* dst, const char8_t* src) noexcept
    {
        return copy_impl(dst, src);
    }
#endif

    static constexpr char16_t* copy_u16(char16_t* dst, const char16_t* src) noexcept
    {
        return copy_impl(dst, src);
    }

    static constexpr char32_t* copy_u32(char32_t* dst, const char32_t* src) noexcept
    {
        return copy_impl(dst, src);
    }

    //=========================================================================
    // copy_n
    //=========================================================================

private:

    template <typename char_t>
    static constexpr char_t* copy_n_impl(char_t* dst, const char_t* src, const size_t n) noexcept
    {
        for (size_t i = 0; i != n; ++i)
        {
            dst[i] = src[i];
        }
        return dst;
    }

public:

    static constexpr char* copy_n(char* dst, const char* src, const size_t n) noexcept
    {
        return copy_n_impl(dst, src, n);
    }

    static constexpr wchar_t* copy_n_wc(wchar_t* dst, const wchar_t* src, const size_t n) noexcept
    {
        return copy_n_impl(dst, src, n);
    }

#if VX_HAVE_STD_CHAR8_T
    static constexpr char8_t* copy_n_u8(char8_t* dst, const char8_t* src, const size_t n) noexcept
    {
        return copy_n_impl(dst, src, n);
    }
#endif

    static constexpr char16_t* copy_n_u16(char16_t* dst, const char16_t* src, const size_t n) noexcept
    {
        return copy_n_impl(dst, src, n);
    }

    static constexpr char32_t* copy_n_u32(char32_t* dst, const char32_t* src, const size_t n) noexcept
    {
        return copy_n_impl(dst, src, n);
    }

    //=========================================================================
    // length
    //=========================================================================

private:

    template <typename char_t>
    static constexpr size_t length_impl(const char_t* s) noexcept
    {
        size_t count = 0;
        while (s[count] != char_t())
        {
            ++count;
        }
        return count;
    }

public:

    static constexpr size_t length(const char* s) noexcept
    {
        return length_impl(s);
    }

    static constexpr size_t length_wc(const wchar_t* s) noexcept
    {
        return length_impl(s);
    }

#if VX_HAVE_STD_CHAR8_T
    static constexpr size_t length_u8(const char8_t* s) noexcept
    {
        return length_impl(s);
    }
#endif

    static constexpr size_t length_u16(const char16_t* s) noexcept
    {
        return length_impl(s);
    }

    static constexpr size_t length_u32(const char32_t* s) noexcept
    {
        return length_impl(s);
    }

    //=========================================================================
    // assign (fills up to the existing terminator)
    //=========================================================================

private:

    template <typename char_t>
    static constexpr char_t* assign_impl(char_t* s, const char_t c) noexcept
    {
        for (char_t* it = s; *it != char_t(); ++it)
        {
            *it = c;
        }
        return s;
    }

public:

    static constexpr char* assign(char* s, const char c) noexcept
    {
        return assign_impl(s, c);
    }

    static constexpr wchar_t* assign_wc(wchar_t* s, const wchar_t c) noexcept
    {
        return assign_impl(s, c);
    }

#if VX_HAVE_STD_CHAR8_T
    static constexpr char8_t* assign_u8(char8_t* s, const char8_t c) noexcept
    {
        return assign_impl(s, c);
    }
#endif

    static constexpr char16_t* assign_u16(char16_t* s, const char16_t c) noexcept
    {
        return assign_impl(s, c);
    }

    static constexpr char32_t* assign_u32(char32_t* s, const char32_t c) noexcept
    {
        return assign_impl(s, c);
    }

    //=========================================================================
    // assign_n
    //=========================================================================

private:

    template <typename char_t>
    static constexpr char_t* assign_n_impl(char_t* s, size_t n, const char_t c) noexcept
    {
        for (char_t* it = s; 0 < n; --n, ++it)
        {
            *it = c;
        }
        return s;
    }

public:

    static constexpr char* assign_n(char* s, const size_t n, const char c) noexcept
    {
        return assign_n_impl(s, n, c);
    }

    static constexpr wchar_t* assign_n_wc(wchar_t* s, const size_t n, const wchar_t c) noexcept
    {
        return assign_n_impl(s, n, c);
    }

#if VX_HAVE_STD_CHAR8_T
    static constexpr char8_t* assign_n_u8(char8_t* s, const size_t n, const char8_t c) noexcept
    {
        return assign_n_impl(s, n, c);
    }
#endif

    static constexpr char16_t* assign_n_u16(char16_t* s, const size_t n, const char16_t c) noexcept
    {
        return assign_n_impl(s, n, c);
    }

    static constexpr char32_t* assign_n_u32(char32_t* s, const size_t n, const char32_t c) noexcept
    {
        return assign_n_impl(s, n, c);
    }

    //=========================================================================
    // find (first c in a terminated string; c == 0 finds the terminator)
    //=========================================================================

private:

    template <typename char_t>
    static constexpr const char_t* find_impl(const char_t* s, const char_t c) noexcept
    {
        for (;; ++s)
        {
            if (*s == c)
            {
                return s;
            }
            if (*s == char_t())
            {
                return nullptr;
            }
        }
    }

public:

    static constexpr const char* find(const char* s, const char c) noexcept
    {
        return find_impl(s, c);
    }

    static constexpr const wchar_t* find_wc(const wchar_t* s, const wchar_t c) noexcept
    {
        return find_impl(s, c);
    }

#if VX_HAVE_STD_CHAR8_T
    static constexpr const char8_t* find_u8(const char8_t* s, const char8_t c) noexcept
    {
        return find_impl(s, c);
    }
#endif

    static constexpr const char16_t* find_u16(const char16_t* s, const char16_t c) noexcept
    {
        return find_impl(s, c);
    }

    static constexpr const char32_t* find_u32(const char32_t* s, const char32_t c) noexcept
    {
        return find_impl(s, c);
    }

    //=========================================================================
    // find_n (searches n characters, does not stop at a terminator)
    //=========================================================================

private:

    template <typename char_t>
    static constexpr const char_t* find_n_impl(const char_t* s, size_t n, const char_t c) noexcept
    {
        for (; 0 < n; --n, ++s)
        {
            if (*s == c)
            {
                return s;
            }
        }
        return nullptr;
    }

public:

    static constexpr const char* find_n(const char* s, const size_t n, const char c) noexcept
    {
        return find_n_impl(s, n, c);
    }

    static constexpr const wchar_t* find_n_wc(const wchar_t* s, const size_t n, const wchar_t c) noexcept
    {
        return find_n_impl(s, n, c);
    }

#if VX_HAVE_STD_CHAR8_T
    static constexpr const char8_t* find_n_u8(const char8_t* s, const size_t n, const char8_t c) noexcept
    {
        return find_n_impl(s, n, c);
    }
#endif

    static constexpr const char16_t* find_n_u16(const char16_t* s, const size_t n, const char16_t c) noexcept
    {
        return find_n_impl(s, n, c);
    }

    static constexpr const char32_t* find_n_u32(const char32_t* s, const size_t n, const char32_t c) noexcept
    {
        return find_n_impl(s, n, c);
    }
};

} // namespace detail
} // namespace cstr
} // namespace vx
