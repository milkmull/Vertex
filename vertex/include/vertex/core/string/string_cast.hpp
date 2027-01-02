#pragma once

#include "vertex/base/error/error_code.hpp"
#include "vertex/base/error/expected.hpp"
#include "vertex/base/requires.hpp"
#include "vertex/base/string/_common/str_common.hpp"
#include "vertex/base/string/cstring.hpp"
#include "vertex/base/traits/is_character.hpp"
#include "vertex/base/types.hpp"
#include "vertex/core/string/_common/str_access.hpp"
#include "vertex/core/string/transcode.hpp"
#include "vertex/core/traits/string_traits.hpp"

namespace vx {
namespace str {

//==============================================================================
// string_cast_size
//==============================================================================
// Number of to_char_t units string_cast would write for a null-terminated
// source, NOT counting the terminator. Allocate this + 1 for the buffer forms.
//==============================================================================

template <typename to_char_t, typename from_char_t, VX_REQUIRES(traits::is_char<to_char_t>::value&& traits::is_char<from_char_t>::value)>
size_type string_cast_size(const from_char_t* src) noexcept
{
    return transcode_size<to_char_t>(src, length(src));
}

namespace ascii {

template <typename to_char_t, typename from_char_t, VX_REQUIRES(traits::is_char<to_char_t>::value&& traits::is_char<from_char_t>::value)>
size_type string_cast_size(const from_char_t* src) noexcept
{
    return transcode_size<to_char_t>(src, length(src));
}

} // namespace ascii

//==============================================================================
// string_cast: null-terminated source -> terminated buffer
//==============================================================================
// Always writes a terminator when dst_size > 0. At most dst_size - 1 units of
// converted text are written, and never a partial code point, so the output
// is always a well-formed terminated string (truncated if it didn't fit).
//==============================================================================

namespace detail {

template <typename to_char_t, typename from_char_t>
transcode_result<from_char_t, to_char_t> string_cast_to_buffer(
    const from_char_t* src,
    size_type size,
    to_char_t* dst,
    size_type dst_size,
    to_char_t replacement) noexcept
{
    if (dst_size == 0)
    {
        return { src, dst, false, 0 };
    }

    const transcode_result<from_char_t, to_char_t> r = transcode(src, size, dst, dst_size - 1, replacement);
    *r.dst_end = to_char_t(0);
    return r;
}

} // namespace detail

template <typename to_char_t, typename from_char_t, VX_REQUIRES(traits::is_char<to_char_t>::value&& traits::is_char<from_char_t>::value)>
transcode_result<from_char_t, to_char_t> string_cast(
    const from_char_t* src,
    to_char_t* dst,
    size_type dst_size,
    to_char_t replacement = to_char_t('?')) noexcept
{
    return detail::string_cast_to_buffer(src, length(src), dst, dst_size, replacement);
}

namespace ascii {

template <typename to_char_t, typename from_char_t, VX_REQUIRES(traits::is_char<to_char_t>::value&& traits::is_char<from_char_t>::value)>
transcode_result<from_char_t, to_char_t> string_cast(
    const from_char_t* src,
    to_char_t* dst,
    size_type dst_size) noexcept
{
    if (dst_size == 0)
    {
        return { src, dst, false, 0 };
    }

    const transcode_result<from_char_t, to_char_t> r =
        transcode(src, length(src), dst, dst_size - 1);

    *r.dst_end = to_char_t(0);
    return r;
}

} // namespace ascii

//==============================================================================
// String types
//==============================================================================
// Sources are any traits::is_string_like type and are converted over size()
// units, so embedded nulls are kept. Results are any
// traits::is_mutable_string_like type, chosen by the caller:
//     auto w = str::string_cast<wide_string_type>(source);
// They return expected<To, error>, which holds an error if resizing fails.
//==============================================================================

template <typename to_char_t, typename S, VX_REQUIRES(traits::is_char<to_char_t>::value&& traits::is_string_like<S>::value)>
transcode_result<typename S::value_type, to_char_t> string_cast(
    const S& src,
    to_char_t* dst,
    size_type dst_size,
    to_char_t replacement = to_char_t('?')) noexcept
{
    return detail::string_cast_to_buffer(src.data(), src.size(), dst, dst_size, replacement);
}

namespace detail {

template <typename To, typename from_char_t>
expected<To, error> string_cast_to(const from_char_t* src, size_type size, typename To::value_type replacement, size_type* replaced)
{
    using to_char_t = typename To::value_type;

    To result{};
    const size_type needed = transcode_size<to_char_t>(src, size);
    const error e = try_resize_for_overwrite(result, needed);
    if (e != err::none)
    {
        return make_unexpected(error(e));
    }

    const size_type count = transcode(src, size, mutable_data(result), needed, replacement).replaced;
    if (replaced)
    {
        *replaced = count;
    }

    return result;
}

} // namespace detail

template <typename To, typename S, VX_REQUIRES(traits::is_mutable_string_like<To>::value&& traits::is_string_like<S>::value)>
expected<To, error> string_cast(
    const S& src,
    typename To::value_type replacement = typename To::value_type('?'),
    size_type* replaced = nullptr)
{
    return detail::string_cast_to<To>(src.data(), src.size(), replacement, replaced);
}

template <typename To, typename from_char_t, VX_REQUIRES(traits::is_mutable_string_like<To>::value&& traits::is_char<from_char_t>::value)>
expected<To, error> string_cast(
    const from_char_t* src,
    typename To::value_type replacement = typename To::value_type('?'),
    size_type* replaced = nullptr)
{
    return detail::string_cast_to<To>(src, length(src), replacement, replaced);
}

} // namespace str
} // namespace vx
