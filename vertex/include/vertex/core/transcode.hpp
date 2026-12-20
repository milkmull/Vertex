#pragma once

//==============================================================================
// vertex/core/transcode.hpp
//==============================================================================
// Range and buffer primitives for converting between UTF encodings.
// Allocation-free: nothing here needs a string type. The string-returning
// layer lives in string_cast.hpp.
//
// Include chain: utf.hpp <- transcode.hpp <- string_cast.hpp
//==============================================================================

#include "vertex/core/assert.hpp"
#include "vertex/core/iterator.hpp"
#include "vertex/core/requires.hpp"
#include "vertex/core/traits/is_character_iterator.hpp"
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

/**
 * @brief Counts the units needed to convert an iterator range.
 *
 * This is the implementation; the pointer + size overload funnels here.
 * Requires a multipass (forward or better) iterator, since the range is
 * walked once here and again by the conversion.
 *
 * @tparam to_char_t Destination character type.
 * @tparam IT Input iterator type.
 * @param first Iterator to the beginning of the input range.
 * @param last Iterator to the end of the input range.
 * @return Number of to_char_t units the conversion produces, excluding any terminator.
 */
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

/**
 * @brief Counts the units needed to convert a range to another encoding.
 *
 * @tparam to_char_t Destination character type.
 * @tparam from_char_t Source character type.
 * @param src Pointer to the beginning of the input range (may be null if src_size is 0).
 * @param src_size Number of characters in the input range.
 * @return Number of to_char_t units the conversion produces, excluding any terminator.
 */
template <typename to_char_t, typename from_char_t, VX_REQUIRES(traits::is_char<to_char_t>::value&& traits::is_char<from_char_t>::value)>
size_t transcode_size(const from_char_t* src, size_t src_size) noexcept
{
    return transcode_size<to_char_t>(src, src + src_size);
}

/**
 * @brief Counts the units needed to convert an iterator range, assuming it is pure ASCII.
 *
 * This is the implementation; the pointer + size overload funnels here.
 * Precondition: every unit in the range is < 0x80. Conversion is then 1:1, so
 * the result is simply the range length. If the precondition is violated, the
 * result is still the range length and is consistent with
 * transcode_assume_ascii, but not with the general transcode.
 *
 * @tparam to_char_t Destination character type (unused, kept for symmetry).
 * @tparam IT Input iterator type.
 * @param first Iterator to the beginning of the input range.
 * @param last Iterator to the end of the input range.
 * @return The distance from first to last.
 */
template <typename to_char_t, typename IT, VX_REQUIRES(traits::is_char<to_char_t>::value&& traits::is_character_forward_iterator<IT>::value)>
constexpr size_t transcode_size_assume_ascii(IT first, IT last) noexcept
{
    VX_DETAIL_ASSERT_VALID_ITER_RANGE(first, last);

#if VX_DEBUG

    using utype = typename utf::utf_traits<traits::iter_value_t<IT>>::utype;
    for (IT it = first; it != last; ++it)
    {
        VX_ASSERT(is_ascii(static_cast<utype>(*it)));
    }

#endif // VX_DEBUG

    return static_cast<size_t>(vx::distance(first, last));
}

/**
 * @brief Counts the units needed to convert a range, assuming it is pure ASCII.
 *
 * Precondition: every unit in the range is < 0x80. See the iterator overload.
 *
 * @tparam to_char_t Destination character type (unused, kept for symmetry).
 * @tparam from_char_t Source character type.
 * @param src Pointer to the beginning of the input range (may be null if src_size is 0).
 * @param src_size Number of characters in the input range.
 * @return src_size.
 */
template <typename to_char_t, typename from_char_t, VX_REQUIRES(traits::is_char<to_char_t>::value&& traits::is_char<from_char_t>::value)>
constexpr size_t transcode_size_assume_ascii(const from_char_t* src, size_t src_size) noexcept
{
    return transcode_size_assume_ascii<to_char_t>(src, src + src_size);
}

//==============================================================================
// transcode_char
//==============================================================================
// Converts one encoded character (one code point). A different job from the
// range functions below, so it stays its own small primitive.
//==============================================================================

/**
 * @brief Converts a single encoded character from one encoding to another.
 *
 * Precondition: first != last. Writes between 1 and encoder::max_width()
 * units to out; the caller must guarantee that much space. An invalid or
 * truncated sequence writes one replacement unit and still consumes at least
 * one source unit, so loops calling this always make progress.
 *
 * @tparam to_char_t Destination character type.
 * @tparam from_char_t Source character type.
 * @param first Reference to the current input pointer. Advanced past the consumed units.
 * @param last Pointer past the end of the input range.
 * @param out Output pointer.
 * @param replacement Replacement unit for invalid sequences.
 * @return Pointer past the last written output unit.
 */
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

/**
 * @brief Converts a single ASCII character to another encoding.
 *
 * Precondition: first != last and *first < 0x80. Consumes exactly one source
 * unit and writes exactly one output unit, with no decode or validation.
 *
 * @tparam to_char_t Destination character type.
 * @tparam from_char_t Source character type.
 * @param first Reference to the current input pointer. Advanced by one.
 * @param out Output pointer; must have room for one unit.
 * @return out + 1.
 */
template <typename to_char_t, typename from_char_t, VX_REQUIRES(traits::is_char<to_char_t>::value&& traits::is_char<from_char_t>::value)>
to_char_t* transcode_char_assume_ascii(const from_char_t*& first, to_char_t* out) noexcept
{
    using utype = typename utf::utf_traits<from_char_t>::utype;
    VX_ASSERT(is_ascii(static_cast<utype>(*first)));

    // go through utype first so a signed char never sign-extends
    *out = static_cast<to_char_t>(static_cast<utype>(*first));
    ++first;
    return out + 1;
}

//==============================================================================
// transcode (core #1): bounded, contiguous
//==============================================================================
// Every higher-level form reduces to this (ptr + size in, ptr + capacity out).
// Never writes past dst_size and never writes a partial code point. Does not
// write a terminator; the caller owns that (size with transcode_size, allocate +1).
//==============================================================================

/**
 * @brief Result of a bounded conversion.
 */
template <typename from_char_t, typename to_char_t>
struct transcode_result
{
    const from_char_t* src_end; ///< First unconsumed source unit.
    to_char_t* dst_end;         ///< One past the last written output unit.
    bool complete;              ///< True if the whole source was consumed.

    explicit operator bool() const noexcept
    {
        return complete;
    }
};

/**
 * @brief Converts [src, src + src_size) into a buffer of dst_size units.
 *
 * Invalid sequences become one `replacement` unit. Stops early, with
 * complete == false, if the next code point's encoding doesn't fit.
 *
 * @param src Source pointer (may be null if src_size is 0).
 * @param src_size Number of source units.
 * @param dst Destination pointer (may be null if dst_size is 0).
 * @param dst_size Destination capacity in to_char_t units.
 * @param replacement Unit written for invalid sequences.
 */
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

    while (first != last)
    {
        const size_t remaining = static_cast<size_t>(out_end - out);

        if (remaining >= encoder::max_width())
        {
            // worst case fits: encode straight into dst
            utf::code_point c{};
            first = decoder::decode(first, last, c);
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
    }

    return { first, out, first == last };
}

/**
 * @brief Converts a range assuming it is pure ASCII (every unit < 0x80).
 *
 * Conversion is 1:1, so this is a straight widening/narrowing copy with no
 * decode, validation, or replacement. Writes min(src_size, dst_size) units.
 *
 * Contract violations are memory-safe: the copy is still bounded by dst_size,
 * and non-ASCII units are copied as their truncated value (wrong output, never
 * an overrun). The result matches transcode_size_assume_ascii. A debug build
 * asserts on violations.
 *
 * @param src Source pointer (may be null if src_size is 0).
 * @param src_size Number of source units.
 * @param dst Destination pointer (may be null if dst_size is 0).
 * @param dst_size Destination capacity in to_char_t units.
 */
template <typename to_char_t, typename from_char_t, VX_REQUIRES(traits::is_char<to_char_t>::value&& traits::is_char<from_char_t>::value)>
transcode_result<from_char_t, to_char_t> transcode_assume_ascii(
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
        VX_ASSERT(is_ascii(u));
        dst[i] = static_cast<to_char_t>(u);
    }

    return { src + n, dst + n, n == src_size };
}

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

/**
 * @brief Converts a character range from one encoding to another.
 *
 * @tparam to_char_t Destination character type.
 * @tparam IT1 Input iterator type.
 * @tparam IT2 Output iterator type.
 * @param first Iterator to the beginning of the input range.
 * @param last Iterator to the end of the input range.
 * @param out Output iterator to write converted characters.
 * @param replacement Replacement character to use for invalid sequences.
 * @return Output iterator after the last written character.
 */
template <typename to_char_t, typename IT1, typename IT2, VX_REQUIRES(traits::is_character_iterator<IT1>::value)>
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
