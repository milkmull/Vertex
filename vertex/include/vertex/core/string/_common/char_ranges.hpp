#pragma once

#include "vertex/core/memory.hpp"
#include "vertex/core/string/cstring.hpp"
#include "vertex/core/traits/is_constant_evaluated.hpp"

// Ranged copy, move and fill used by the string types. Unlike the functions in
// cstring.hpp these accept a count of zero with null pointers, treat nulls as
// ordinary characters, and work in constant evaluation.

namespace vx {
namespace str {
namespace detail {

// The ranges must not overlap.
template <typename C>
constexpr C* copy_chars(C* dst, const C* src, const size_type count) noexcept
{
    if (traits::is_constant_evaluated())
    {
        str::copy_n(dst, src, count);
    }
    else
    {
        mem::copy(dst, src, count * sizeof(C));
    }
    return dst;
}

// The ranges may overlap.
template <typename C>
constexpr C* move_chars(C* dst, const C* src, const size_type count) noexcept
{
    if (traits::is_constant_evaluated())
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

// dst must be a valid pointer, even for a count of zero with wide characters.
template <typename C>
constexpr C* fill_chars(C* dst, const size_type count, const C c) noexcept
{
    str::fill_n(dst, count, c);
    return dst;
}

} // namespace detail
} // namespace str
} // namespace vx
