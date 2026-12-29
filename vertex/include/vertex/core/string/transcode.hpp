#pragma once

#include "vertex/core/error/assert.hpp"
#include "vertex/core/iterator.hpp"
#include "vertex/core/requires.hpp"
#include "vertex/core/string/character.hpp"
#include "vertex/core/traits/is_character.hpp"
#include "vertex/core/traits/is_character_iterator.hpp"
#include "vertex/core/traits/iterator_traits.hpp"
#include "vertex/core/types.hpp"
#include "vertex/core/utf.hpp"

namespace vx {
namespace str {

//==============================================================================
// transcode_size
//==============================================================================
// Number of to_char_t units transcode would write for the input range.
// Does not include a terminator. Invalid sequences count as one unit (the
// replacement), matching what the transcode functions emit.
//==============================================================================

template <typename to_char_t, typename IT, VX_REQUIRES(traits::is_char<to_char_t>::value&& traits::is_character_forward_iterator<IT>::value)>
size_t transcode_size(IT first, IT last) noexcept
{
    VX_DETAIL_ASSERT_VALID_ITER_RANGE(first, last);

    using from_char_t = traits::iter_value_t<IT>;
    using encoder = utf::utf_traits<to_char_t>;
    using decoder = utf::utf_traits<from_char_t>;

    size_t total = 0;

    while (first != last)
    {
        utf::code_point c{};
        first = decoder::decode(first, last, c);
        total += utf::is_valid_codepoint(c) ? encoder::width(c) : 1;
    }

    return total;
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
// Never writes past dst_size and never writes a partial code point. Does not
// write a terminator; the caller owns that (size with transcode_size, allocate +1).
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

    const from_char_t* first = src;
    const from_char_t* const last = src + src_size;
    to_char_t* out = dst;
    to_char_t* const out_end = dst + dst_size;

    to_char_t scratch[encoder::max_width()];
    size_t replaced = 0;

    while (first != last)
    {
        const size_t remaining = static_cast<size_t>(out_end - out);

        if (remaining >= encoder::max_width())
        {
            // worst case fits: encode straight into dst
            utf::code_point c{};
            first = decoder::decode(first, last, c);
            replaced += !utf::is_valid_codepoint(c);
            out = encoder::encode(c, out, replacement);
            continue;
        }

        // tail: measure through scratch so a partial code point is never written
        const from_char_t* next = first;
        utf::code_point c{};
        next = decoder::decode(next, last, c);

        const size_t n = static_cast<size_t>(encoder::encode(c, scratch, replacement) - scratch);
        if (n > remaining)
        {
            break;
        }

        for (size_t i = 0; i < n; ++i)
        {
            out[i] = scratch[i];
        }

        out += n;
        first = next;
        replaced += !utf::is_valid_codepoint(c);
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

    using from_char_t = traits::iter_value_t<IT1>;
    using encoder = utf::utf_traits<to_char_t>;
    using decoder = utf::utf_traits<from_char_t>;

    while (first != last)
    {
        utf::code_point c{};
        first = decoder::decode(first, last, c);
        out = encoder::encode(c, out, replacement);
    }

    return out;
}

} // namespace str
} // namespace vx
