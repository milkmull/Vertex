#pragma once

//==============================================================================
// vertex/core/string_cast.hpp
//==============================================================================
// Null-terminated string conversions between UTF encodings. A thin layer over
// the range/buffer primitives in transcode.hpp: it finds the source length,
// then converts, and (for the buffer forms) writes the terminator.
//
// No std types and no containers: everything works on raw pointers and sizes.
// Anything that returns or grows a string belongs in a higher-level module.
//
// Include chain: utf.hpp <- transcode.hpp <- string_cast.hpp
//==============================================================================

#include "vertex/core/requires.hpp"
#include "vertex/core/string/cstring.hpp"
#include "vertex/core/transcode.hpp"
#include "vertex/core/types.hpp"

namespace vx {
namespace str {

//==============================================================================
// string_cast_size
//==============================================================================
// Number of to_char_t units string_cast would write for a null-terminated
// source, NOT counting the terminator. Allocate this + 1 for the buffer forms.
//==============================================================================

/**
 * @brief Counts the units needed to convert a null-terminated string.
 *
 * @tparam to_char_t Destination character type.
 * @tparam from_char_t Source character type.
 * @param src Null-terminated input string. Must not be null.
 * @return Number of to_char_t units the conversion produces, excluding the terminator.
 */
template <typename to_char_t, typename from_char_t, VX_REQUIRES(traits::is_char<to_char_t>::value&& traits::is_char<from_char_t>::value)>
size_t string_cast_size(const from_char_t* src) noexcept
{
    return transcode_size<to_char_t>(src, length(src));
}

/**
 * @brief Counts the units needed to convert a null-terminated string, assuming it is pure ASCII.
 *
 * Precondition: every unit before the terminator is < 0x80. The result is
 * simply the string length. See transcode_size_assume_ascii.
 *
 * @tparam to_char_t Destination character type (unused, kept for symmetry).
 * @tparam from_char_t Source character type.
 * @param src Null-terminated input string. Must not be null.
 * @return The number of units before the terminator.
 */
template <typename to_char_t, typename from_char_t, VX_REQUIRES(traits::is_char<to_char_t>::value&& traits::is_char<from_char_t>::value)>
size_t string_cast_size_assume_ascii(const from_char_t* src) noexcept
{
    return transcode_size_assume_ascii<to_char_t>(src, length(src));
}

//==============================================================================
// string_cast: null-terminated source -> terminated buffer
//==============================================================================
// Always writes a terminator when dst_size > 0. At most dst_size - 1 units of
// converted text are written, and never a partial code point, so the output
// is always a well-formed terminated string (truncated if it didn't fit).
//==============================================================================

/**
 * @brief Converts a null-terminated string into a terminated buffer.
 *
 * Invalid sequences become one `replacement` unit. If the converted text plus
 * the terminator doesn't fit in dst_size units, the output is truncated at a
 * code point boundary and complete is false.
 *
 * In the result, src_end is the first unconsumed source unit, dst_end points
 * at the written terminator (one past the last converted unit), and complete
 * is true only if the whole source was consumed and terminated. With
 * dst_size == 0 nothing is written and complete is false.
 *
 * @param src Null-terminated input string. Must not be null.
 * @param dst Destination pointer (may be null if dst_size is 0).
 * @param dst_size Destination capacity in to_char_t units, including the terminator.
 * @param replacement Unit written for invalid sequences.
 */
template <typename to_char_t, typename from_char_t, VX_REQUIRES(traits::is_char<to_char_t>::value&& traits::is_char<from_char_t>::value)>
transcode_result<from_char_t, to_char_t> string_cast(
    const from_char_t* src,
    to_char_t* dst,
    size_t dst_size,
    to_char_t replacement = to_char_t('?')) noexcept
{
    if (dst_size == 0)
    {
        return { src, dst, false };
    }

    const transcode_result<from_char_t, to_char_t> r =
        transcode(src, length(src), dst, dst_size - 1, replacement);

    *r.dst_end = to_char_t(0);
    return r;
}

/**
 * @brief Converts a null-terminated string into a terminated buffer, assuming it is pure ASCII.
 *
 * Precondition: every unit before the terminator is < 0x80. Contract
 * violations are memory-safe, as in transcode_assume_ascii. Terminator and
 * truncation behavior match string_cast.
 *
 * @param src Null-terminated input string. Must not be null.
 * @param dst Destination pointer (may be null if dst_size is 0).
 * @param dst_size Destination capacity in to_char_t units, including the terminator.
 */
template <typename to_char_t, typename from_char_t, VX_REQUIRES(traits::is_char<to_char_t>::value&& traits::is_char<from_char_t>::value)>
transcode_result<from_char_t, to_char_t> string_cast_assume_ascii(
    const from_char_t* src,
    to_char_t* dst,
    size_t dst_size) noexcept
{
    if (dst_size == 0)
    {
        return { src, dst, false };
    }

    const transcode_result<from_char_t, to_char_t> r =
        transcode_assume_ascii(src, length(src), dst, dst_size - 1);

    *r.dst_end = to_char_t(0);
    return r;
}

} // namespace str
} // namespace vx
