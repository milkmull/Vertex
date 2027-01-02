#pragma once

//==============================================================================
// vx::fmt: reads values out of text, the reverse of format.hpp
//==============================================================================
//
//     int x = 0;
//     string_view name;
//     fmt::scan_string("width = 42", "{} = {}", name, x);
//
// Never allocates and never throws. A scanned string is a view into the input,
// so the input has to outlive it. A value that fails to scan keeps what it had,
// the ones before it are already written.
//
//
// SCAN STRING
//
// The same syntax as a format string: {}, {0}, {:spec}, {0:spec}, and "{{" and
// "}}" for a brace.
//
// Whitespace matches any amount of whitespace, including none. All other text has
// to match exactly. Input that is left over at the end is not an error, compare
// count with the size of the input to find out.
//
//
// SCAN SPECIFICATION
//
//     [fill][alignment][width][type]
//
//   neither alignment nor width
//       Skips whitespace, except for characters, and reads as much as belongs to
//       the value.
//
//   width
//       The field is exactly that many characters. What the value doesn't use has
//       to be fill, on the side given by the alignment. Without an alignment it
//       is the one that format uses: left for text, right for numbers.
//
//   alignment without width
//       Any amount of fill, on that side of the value:
//           <   after it
//           >   before it
//           ^   the same amount on both sides
//
// With a width, ^ expects an odd fill character on the right, as format does. A
// fill that could be a part of the value, like 0 for numbers, is read as fill.
//
//
// TYPES
//
//     string views   s c ?
//     characters     c ? and integer
//     bool           s and integer
//     integers       d o x X b B c
//     floats         f F e E g G a A
//     pointers       p
//
// The first one is the default, except for floats, where it is g. Upper and lower
// case mean the same. Anything else is scan_error::invalid_format.
//
//   string views   s reads up to the next whitespace. c reads the whole field as
//                  it is, and needs a width.
//
//   integers       A sign is accepted, a minus only for signed types. x and b
//                  accept the prefix 0x or 0b. c reads one character and gives
//                  its value, which is never negative.
//
//   characters     As an integer, both the signed and the unsigned value of the
//                  character are accepted.
//
//   bool           s is "true" or "false", in any case. An integer is true if it
//                  isn't 0. Without a type, either works.
//
//   floats         Also "inf", "infinity" and "nan". f takes no exponent, e needs
//                  one. a is hexadecimal, and accepts a 0x prefix.
//
//   pointers       Needs the 0x prefix, and accepts no sign.
//
//   ?              Needs VX_FORMAT_ESCAPED_SUPPORT. Text in quotes, with the
//                  escapes that format writes. A character gets decoded. A string
//                  view is what is between the quotes, with the escapes still in
//                  it. They are checked though, so unescaping it can't fail.
//
//
// ERRORS
//
// On an error, count is how far the input was read.
//
//     end_of_input           the input ended too early
//     invalid_format         malformed scan string or specification, or a type
//                            that the argument doesn't support
//     invalid_argument       there is no argument with that index
//     index_mode_mismatch    "{}" and "{0}" in the same scan string
//     invalid_scanned_field  the input is not what the scan string asks for
//     result_out_of_range    a number that doesn't fit into the type
//
//
// CUSTOM TYPES
//
//     template <typename C>
//     struct vx::fmt::scanner<my_type, C> : vx::fmt::basic_scanner<my_type, C>
//     {
//         scan_error scan_field(basic_scan_context<C>& ctx, my_type& value) const noexcept
//         {
//             return ctx.scan_field(*this, value, alignment::right);
//         }
//
//         scan_error scan(basic_scan_context<C>& ctx, my_type& value) const noexcept;
//     };
//
// basic_scanner has a parse() for the specification above. ctx.scan_field takes
// care of fill, alignment and width, and calls scan() for the value itself, which
// only sees the field. scan() reads from ctx.in() and has to consume() what it
// used.
//==============================================================================

#include "vertex/base/float/float_traits.hpp"
#include "vertex/core/format/_common/format_scan_common.hpp"
#include "vertex/core/string_convert/from_string.hpp"

namespace vx {
namespace fmt {

//==============================================================================
// result types
//==============================================================================

enum class scan_error
{
    none,
    end_of_input,
    invalid_format,
    invalid_argument,
    index_mode_mismatch,
    invalid_scanned_field,
    result_out_of_range
};

struct scan_result
{
    size_t count;
    scan_error err;
};

//==============================================================================
// scanner
//==============================================================================

// Specialize this for your own types, see above.
template <typename T, typename C, typename Enable = void>
struct scanner
{
    static constexpr bool s_not_scannable = true;
};

// Base for a scanner that uses the standard specification.
template <typename T, typename C>
struct basic_scanner : basic_scan_spec<C>
{
    constexpr bool parse(const basic_parse_context<C>& ctx) noexcept
    {
        return ctx.parse_basic_spec(*this);
    }
};

namespace detail {

template <typename S, typename = void>
struct has_scanner : traits::true_type
{};

template <typename S>
struct has_scanner<S, traits::void_t<decltype(S::s_not_scannable)>> : traits::false_type
{};

struct scan_access;

} // namespace detail

template <typename T, typename C>
struct is_scannable : detail::has_scanner<scanner<T, C>>
{};

//==============================================================================
// scan context
//==============================================================================

// The input that is left.
template <typename C>
class basic_scan_context
{
public:

    basic_scan_context(const basic_scan_context&) = delete;
    basic_scan_context& operator=(const basic_scan_context&) = delete;

    constexpr const C* in() const noexcept
    {
        return m_ptr;
    }

    constexpr size_t remaining() const noexcept
    {
        return static_cast<size_t>(m_end - m_ptr);
    }

    constexpr bool empty() const noexcept
    {
        return m_ptr == m_end;
    }

    // True if the input ends before the width of the current field.
    constexpr bool short_field() const noexcept
    {
        return m_short;
    }

    // Skips n characters, or up to the end. True if there are any left.
    constexpr bool consume(size_t n) noexcept
    {
        m_ptr += n < remaining() ? n : remaining();
        return !empty();
    }

    // Returns how many it skipped.
    constexpr size_t consume_whitespace() noexcept
    {
        const C* const start = m_ptr;
        while (!empty() && str::is_space(*m_ptr))
        {
            ++m_ptr;
        }
        return static_cast<size_t>(m_ptr - start);
    }

    // Skips c if it comes next.
    constexpr bool consume_character(C c) noexcept
    {
        const bool match = !empty() && *m_ptr == c;
        m_ptr += match;
        return match;
    }

    // Skips data if it comes next, or else the part of it that matches.
    constexpr bool consume_literal(const C* data, size_t count) noexcept
    {
        while (count != 0 && consume_character(*data))
        {
            ++data;
            --count;
        }
        return count == 0;
    }

    // Runs scn.scan(*this, value) on the field that the specification of scn
    // describes. default_align applies if it has no alignment.
    template <typename T>
    scan_error scan_field(const scanner<T, C>& scn, T& value, alignment default_align) noexcept
    {
        field f;
        begin_field(f, scn, default_align);
        return end_field(f, scn, scn.scan(*this, value));
    }

    // The same, but goes back to where it started if it fails.
    template <typename T>
    bool try_scan_field(const scanner<T, C>& scn, T& value, alignment default_align) noexcept
    {
        const C* const start = m_ptr;
        if (scan_field(scn, value, default_align) != scan_error::none)
        {
            m_ptr = start;
            return false;
        }
        return true;
    }

private:

    friend detail::scan_access;

    constexpr basic_scan_context(const C* data, size_t size) noexcept
        : m_ptr(data), m_end(data + size)
    {}

    struct field
    {
        const C* value = nullptr; // first character after the fill
        const C* end = nullptr;   // of the input around the field
        size_t left = 0;          // fill in front of the value
        alignment align = alignment::none;
        bool outer_short = false;
    };

    constexpr size_t consume_fill(C c, size_t max) noexcept
    {
        size_t n = 0;
        while (n != max && consume_character(c))
        {
            ++n;
        }
        return n;
    }

    // The two sides of a field, the same for every type. With neither alignment
    // nor width, which is the common case, the value takes what it needs.

    // Limits the input to the field and skips the fill on the left. Whitespace
    // in front belongs to fields without a width, if skip_space is set.
    VX_NO_INLINE constexpr void begin_field(field& f, const basic_scan_spec<C>& spec, alignment default_align, bool skip_space = false) noexcept
    {
        if (spec.width != 0 || spec.align != alignment::none)
        {
            begin_aligned_field(f, spec, default_align);
        }
        if (skip_space && spec.width == 0)
        {
            consume_whitespace();
        }
    }

    constexpr void begin_aligned_field(field& f, const basic_scan_spec<C>& spec, alignment default_align) noexcept
    {
        f.align = spec.align == alignment::none ? default_align : spec.align;
        f.end = m_end;
        f.outer_short = m_short;

        if (spec.width != 0)
        {
            m_short = remaining() < spec.width;
            m_end = m_short ? m_end : m_ptr + spec.width;
        }
        if (f.align != alignment::left)
        {
            f.left = consume_fill(spec.fill, static_cast<size_t>(-1));
        }
        f.value = m_ptr;
    }

    // Checks the fill around the value. err is the result of reading the value.
    VX_NO_INLINE constexpr scan_error end_field(const field& f, const basic_scan_spec<C>& spec, scan_error err) noexcept
    {
        if (f.align == alignment::none)
        {
            return err;
        }

        m_end = f.end;
        m_short = f.outer_short;

        if (err != scan_error::none)
        {
            return err;
        }

        size_t right = f.align == alignment::center ? f.left : 0;

        if (spec.width != 0)
        {
            const size_t padding = spec.width - static_cast<size_t>(m_ptr - f.value);
            const size_t left = f.align == alignment::right ? padding : (f.align == alignment::center ? padding / 2 : 0);
            if (f.left != left)
            {
                return scan_error::invalid_scanned_field;
            }
            right = padding - left;
        }
        else if (f.align == alignment::left)
        {
            consume_fill(spec.fill, static_cast<size_t>(-1));
        }

        return consume_fill(spec.fill, right) == right ? scan_error::none : scan_error::invalid_scanned_field;
    }

    const C* m_ptr;
    const C* m_end;
    bool m_short = false;
};

using scan_context = basic_scan_context<char>;

//==============================================================================
// values
//==============================================================================

namespace detail {

// All builtin types have the same specification, so it gets parsed once for all
// of them, before the call. It is null if it isn't valid, which custom types can
// ignore.
template <typename C>
using scan_fn = scan_error (*)(basic_scan_context<C>&, const basic_scan_spec<C>*, basic_parse_context<C>, void*);

template <typename C>
struct scan_arg
{
    void* value;
    scan_fn<C> fn;
};

// Everything that needs to get at the private parts of a context.
struct scan_access
{
    template <typename C>
    static constexpr basic_scan_context<C> make(const C* data, size_t size) noexcept
    {
        return basic_scan_context<C>{ data, size };
    }

    template <typename C>
    static constexpr void rewind(basic_scan_context<C>& ctx, const C* to) noexcept
    {
        ctx.m_ptr = to;
    }

    // Runs read() on a field. Whitespace in front belongs to fields without a
    // width, unless the value takes it as it is.
    template <typename C, typename Read>
    static constexpr scan_error in_field(basic_scan_context<C>& ctx, const basic_scan_spec<C>& spec, alignment default_align, bool skip_space, const Read& read) noexcept
    {
        typename basic_scan_context<C>::field f;
        ctx.begin_field(f, spec, default_align, skip_space);
        return ctx.end_field(f, spec, read());
    }
};

// Skips what was read, and translates the error.
template <typename C>
constexpr scan_error finish_number(basic_scan_context<C>& ctx, size_t count, strconv::from_string_error err) noexcept
{
    ctx.consume(count);

    if (err == strconv::from_string_error::none)
    {
        return scan_error::none;
    }
    return err == strconv::from_string_error::out_of_range ? scan_error::result_out_of_range : scan_error::invalid_scanned_field;
}

// max is the largest value of the type. The result is its two's complement.
template <typename C>
VX_NO_INLINE constexpr scan_error scan_integer_spec(
    basic_scan_context<C>& ctx,
    const basic_scan_spec<C>& spec,
    uint64_t max,
    bool is_signed,
    uint64_t& result) noexcept
{
    const bool character = spec.type == C('c');
    const uint32_t base = integer_base(spec.type);
    if (base == 0 && !character)
    {
        return scan_error::invalid_format;
    }

    return scan_access::in_field(ctx, spec, character ? alignment::left : alignment::right, !character, [&]()
        {
        if (character)
        {
            if (ctx.empty())
            {
                return scan_error::invalid_scanned_field;
            }

            result = code_unit(*ctx.in());
            ctx.consume(1);

            // all the bits of the type may be used, also the one for the sign
            const uint64_t limit = is_signed ? max * 2 + 1 : max;
            return result <= limit ? scan_error::none : scan_error::result_out_of_range;
        }

        const strconv::from_string_result res = base == 10
            ? strconv::detail::parse_base10_core(ctx.in(), ctx.remaining(), max, is_signed, true, result)
            : strconv::detail::parse_integer_core(ctx.in(), ctx.remaining(), max, is_signed, true, true, base, result);
        return finish_number(ctx, res.count, res.err); });
}

// One copy for float and double. The result is the bits of the value.
template <typename C>
constexpr scan_error scan_float_spec(
    basic_scan_context<C>& ctx,
    const basic_scan_spec<C>& spec,
    const strconv::detail::float_layout& layout,
    uint64_t& result) noexcept
{
    strconv::float_format format = strconv::float_format::general;
    if (!parse_float_format(spec.type, format))
    {
        return scan_error::invalid_format;
    }

    return scan_access::in_field(ctx, spec, alignment::right, true, [&]()
        {
        // 0x is only a prefix for hex, otherwise it is a 0 with something after it
        const strconv::detail::float_parse_result res = strconv::detail::parse_float_core(
            ctx.in(), ctx.remaining(), C('.'), format, layout, format == strconv::float_format::hex);
        result = res.bits;
        return finish_number(ctx, res.count, res.err); });
}

template <typename C>
VX_NO_INLINE constexpr scan_error scan_bool_spec(basic_scan_context<C>& ctx, const basic_scan_spec<C>& spec, bool& value) noexcept
{
    if (spec.type == C('\0') || spec.type == C('s'))
    {
        const C* const start = ctx.in();
        bool result = false;

        const scan_error err = scan_access::in_field(ctx, spec, alignment::left, true, [&]()
            {
            using text = boolean_text<C>;

            // the first letter tells which one it can be
            result = !ctx.empty() && str::to_lower(*ctx.in()) == C('t');
            const C* const expected = result ? text::true_text : text::false_text;

            for (size_t i = 0; i < (result ? 4 : 5); ++i, ctx.consume(1))
            {
                if (ctx.empty() || str::to_lower(*ctx.in()) != expected[i])
                {
                    return scan_error::invalid_scanned_field;
                }
            }
            return scan_error::none; });

        if (err == scan_error::none)
        {
            value = result;
        }
        if (err == scan_error::none || spec.type == C('s'))
        {
            return err;
        }

        // no type, so it can also be a number
        scan_access::rewind(ctx, start);
    }

    uint64_t number = 0;
    const scan_error err = scan_integer_spec(ctx, spec, 0x7FFFFFFF, true, number);
    if (err == scan_error::none)
    {
        value = number != 0;
    }
    return err;
}

#if defined(VX_FORMAT_ESCAPED_SUPPORT)

// The text between two quotes. Every escape in it is checked.
template <typename C>
VX_NO_INLINE constexpr scan_error scan_quoted(basic_scan_context<C>& ctx, C quote, const C*& first, size_t& count) noexcept
{
    if (!ctx.consume_character(quote))
    {
        return scan_error::invalid_scanned_field;
    }

    const C* const text = ctx.in();
    const size_t size = ctx.remaining();

    for (size_t i = 0; i < size; ++i)
    {
        if (text[i] == quote)
        {
            first = text;
            count = i;
            ctx.consume(i + 1);
            return scan_error::none;
        }
        if (text[i] == C('\\'))
        {
            C decoded{};
            const size_t n = unescape_char_body(text + i + 1, size - i - 1, decoded);
            if (n == 0)
            {
                return scan_error::invalid_scanned_field;
            }
            i += n;
        }
    }

    return scan_error::invalid_scanned_field;
}

#endif // VX_FORMAT_ESCAPED_SUPPORT

// Gives the character as its unsigned value. max is the largest one of the type.
template <typename C>
constexpr scan_error scan_character_spec(basic_scan_context<C>& ctx, basic_scan_spec<C> spec, uint32_t max, uint32_t& result) noexcept
{
#if defined(VX_FORMAT_ESCAPED_SUPPORT)
    if (spec.type == C('?'))
    {
        return scan_access::in_field(ctx, spec, alignment::left, false, [&]()
            {
            C c{};

            if (!ctx.consume_character(C('\'')) || ctx.empty())
            {
                return scan_error::invalid_scanned_field;
            }

            c = *ctx.in();
            ctx.consume(1);

            if (c == C('\\'))
            {
                const size_t n = unescape_char_body(ctx.in(), ctx.remaining(), c);
                if (n == 0)
                {
                    return scan_error::invalid_scanned_field;
                }
                ctx.consume(n);
            }

            if (!ctx.consume_character(C('\'')))
            {
                return scan_error::invalid_scanned_field;
            }

            result = code_unit(c);
            return result <= max ? scan_error::none : scan_error::result_out_of_range; });
    }
#endif // VX_FORMAT_ESCAPED_SUPPORT

    if (spec.type == C('\0'))
    {
        spec.type = C('c');
    }

    // wide enough for the signed and the unsigned values
    uint64_t number = 0;
    const scan_error err = scan_integer_spec(ctx, spec, ~uint64_t{ 0 } >> 1, true, number);
    if (err == scan_error::none)
    {
        const int64_t v = static_cast<int64_t>(number);
        if (v > static_cast<int64_t>(max) || v < -static_cast<int64_t>(max / 2) - 1)
        {
            return scan_error::result_out_of_range;
        }
        result = static_cast<uint32_t>(number) & max;
    }
    return err;
}

template <typename C>
VX_NO_INLINE constexpr scan_error scan_text_spec(basic_scan_context<C>& ctx, const basic_scan_spec<C>& spec, str::basic_string_view<C>& value) noexcept
{
    const bool raw = spec.type == C('c');
    bool valid = spec.type == C('\0') || spec.type == C('s') || (raw && spec.width != 0);
#if defined(VX_FORMAT_ESCAPED_SUPPORT)
    valid |= spec.type == C('?');
#endif
    if (!valid)
    {
        return scan_error::invalid_format;
    }

    const C* first = nullptr;
    size_t count = 0;

    const scan_error err = scan_access::in_field(ctx, spec, alignment::left, !raw, [&]()
        {
#if defined(VX_FORMAT_ESCAPED_SUPPORT)
        if (spec.type == C('?'))
        {
            return scan_quoted(ctx, C('"'), first, count);
        }
#endif
        first = ctx.in();
        const size_t size = ctx.remaining();

        while (count != size && (raw || !str::is_space(first[count])))
        {
            ++count;
        }

        ctx.consume(count);
        return count != 0 && !(raw && ctx.short_field()) ? scan_error::none : scan_error::invalid_scanned_field; });

    if (err == scan_error::none)
    {
        value = { first, count };
    }
    return err;
}

// Force inlined into its only caller, because MSVC keeps a second copy otherwise.
template <typename C>
VX_FORCE_INLINE scan_error scan_pointer_spec(basic_scan_context<C>& ctx, const basic_scan_spec<C>& spec, uint64_t& address) noexcept
{
    if (spec.type != C('\0') && spec.type != C('p'))
    {
        return scan_error::invalid_format;
    }

    return scan_access::in_field(ctx, spec, alignment::right, true, [&]()
        {
        const C* const s = ctx.in();
        const size_t size = ctx.remaining();

        if (size < 3 || s[0] != C('0') || str::ascii::to_lower(s[1]) != C('x'))
        {
            return scan_error::invalid_scanned_field;
        }

        const strconv::from_string_result res = strconv::detail::parse_integer_core(
            s + 2, size - 2, static_cast<uintptr_t>(-1), false, false, false, 16, address);
        return finish_number(ctx, res.count ? res.count + 2 : 0, res.err); });
}

//==============================================================================
// scan_value: writes a value of a builtin type
//==============================================================================

// Writes the low bytes of bits to an integer, character or float of that size.
// Through mem::copy, because the type that is there is not known.
inline void store_bits(void* value, uint64_t bits, size_t size) noexcept
{
    const uint8_t b1 = static_cast<uint8_t>(bits);
    const uint16_t b2 = static_cast<uint16_t>(bits);
    const uint32_t b4 = static_cast<uint32_t>(bits);

    switch (size)
    {
        case 1: mem::copy(value, &b1, 1); break;
        case 2: mem::copy(value, &b2, 2); break;
        case 4: mem::copy(value, &b4, 4); break;
        default: mem::copy(value, &bits, 8); break;
    }
}

// These take the type as arguments, so that there is one copy for all of them.

template <typename C>
VX_NO_INLINE scan_error scan_integer_value(basic_scan_context<C>& ctx, const basic_scan_spec<C>* spec, void* value, size_t size, bool is_signed) noexcept
{
    if (!spec)
    {
        return scan_error::invalid_format;
    }

    uint64_t result = 0;
    const scan_error err = scan_integer_spec(ctx, *spec, ~uint64_t{ 0 } >> (64 - size * CHAR_BIT + is_signed), is_signed, result);
    if (err == scan_error::none)
    {
        store_bits(value, result, size);
    }
    return err;
}

template <typename C>
VX_NO_INLINE scan_error scan_character_value(basic_scan_context<C>& ctx, const basic_scan_spec<C>* spec, void* value, size_t size) noexcept
{
    if (!spec)
    {
        return scan_error::invalid_format;
    }

    uint32_t result = 0;
    const scan_error err = scan_character_spec(ctx, *spec, ~uint32_t{ 0 } >> (32 - size * CHAR_BIT), result);
    if (err == scan_error::none)
    {
        store_bits(value, result, size);
    }
    return err;
}

template <typename C>
VX_NO_INLINE scan_error scan_float_value(basic_scan_context<C>& ctx, const basic_scan_spec<C>* spec, void* value, size_t size) noexcept
{
    using strconv::detail::float_layout_of;

    if (!spec)
    {
        return scan_error::invalid_format;
    }

    uint64_t bits = 0;
    const scan_error err = scan_float_spec(ctx, *spec, size == sizeof(float) ? float_layout_of<float>::value : float_layout_of<double>::value, bits);
    if (err == scan_error::none)
    {
        store_bits(value, bits, size);
    }
    return err;
}

template <typename C>
VX_NO_INLINE scan_error scan_pointer_value(basic_scan_context<C>& ctx, const basic_scan_spec<C>* spec, void*& value) noexcept
{
    uint64_t address = 0;
    const scan_error err = spec ? scan_pointer_spec(ctx, *spec, address) : scan_error::invalid_format;
    if (err == scan_error::none)
    {
        value = reinterpret_cast<void*>(static_cast<uintptr_t>(address));
    }
    return err;
}

template <typename T, typename C>
scan_error scan_value(basic_scan_context<C>& ctx, const basic_scan_spec<C>* spec, T& value) noexcept
{
    if constexpr (traits::is_same<T, bool>::value)
    {
        return spec ? scan_bool_spec(ctx, *spec, value) : scan_error::invalid_format;
    }
    else if constexpr (traits::is_char<T>::value)
    {
        return scan_character_value(ctx, spec, &value, sizeof(T));
    }
    else if constexpr (traits::is_integral<T>::value)
    {
        return scan_integer_value(ctx, spec, &value, sizeof(T), traits::is_signed<T>::value);
    }
    else if constexpr (traits::is_floating_point<T>::value)
    {
        static_assert((!traits::is_same<T, long double>::value), "long double is not supported");
        return scan_float_value(ctx, spec, &value, sizeof(T));
    }
    else if constexpr (traits::is_same<T, void*>::value)
    {
        return scan_pointer_value(ctx, spec, value);
    }
    else if constexpr (traits::is_pointer<T>::value)
    {
        void* p = nullptr;
        const scan_error err = scan_pointer_value(ctx, spec, p);
        if (err == scan_error::none)
        {
            value = static_cast<T>(p);
        }
        return err;
    }
    else
    {
        return spec ? scan_text_spec(ctx, *spec, value) : scan_error::invalid_format;
    }
}

// Strings that own their characters are not supported, only views are.
// clang-format off
template <typename T, typename C>
struct is_builtin_scan : traits::bool_constant<
    traits::is_integral<T>::value || // also characters and bool
    traits::is_floating_point<T>::value ||
    traits::is_same<T, str::basic_string_view<C>>::value>
{};
// clang-format on

template <typename T, typename C>
struct is_builtin_scan<T*, C> : traits::bool_constant<!traits::is_char<T>::value && !traits::is_function<T>::value>
{};

template <typename T, typename C>
scan_error scan_builtin(basic_scan_context<C>& ctx, const basic_scan_spec<C>* spec, basic_parse_context<C>, void* value) noexcept
{
    return scan_value(ctx, spec, *static_cast<T*>(value));
}

template <typename T, typename C>
scan_error scan_custom(basic_scan_context<C>& ctx, const basic_scan_spec<C>*, basic_parse_context<C> parse_ctx, void* value) noexcept
{
    scanner<T, C> s;
    return s.parse(parse_ctx) ? s.scan_field(ctx, *static_cast<T*>(value)) : scan_error::invalid_format;
}

template <typename C, typename T>
scan_arg<C> make_scan_arg(T& value) noexcept
{
    static_assert(is_builtin_scan<T, C>::value || is_scannable<T, C>::value, "no scanner for this type");

    void* const p = static_cast<void*>(mem::addressof(value));

    if constexpr (is_builtin_scan<T, C>::value)
    {
        return { p, &scan_builtin<T, C> };
    }
    else
    {
        return { p, &scan_custom<T, C> };
    }
}

//==============================================================================
// scan
//==============================================================================

// A field is never scanned at the end of the input, and what fails because of
// the end is reported as that.
template <typename C>
scan_error scan_one(basic_scan_context<C>& ctx, basic_parse_context<C> parse_ctx, const scan_arg<C>& arg) noexcept
{
    basic_scan_spec<C> spec;
    const bool valid = parse_ctx.parse_basic_spec(spec);
    const scan_error err = arg.fn(ctx, valid ? &spec : nullptr, parse_ctx, arg.value);
    return err == scan_error::invalid_scanned_field && ctx.empty() ? scan_error::end_of_input : err;
}

template <typename C>
VX_NO_INLINE scan_error scan_from_context(
    basic_scan_context<C>& ctx,
    const C* fmt,
    size_t fmt_size,
    const scan_arg<C>* args,
    size_t arg_count) noexcept
{
    const C* p = fmt;
    const C* const end = fmt + fmt_size;
    field_indexer indexer;

    while (p != end)
    {
        const C c = *p++;

        if (str::is_space(c))
        {
            ctx.consume_whitespace();
            continue;
        }

        if (c == C('{') || c == C('}'))
        {
            if (p != end && *p == c)
            {
                ++p; // the second of two braces
            }
            else if (c == C('}'))
            {
                return scan_error::invalid_format;
            }
            else
            {
                replacement_field<C> field;
                const field_error field_err = parse_replacement_field(p, end, indexer, arg_count, field);

                if (field_err != field_error::invalid_format && ctx.empty())
                {
                    return scan_error::end_of_input;
                }
                if (field_err != field_error::none)
                {
                    return static_cast<scan_error>(field_err);
                }

                const scan_error err = scan_one(ctx, { field.spec, field.spec_size }, args[field.index]);
                if (err != scan_error::none)
                {
                    return err;
                }
                continue;
            }
        }

        if (!ctx.consume_character(c))
        {
            return ctx.empty() ? scan_error::end_of_input : scan_error::invalid_scanned_field;
        }
    }

    return scan_error::none;
}

template <typename C>
VX_NO_INLINE scan_result scan_text(const C* in, size_t in_size, const C* fmt, size_t fmt_size, const scan_arg<C>* args, size_t arg_count) noexcept
{
    basic_scan_context<C> ctx = scan_access::make(in, in_size);
    const scan_error err = scan_from_context(ctx, fmt, fmt_size, args, arg_count);
    return { in_size - ctx.remaining(), err };
}

template <typename C, typename... Args>
scan_result scan_begin(const C* in, size_t in_size, const C* fmt, size_t fmt_size, Args&... args) noexcept
{
    if constexpr (sizeof...(Args) == 0)
    {
        return scan_text<C>(in, in_size, fmt, fmt_size, nullptr, 0);
    }
    else
    {
        const scan_arg<C> list[] = { make_scan_arg<C>(args)... };
        return scan_text<C>(in, in_size, fmt, fmt_size, list, sizeof...(Args));
    }
}

template <typename C, typename T>
scan_result scan_single(const C* in, size_t in_size, T& value) noexcept
{
    if (in_size == 0)
    {
        return { 0, scan_error::end_of_input };
    }

    basic_scan_context<C> ctx = scan_access::make(in, in_size);
    const scan_error err = scan_one(ctx, { nullptr, 0 }, make_scan_arg<C>(value));
    return { in_size - ctx.remaining(), err };
}

} // namespace detail

//==============================================================================
// builtin scanners
//==============================================================================

// To derive from, or to read a part of your own type. scan() doesn't go through
// these for the builtin types.
template <typename T, typename C>
struct scanner<T, C, VX_TRAITS_REQUIRES_TYPE(detail::is_builtin_scan<T, C>::value)> : basic_scanner<T, C>
{
    scan_error scan_field(basic_scan_context<C>& ctx, T& value) const noexcept
    {
        return detail::scan_value(ctx, static_cast<const basic_scan_spec<C>*>(this), value);
    }
};

//==============================================================================
// scan
//==============================================================================

// In every overload, text is a literal, a const C*, or any string type.

template <typename C, typename... Args, VX_REQUIRES(traits::is_char<C>::value)>
scan_result scan(const C* in, size_t in_size, const C* fmt, size_t fmt_size, Args&... args) noexcept
{
    return detail::scan_begin<C>(in, in_size, fmt, fmt_size, args...);
}

template <typename In, typename Text, typename... Args, VX_REQUIRES(detail::text_arg<In>::valid&& traits::is_same<detail::text_char_t<In>, detail::text_char_t<Text>>::value)>
scan_result scan_string(In&& in, Text&& fmt, Args&... args) noexcept
{
    const auto i = detail::text_arg<In>::get(in);
    const auto f = detail::text_arg<Text>::get(fmt);
    return detail::scan_begin<detail::text_char_t<In>>(i.data(), i.size(), f.data(), f.size(), args...);
}

// A single value, the same as "{}".
template <typename C, typename T, VX_REQUIRES(traits::is_char<C>::value)>
scan_result scan_simple(const C* in, size_t in_size, T& value) noexcept
{
    return detail::scan_single<C>(in, in_size, value);
}

template <typename In, typename T, VX_REQUIRES(detail::text_arg<In>::valid)>
scan_result scan_simple(In&& in, T& value) noexcept
{
    const auto i = detail::text_arg<In>::get(in);
    return detail::scan_single<detail::text_char_t<In>>(i.data(), i.size(), value);
}

} // namespace fmt
} // namespace vx
