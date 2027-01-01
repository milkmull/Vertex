#pragma once

#include "vertex/config/endian.hpp"
#include "vertex/core/bit.hpp"
#include "vertex/core/error/assert.hpp"
#include "vertex/core/iterator.hpp"
#include "vertex/core/memory.hpp"
#include "vertex/core/memory/to_address.hpp"
#include "vertex/core/requires.hpp"
#include "vertex/core/string/character.hpp"
#include "vertex/core/traits/is_character.hpp"
#include "vertex/core/traits/is_character_iterator.hpp"
#include "vertex/core/traits/iterator_traits.hpp"
#include "vertex/core/traits/remove_cv.hpp"
#include "vertex/core/types.hpp"
#include "vertex/core/utf.hpp"

namespace vx {
namespace str {

//==============================================================================
// ascii blocks
//==============================================================================
// Text is full of ascii runs, and ascii is the same in every encoding. These
// test and convert as many characters as fit into 8 bytes at once.
//==============================================================================

namespace detail {

template <typename C>
struct ascii_block
{
    using utype = typename utf::utf_traits<C>::utype;

    static constexpr size_t size = sizeof(uint64_t) / sizeof(C);

    // every bit that no ascii character has, for each character in the block
    static constexpr uint64_t mask =
        (static_cast<uint64_t>(-1) / static_cast<utype>(-1)) * static_cast<utype>(static_cast<utype>(-1) - 0x7F);

    static constexpr bool is_ascii(const C c) noexcept
    {
        return static_cast<utype>(c) < 0x80;
    }

    // Number of ascii characters before the first other one
    static size_t count(const C* src) noexcept
    {
        uint64_t block;
        mem::copy(&block, src, sizeof(block));
        block &= mask;

        if (block == 0)
        {
            return size;
        }

#if VX_ENDIAN_ORDER_NATIVE == VX_ENDIAN_ORDER_BIG
        return static_cast<size_t>(bit::countl_zero(block)) / (8 * sizeof(C));
#else
        return static_cast<size_t>(bit::countr_zero(block)) / (8 * sizeof(C));
#endif
    }

    // Converts the whole block. Only the ascii characters in it are meaningful.
    template <typename to_char_t>
    static void convert(const C* src, to_char_t* dst) noexcept
    {
        for (size_t i = 0; i < size; ++i)
        {
            dst[i] = static_cast<to_char_t>(static_cast<utype>(src[i]));
        }
    }
};

} // namespace detail

//==============================================================================
// transcode_size
//==============================================================================
// Number of to_char_t units transcode would write for the input range.
// Does not include a terminator. Invalid sequences count as one unit (the
// replacement), matching what the transcode functions emit.
//==============================================================================

namespace detail {

template <typename to_char_t, typename from_char_t>
size_t transcode_size_contiguous(const from_char_t* first, const from_char_t* const last) noexcept
{
    size_t total = 0;

    if constexpr (sizeof(from_char_t) == 4)
    {
        // One unit is one character, so this can be plain arithmetic without branches
        for (; first != last; ++first)
        {
            const utf::code_point c = static_cast<utf::code_point>(*first);

            size_t extra = 0;
            if constexpr (sizeof(to_char_t) == 1)
            {
                extra = static_cast<size_t>(c >= 0x80) + static_cast<size_t>(c >= 0x800) + static_cast<size_t>(c >= 0x10000);
            }
            else if constexpr (sizeof(to_char_t) == 2)
            {
                extra = static_cast<size_t>(c >= 0x10000);
            }

            total += 1 + (utf::is_valid_codepoint(c) ? extra : 0);
        }
    }
    else
    {
        using encoder = utf::utf_traits<to_char_t>;
        using decoder = utf::utf_traits<from_char_t>;
        using block = ascii_block<from_char_t>;

        while (first != last)
        {
            if (block::is_ascii(*first) && static_cast<size_t>(last - first) >= block::size)
            {
                const size_t n = block::count(first);
                first += n;
                total += n;
                continue;
            }

            utf::code_point c{};
            first = decoder::decode(first, last, c);
            total += c != utf::invalid_code_point ? encoder::width(c) : 1;
        }
    }

    return total;
}

} // namespace detail

template <typename to_char_t, typename IT, VX_REQUIRES(traits::is_char<to_char_t>::value&& traits::is_character_forward_iterator<IT>::value)>
size_t transcode_size(IT first, IT last) noexcept
{
    VX_DETAIL_ASSERT_VALID_ITER_RANGE(first, last);

    using from_char_t = typename traits::remove_cv<traits::iter_value_t<IT>>::type;

    if constexpr (traits::is_contiguous_iterator_of<IT, from_char_t>::value)
    {
        const from_char_t* const src = mem::to_address(first);
        return detail::transcode_size_contiguous<to_char_t>(src, src + vx::distance(first, last));
    }
    else
    {
        using encoder = utf::utf_traits<to_char_t>;
        using decoder = utf::utf_traits<from_char_t>;

        size_t total = 0;

        while (first != last)
        {
            utf::code_point c{};
            first = decoder::decode(first, last, c);
            total += c != utf::invalid_code_point ? encoder::width(c) : 1;
        }

        return total;
    }
}

template <typename to_char_t, typename from_char_t, VX_REQUIRES(traits::is_char<to_char_t>::value&& traits::is_char<from_char_t>::value)>
size_t transcode_size(const from_char_t* src, size_t src_size) noexcept
{
    return transcode_size<to_char_t>(src, src + src_size);
}

namespace ascii {

template <typename to_char_t, typename IT, VX_REQUIRES(traits::is_char<to_char_t>::value&& traits::is_character_forward_iterator<IT>::value)>
constexpr size_t transcode_size(IT first, IT last) noexcept
{
    VX_DETAIL_ASSERT_VALID_ITER_RANGE(first, last);

#if VX_DEBUG

    for (IT it = first; it != last; ++it)
    {
        VX_ASSERT(str::is_ascii(*it));
    }

#endif // VX_DEBUG

    return static_cast<size_t>(vx::distance(first, last));
}

template <typename to_char_t, typename from_char_t, VX_REQUIRES(traits::is_char<to_char_t>::value&& traits::is_char<from_char_t>::value)>
constexpr size_t transcode_size(const from_char_t* src, size_t src_size) noexcept
{
    return transcode_size<to_char_t>(src, src + src_size);
}

} // namespace ascii

//==============================================================================
// transcode_char
//==============================================================================
// Converts one encoded character (one code point). A different job from the
// range functions below, so it stays its own small primitive.
//==============================================================================

template <typename to_char_t, typename from_char_t, VX_REQUIRES(traits::is_char<to_char_t>::value&& traits::is_char<from_char_t>::value)>
to_char_t* transcode_char(
    const from_char_t*& first,
    const from_char_t* last,
    to_char_t* out,
    to_char_t replacement = to_char_t('?')) noexcept
{
    using encoder = utf::utf_traits<to_char_t>;
    using decoder = utf::utf_traits<from_char_t>;

    utf::code_point c{};
    first = decoder::decode(first, last, c);

    return encoder::encode(c, out, replacement);
}

namespace ascii {

template <typename to_char_t, typename from_char_t, VX_REQUIRES(traits::is_char<to_char_t>::value&& traits::is_char<from_char_t>::value)>
to_char_t* transcode_char(const from_char_t*& first, to_char_t* out) noexcept
{
    using utype = typename utf::utf_traits<from_char_t>::utype;
    VX_ASSERT(str::is_ascii(*first));

    // go through utype first so a signed char never sign-extends
    *out = static_cast<to_char_t>(static_cast<utype>(*first));
    ++first;
    return out + 1;
}

} // namespace ascii

//==============================================================================
// transcode (core #1): bounded, contiguous
//==============================================================================
// Every higher-level form reduces to this (ptr + size in, ptr + capacity out).
// Never writes past dst_size and never writes a partial code point. What is
// between dst_end and dst_size afterwards is unspecified. Does not write a
// terminator; the caller owns that (size with transcode_size, allocate +1).
//==============================================================================

template <typename from_char_t, typename to_char_t>
struct transcode_result
{
    const from_char_t* src_end; // First unconsumed source unit.
    to_char_t* dst_end;         // One past the last written output unit.
    bool complete;              // True if the whole source was consumed.
    size_t replaced;            // Invalid sequences that were written as the replacement.

    explicit operator bool() const noexcept
    {
        return complete;
    }
};

template <typename to_char_t, typename from_char_t, VX_REQUIRES(traits::is_char<to_char_t>::value&& traits::is_char<from_char_t>::value)>
transcode_result<from_char_t, to_char_t> transcode(
    const from_char_t* src,
    size_t src_size,
    to_char_t* dst,
    size_t dst_size,
    to_char_t replacement = to_char_t('?')) noexcept
{
    using encoder = utf::utf_traits<to_char_t>;
    using decoder = utf::utf_traits<from_char_t>;
    using block = detail::ascii_block<from_char_t>;

    const from_char_t* first = src;
    const from_char_t* const last = src + src_size;
    to_char_t* out = dst;
    to_char_t* const out_end = dst + dst_size;
    size_t replaced = 0;

    while (first != last)
    {
        const size_t remaining = static_cast<size_t>(out_end - out);

        if (block::is_ascii(*first) && static_cast<size_t>(last - first) >= block::size && remaining >= block::size)
        {
            // Converts all of it, and then keeps only what is ascii. This is a lot
            // faster for short runs than to copy exactly that many.
            block::convert(first, out);
            const size_t n = block::count(first);
            first += n;
            out += n;
            continue;
        }

        utf::code_point c{};
        const from_char_t* const next = decoder::decode(first, last, c);
        const bool valid = c != utf::invalid_code_point;

        // close to the end: never write a partial code point
        if (remaining < encoder::max_width() && remaining < (valid ? encoder::width(c) : 1))
        {
            break;
        }

        out = encoder::encode(c, out, replacement);
        first = next;
        replaced += !valid;
    }

    return { first, out, first == last, replaced };
}

namespace ascii {

template <typename to_char_t, typename from_char_t, VX_REQUIRES(traits::is_char<to_char_t>::value&& traits::is_char<from_char_t>::value)>
transcode_result<from_char_t, to_char_t> transcode(
    const from_char_t* src,
    size_t src_size,
    to_char_t* dst,
    size_t dst_size) noexcept
{
    using utype = typename utf::utf_traits<from_char_t>::utype;
    const size_t n = src_size < dst_size ? src_size : dst_size;

    for (size_t i = 0; i < n; ++i)
    {
        const utype u = static_cast<utype>(src[i]);
        VX_ASSERT(str::is_ascii(src[i]));
        dst[i] = static_cast<to_char_t>(u);
    }

    return { src + n, dst + n, n == src_size, 0 };
}

} // namespace ascii

//==============================================================================
// transcode (core #2): unbounded, iterator based
//==============================================================================
// Converts an entire [first, last) range, writing through an output iterator
// until the source is exhausted. No bound is placed on the output side - safe
// for a growing container via back_inserter, NOT safe for a fixed-capacity
// buffer. Use the bounded core above for a fixed-size destination.
//
// Nothing in this header returns a string, so there is no overload that
// could mistake a replacement character for an output iterator.
//==============================================================================

template <typename to_char_t, typename IT1, typename IT2, VX_REQUIRES(traits::is_char<to_char_t>::value&& traits::is_character_iterator<IT1>::value)>
IT2 transcode(IT1 first, IT1 last, IT2 out, to_char_t replacement = to_char_t('?'))
{
    VX_DETAIL_ASSERT_VALID_ITER_RANGE(first, last);

    using from_char_t = typename traits::remove_cv<traits::iter_value_t<IT1>>::type;
    using encoder = utf::utf_traits<to_char_t>;
    using decoder = utf::utf_traits<from_char_t>;

    if constexpr (traits::is_contiguous_iterator_of<IT1, from_char_t>::value && traits::is_contiguous_iterator_of<IT2, to_char_t>::value)
    {
        using block = detail::ascii_block<from_char_t>;

        const from_char_t* p = mem::to_address(first);
        const from_char_t* const end = p + vx::distance(first, last);
        const from_char_t* next_block = p; // no block before this is all ascii

        to_char_t* const begin = mem::to_address(out);
        to_char_t* dst = begin;

        while (p != end)
        {
            if (p >= next_block && static_cast<size_t>(end - p) >= block::size)
            {
                // The room behind out is unknown, so only write a block that is all ascii
                const size_t n = block::count(p);
                if (n == block::size)
                {
                    block::convert(p, dst);
                    p += n;
                    dst += n;
                    continue;
                }

                next_block = p + n + 1;
            }

            utf::code_point c{};
            p = decoder::decode(p, end, c);
            dst = encoder::encode(c, dst, replacement);
        }

        return out + static_cast<traits::iter_difference_t<IT2>>(dst - begin);
    }
    else
    {
        while (first != last)
        {
            utf::code_point c{};
            first = decoder::decode(first, last, c);
            out = encoder::encode(c, out, replacement);
        }

        return out;
    }
}

} // namespace str
} // namespace vx
