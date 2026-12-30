#pragma once

#include <cwchar> // wint_t

#include "vertex/config/cxx_features.hpp"
#include "vertex/core/memory.hpp"
#include "vertex/core/string/_common/string_common.hpp"
#include "vertex/core/string/cstring.hpp"
#include "vertex/core/traits/string_traits.hpp"
#include "vertex/core/types.hpp"

namespace vx {
namespace str {
namespace detail {

template <typename C>
struct char_int_type;

// clang-format off
template <> struct char_int_type<char> { using type = int; };
template <> struct char_int_type<wchar_t> { using type = std::wint_t; };
#if VX_HAVE_STD_CHAR8_T
template <> struct char_int_type<char8_t> { using type = unsigned int; };
#endif
template <> struct char_int_type<char16_t> { using type = uint_least16_t; };
template <> struct char_int_type<char32_t> { using type = uint_least32_t; };
// clang-format on

} // namespace detail

template <typename C>
struct char_traits
{
    using char_type = C;
    using int_type = typename detail::char_int_type<C>::type;

    static constexpr void assign(C& lhs, const C& rhs) noexcept
    {
        lhs = rhs;
    }

    static constexpr C* assign(C* s, const size_type count, const C c) noexcept
    {
        return count ? (fill_n(s, count, c), s) : s;
    }

    static constexpr bool eq(const C a, const C b) noexcept
    {
        return a == b;
    }

    static constexpr bool lt(const C a, const C b) noexcept
    {
        return detail::char_ordinal<C>::get(a) < detail::char_ordinal<C>::get(b);
    }

    static constexpr C* copy(C* dst, const C* src, const size_type count) noexcept
    {
        return count ? (copy_n(dst, src, count), dst) : dst;
    }

    static constexpr C* move(C* dst, const C* src, const size_type count) noexcept
    {
        if (VX_IS_CONSTANT_EVALUATED())
        {
            bool backward = false;
            for (size_type i = 1; i < count; ++i)
            {
                backward = backward || (dst == src + i);
            }
            for (size_type i = 0; i < count; ++i)
            {
                const size_type j = backward ? count - 1 - i : i;
                dst[j] = src[j];
            }
        }
        else
        {
            mem::move(dst, src, count * sizeof(C));
        }
        return dst;
    }

    static constexpr int compare(const C* a, const C* b, const size_type count) noexcept
    {
        return str::compare(a, count, b, count);
    }

    static constexpr size_type length(const C* s) noexcept
    {
        return str::length(s);
    }

    static constexpr const C* find(const C* s, const size_type count, const C& c) noexcept
    {
        return count ? find_n(s, count, c) : nullptr;
    }

    static constexpr int_type to_int_type(const C c) noexcept
    {
        return static_cast<int_type>(detail::char_ordinal<C>::get(c));
    }

    static constexpr C to_char_type(const int_type i) noexcept
    {
        return static_cast<C>(i);
    }

    static constexpr bool eq_int_type(const int_type a, const int_type b) noexcept
    {
        return a == b;
    }

    static constexpr int_type eof() noexcept
    {
        return static_cast<int_type>(-1);
    }

    static constexpr int_type not_eof(const int_type i) noexcept
    {
        return i != eof() ? i : int_type(0);
    }
};

} // namespace str
} // namespace vx
