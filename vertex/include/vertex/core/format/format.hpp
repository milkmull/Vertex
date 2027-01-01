#pragma once

//==============================================================================
// vx::fmt: string formatting with "{}" replacement fields
//==============================================================================
//
//     char buf[64];
//     fmt::format(buf, "{}: {:.2f}", name, value); // into a buffer
//     string s = fmt::format("{:>8}", 42);         // as a new string
//     fmt::format_string("{}", s, 42);             // into an existing string
//
// Formatting into a buffer never allocates and never writes past the end. There
// are no exceptions, every function except for the ones that return a string
// reports a format_result. scan.hpp is the reverse, with the same syntax.
//
//
// REPLACEMENT FIELDS
//
//     {}         next argument
//     {0}        argument by index
//     {:spec}    with a format specification
//     {0:spec}
//
// The first two can't be mixed in one format string. "{{" and "}}" write a
// single brace. All other text is copied as it is.
//
//
// FORMAT SPECIFICATION
//
//     [fill][alignment][sign][#][0][width][.precision][type]
//
//     fill         any character, only together with an alignment (default: space)
//     alignment    < left, ^ center, > right
//     sign         + for a sign on positive numbers too, or a space in its place
//     #            integers: prefix for the base (0b, 0, 0x)
//                  floats: always write the sign of the exponent
//     0            fill up with zeros between the sign and the digits
//     width        smallest number of characters
//     .precision   strings: largest number of characters
//                  floats: number of digits after the point
//
// Width and precision can be at most 2^31 - 1, and count units of the character
// type, not code points.
//
//
// TYPES
//
//     strings      s ?              fill, alignment, width, precision
//     characters   c ? and integer  fill, alignment, width
//     bool         s and integer    fill, alignment, width
//     integers     d o x X b B      all except for precision
//     floats       f F e E g G a A  all
//     pointers     p P              fill, alignment, width
//
// The first one is the default, except for floats, where it is g. Uppercase
// types write uppercase letters. Anything else is format_error::invalid_format.
//
// Strings, characters and bools are aligned left by default, numbers and
// pointers right.
//
//   strings     const C*, arrays, and every type with traits::is_string_of<S, C>.
//               A const C* must not be null. An array is read up to the first
//               null, or to its end if there is none.
//
//   characters  Any character type that is not larger than C. As an integer, it
//               is never negative.
//
//   g           Fixed notation for values from about 10^-5 to 10^6, and
//               scientific for the rest. See strconv::write_float.
//
//   a           Hexadecimal, with a 0x prefix.
//
//   ?           Needs VX_FORMAT_ESCAPED_SUPPORT. Adds quotes, and writes quotes,
//               backslashes and everything outside of printable ASCII as an
//               escape (\n, \xHH). Wide characters above 0xFF are kept.
//
//
// ERRORS
//
// On an error, count is the number of characters before it, and those are valid.
//
//     buffer_too_small     the buffer is full, and holds the start of the result
//     invalid_format       malformed format string or specification, or a type
//                          that the argument doesn't support
//     invalid_argument     there is no argument with that index
//     index_mode_mismatch  "{}" and "{0}" in the same format string
//     allocation_failed    the string can't grow any further
//
//
// CUSTOM TYPES
//
//     template <typename C>
//     struct vx::fmt::formatter<my_type, C> : vx::fmt::basic_format_spec<C>
//     {
//         constexpr bool parse(const basic_parse_context<C>& ctx) noexcept
//         {
//             return ctx.parse_basic_spec(*this);
//         }
//
//         format_error format(basic_format_context<C>& ctx, const my_type& value) const noexcept;
//     };
//
// format() writes through ctx, which drops what doesn't fit. write_padded does
// the alignment of a finished piece of text.
//
// To format like a builtin type, derive from its formatter and pass the value on:
//
//     template <typename C>
//     struct vx::fmt::formatter<my_id, C> : vx::fmt::formatter<int, C>
//     {
//         constexpr format_error format(basic_format_context<C>& ctx, const my_id& id) const noexcept
//         {
//             return vx::fmt::formatter<int, C>::format(ctx, id.value);
//         }
//     };
//
//
// IMPLEMENTATION
//
// Every builtin argument is turned into one of a few kinds (64 bit integer,
// string view, double, ...), stored next to a pointer to the function that
// formats this kind. So a call site is small, no type adds a copy of the code,
// and only the kinds that a program uses get linked. Each kind has a short path
// for "{}", which writes straight into the output.
//
// Formatting is constexpr, except for pointers, custom types, and floats that
// have a width or don't fit.
//==============================================================================

#include "vertex/core/format/_common/format_scan_common.hpp"
#include "vertex/core/string/_common/str_access.hpp"
#include "vertex/core/string/string.hpp"
#include "vertex/core/string_convert/to_string.hpp"

namespace vx {
namespace fmt {

//==============================================================================
// result types
//==============================================================================

enum class format_error
{
    none,
    buffer_too_small,
    invalid_format,
    invalid_argument,
    index_mode_mismatch,
    allocation_failed // only when writing to a string
};

struct format_result
{
    size_t count;
    format_error err;
};

//==============================================================================
// formatter
//==============================================================================

// Specialize this for your own types, see above.
template <typename T, typename C, typename Enable = void>
struct formatter
{
    static constexpr bool s_not_formattable = true;
};

namespace detail {

template <typename F, typename = void>
struct has_formatter : traits::true_type
{};

template <typename F>
struct has_formatter<F, traits::void_t<decltype(F::s_not_formattable)>> : traits::false_type
{};

} // namespace detail

template <typename T, typename C>
struct is_formattable : detail::has_formatter<formatter<typename traits::remove_cv_ref<T>::type, C>>
{};

//==============================================================================
// format context
//==============================================================================

namespace detail {

struct format_access;

} // namespace detail

// The output. Writes past the end are cut off, and from then on everything is
// dropped. When writing to a string, the end moves instead.
template <typename C>
class basic_format_context
{
public:

    basic_format_context(const basic_format_context&) = delete;
    basic_format_context& operator=(const basic_format_context&) = delete;

    // where the next character goes
    constexpr C* out() const noexcept
    {
        return m_ptr;
    }

    // characters that fit, without growing
    constexpr size_t remaining() const noexcept
    {
        return static_cast<size_t>(m_end - m_ptr);
    }

    constexpr bool truncated() const noexcept
    {
        return m_truncated;
    }

    // Makes room for n more characters, if possible. Not needed before writing,
    // but it can save a string from growing in small steps.
    constexpr bool reserve(size_t n) noexcept
    {
        return n <= remaining() || (m_grow && m_grow(*this, n));
    }

    // All of these return false if something was cut off.

    constexpr bool push(C c) noexcept
    {
        return append(&c, 1);
    }

    VX_NO_INLINE constexpr bool append(const C* data, size_t count) noexcept
    {
        count = claim(count);
        str::copy_n(m_ptr, data, count);
        m_ptr += count;
        return !m_truncated;
    }

    VX_NO_INLINE constexpr bool fill(C c, size_t count) noexcept
    {
        count = claim(count);
        str::fill_n(m_ptr, count, c);
        m_ptr += count;
        return !m_truncated;
    }

    // Writes text with the fill, alignment and width of spec around it.
    // default_align applies if spec has no alignment.
    VX_NO_INLINE constexpr format_error write_padded(const basic_format_spec<C>& spec, const C* data, size_t count, alignment default_align) noexcept
    {
        const size_t padding = spec.width > count ? spec.width - count : 0;
        const alignment align = spec.align == alignment::none ? default_align : spec.align;
        const size_t left = align == alignment::right ? padding : (align == alignment::center ? padding / 2 : 0);

        const size_t right = padding - left;

        if (VX_LIKELY(count + padding <= remaining()))
        {
            str::fill_n(m_ptr, left, spec.fill);
            str::copy_n(m_ptr + left, data, count);
            str::fill_n(m_ptr + left + count, right, spec.fill);
            m_ptr += count + padding;
        }
        else
        {
            fill(spec.fill, left);
            append(data, count);
            fill(spec.fill, right);
        }
        return format_error::none;
    }

private:

    friend detail::format_access;

    using grow_fn = bool (*)(basic_format_context&, size_t);

    constexpr basic_format_context(C* data, size_t size, grow_fn grow = nullptr, void* target = nullptr) noexcept
        : m_begin(data), m_ptr(data), m_end(data + size), m_grow(grow), m_target(target)
    {}

    // How many of the next n characters can be written.
    constexpr size_t claim(size_t n) noexcept
    {
        if (VX_UNLIKELY(n > remaining()) && !reserve(n))
        {
            m_truncated = true;
            return remaining();
        }
        return n;
    }

    C* m_begin;
    C* m_ptr;
    C* m_end;
    grow_fn m_grow;
    void* m_target; // the string, for m_grow
    bool m_truncated = false;
};

using format_context = basic_format_context<char>;

//==============================================================================
// arguments
//==============================================================================

namespace detail {

// What the builtin types are reduced to. Which member is set depends on the
// function it is passed to.
template <typename C>
union format_value
{
    struct text
    {
        const C* data;
        size_t size;
    };

    constexpr format_value() noexcept : p(nullptr)
    {}

    constexpr explicit format_value(int64_t v) noexcept : i(v)
    {}

    constexpr explicit format_value(uint64_t v) noexcept : u(v)
    {}

    constexpr explicit format_value(float v) noexcept : f(v)
    {}

    constexpr explicit format_value(double v) noexcept : d(v)
    {}

    constexpr explicit format_value(const void* v) noexcept : p(v)
    {}

    constexpr explicit format_value(str::basic_string_view<C> v) noexcept : s{ v.data(), v.size() }
    {}

    int64_t i;
    uint64_t u; // also characters and bool
    float f;
    double d;
    const void* p; // also custom types
    text s;
};

template <typename C>
using format_fn = format_error (*)(basic_format_context<C>&, basic_parse_context<C>, const format_value<C>&);

template <typename C>
struct format_arg
{
    format_value<C> value;
    format_fn<C> fn;
};

// Everything that needs to get at the private parts of a context.
struct format_access
{
    template <typename C>
    static constexpr basic_format_context<C> make(C* data, size_t size) noexcept
    {
        return basic_format_context<C>{ data, size };
    }

    template <typename C>
    static constexpr void advance(basic_format_context<C>& ctx, size_t n) noexcept
    {
        ctx.m_ptr += n;
    }

    // err is the error of the formatter, which matters less than a full buffer
    template <typename C>
    static constexpr format_result finish(const basic_format_context<C>& ctx, format_error err) noexcept
    {
        if (ctx.m_truncated)
        {
            err = ctx.m_grow ? format_error::allocation_failed : format_error::buffer_too_small;
        }
        return { static_cast<size_t>(ctx.m_ptr - ctx.m_begin), err };
    }

    // Writes over what is in the string first, and makes it larger when that is
    // used up.
    template <typename S>
    static basic_format_context<typename S::value_type> make_growing(S& s) noexcept
    {
        using C = typename S::value_type;
        return basic_format_context<C>{ s.size() ? str::mutable_data(s) : nullptr, s.size(), &grow<S>, &s };
    }

    template <typename S>
    static bool grow(basic_format_context<typename S::value_type>& ctx, size_t n) noexcept
    {
        S& s = *static_cast<S*>(ctx.m_target);
        const size_t used = static_cast<size_t>(ctx.m_ptr - ctx.m_begin);

        // keeps the sizes below from wrapping around
        if (n > static_cast<size_t>(-1) / 2 - used)
        {
            return false;
        }

        const size_t needed = used + n;
        const size_t wanted = 2 * needed > 64 ? 2 * needed : 64;

        // a string with a fixed capacity may not have that much, but still enough
        if (str::try_resize_for_overwrite(s, wanted) != err::none &&
            str::try_resize_for_overwrite(s, needed) != err::none)
        {
            return false;
        }

        ctx.m_begin = str::mutable_data(s);
        ctx.m_ptr = ctx.m_begin + used;
        ctx.m_end = ctx.m_begin + s.size();
        return true;
    }
};

//==============================================================================
// numbers
//==============================================================================

// Writes data[0, count) as a number. Zero padding goes after the first `head`
// characters, the sign and prefix, and extra_zeros go in front of data[tail].
template <typename C>
VX_NO_INLINE constexpr format_error write_number(
    basic_format_context<C>& ctx,
    const basic_format_spec<C>& spec,
    const C* data,
    size_t count,
    size_t head,
    size_t tail,
    size_t extra_zeros) noexcept
{
    if (!spec.zero_pad && extra_zeros == 0)
    {
        return ctx.write_padded(spec, data, count, alignment::right);
    }

    const size_t size = count + extra_zeros;
    const size_t padding = spec.width > size ? spec.width - size : 0;
    const size_t left = spec.align == alignment::left ? 0 : (spec.align == alignment::center ? padding / 2 : padding);

    if (!spec.zero_pad)
    {
        head = 0; // the padding goes in front of everything
    }

    // most of these are empty most of the time
    if (head)
    {
        ctx.append(data, head);
    }
    ctx.fill(spec.zero_pad ? C('0') : spec.fill, left);
    ctx.append(data + head, tail - head);
    if (extra_zeros)
    {
        ctx.fill(C('0'), extra_zeros);
        ctx.append(data + tail, count - tail);
    }
    if (padding != left)
    {
        ctx.fill(spec.fill, padding - left);
    }
    return format_error::none;
}

// Any integer with any specification.
template <typename C>
VX_NO_INLINE constexpr format_error write_integer_spec(
    basic_format_context<C>& ctx,
    const basic_format_spec<C>& spec,
    uint64_t magnitude,
    bool negative) noexcept
{
    const uint32_t base = integer_base(spec.type);
    if (base == 0)
    {
        return format_error::invalid_format;
    }

    const char sign = negative ? '-' : static_cast<char>(spec.sign);
    const bool prefix = spec.alternate && base != 10;
    const bool uppercase = spec.type == C('X') || spec.type == C('B');

    C buf[64 + 3] = {}; // binary digits, sign and prefix
    constexpr size_t buf_size = sizeof(buf) / sizeof(C);
    const size_t count = base == 10
        ? strconv::detail::write_base10_core(magnitude, sign, buf, buf_size).count
        : strconv::detail::write_integer_core(magnitude, sign, base, uppercase, prefix, buf, buf_size).count;
    const size_t head = static_cast<size_t>(sign != 0) + (prefix ? (base == 8 ? 1 : 2) : 0);

    return write_number(ctx, spec, buf, count, head, count, 0);
}

template <typename C>
VX_NO_INLINE constexpr format_error format_integer(
    basic_format_context<C>& ctx,
    basic_parse_context<C> parse_ctx,
    uint64_t magnitude,
    bool negative) noexcept
{
    basic_format_spec<C> spec;

    if (parse_ctx.size() == 0)
    {
        ctx.reserve(20); // the most digits, so that a new string has room
        const strconv::to_string_result res = strconv::detail::write_base10_core(magnitude, negative ? '-' : '\0', ctx.out(), ctx.remaining());

        if (VX_LIKELY(res.err == strconv::to_string_error::none))
        {
            format_access::advance(ctx, res.count);
            return format_error::none;
        }
        // doesn't fit, so let write_number write the part that does
    }
    else if (!parse_ctx.parse_basic_integer_spec(spec))
    {
        return format_error::invalid_format;
    }

    return write_integer_spec(ctx, spec, magnitude, negative);
}

// Fallback for floats, through a buffer: with a width, or if the result doesn't
// fit into the output. Not constexpr, because the buffer is too large to clear.
template <typename C>
VX_NO_INLINE void write_float_padded(
    basic_format_context<C>& ctx,
    const basic_format_spec<C>& spec,
    uint64_t bits,
    const strconv::detail::float_layout& layout,
    strconv::float_to_string_format_options<C> options,
    bool prefix) noexcept
{
    using buffer_traits = strconv::float_buffer_traits<double>;

    C buf[buffer_traits::buffer_size + 2]; // +2 for the prefix

    // No value has more digits than this. Anything beyond them is zeros.
    constexpr uint32_t max_precision = static_cast<uint32_t>(buffer_traits::max_precision);
    size_t extra_zeros = 0;
    if (spec.precision > max_precision)
    {
        options.precision = max_precision;
        extra_zeros = spec.precision - max_precision;
    }

    const size_t count = strconv::detail::write_float_core(bits, layout, options.format, prefix, buf, sizeof(buf) / sizeof(C), options).count;
    VX_ASSERT(count != 0);

    const bool has_sign = buf[0] == C('-') || buf[0] == C('+');
    if (spec.sign == sign_option::space && buf[0] == C('+'))
    {
        buf[0] = C(' ');
    }

    // extra zeros go in front of the exponent, and not on inf or nan
    size_t tail = count;
    if (extra_zeros)
    {
        if ((bits & layout.infinity()) == layout.infinity())
        {
            extra_zeros = 0;
        }

        for (size_t i = count; extra_zeros && i-- > 0;)
        {
            const C c = str::ascii::to_lower(buf[i]);
            if (c == (prefix ? C('p') : C('e')))
            {
                tail = i;
                break;
            }
        }
    }

    write_number(ctx, spec, buf, count, static_cast<size_t>(has_sign) + (prefix ? 2 : 0), tail, extra_zeros);
}

// One copy for float and double, which only differ in the layout.
template <typename C>
VX_NO_INLINE constexpr format_error write_float_spec(
    basic_format_context<C>& ctx,
    const basic_format_spec<C>& spec,
    uint64_t bits,
    const strconv::detail::float_layout& layout) noexcept
{
    strconv::float_to_string_format_options<C> options;
    if (!parse_float_format(spec.type, options.format))
    {
        return format_error::invalid_format;
    }

    if (spec.has_precision)
    {
        options.precision = spec.precision;
    }
    options.uppercase = str::is_upper(spec.type);
    options.force_sign = spec.sign != sign_option::none;
    options.force_exp_sign = spec.alternate;

    const bool finite = (bits & layout.infinity()) != layout.infinity();
    const bool prefix = finite && options.format == strconv::float_format::hex;

    // straight into the output if nothing goes around it
    if (spec.width == 0)
    {
        ctx.reserve(24); // enough for most, so that a new string has room
        C* const out = ctx.out();
        const strconv::to_string_result res = strconv::detail::write_float_core(bits, layout, options.format, prefix, out, ctx.remaining(), options);

        if (VX_LIKELY(res.err == strconv::to_string_error::none))
        {
            if (spec.sign == sign_option::space && *out == C('+'))
            {
                *out = C(' ');
            }
            format_access::advance(ctx, res.count);
            return format_error::none;
        }
    }

    write_float_padded(ctx, spec, bits, layout, options, prefix);
    return format_error::none;
}

template <typename C>
VX_NO_INLINE constexpr format_error format_float_bits(
    basic_format_context<C>& ctx,
    basic_parse_context<C> parse_ctx,
    uint64_t bits,
    const strconv::detail::float_layout& layout) noexcept
{
    basic_format_spec<C> spec;
    return parse_ctx.parse_basic_float_spec(spec) ? write_float_spec(ctx, spec, bits, layout) : format_error::invalid_format;
}

//==============================================================================
// strings
//==============================================================================

#if defined(VX_FORMAT_ESCAPED_SUPPORT)

// Quoted and escaped. The size has to be known before the padding can be
// written, so this goes over the text twice.
template <typename C>
VX_NO_INLINE constexpr format_error write_escaped(
    basic_format_context<C>& ctx,
    const basic_format_spec<C>& spec,
    const C* data,
    size_t count,
    C quote) noexcept
{
    C buf[4] = {};
    size_t size = 2;
    for (size_t i = 0; i < count; ++i)
    {
        size += escape_char_body(data[i], quote, buf);
    }

    const size_t padding = spec.width > size ? spec.width - size : 0;
    const size_t left = spec.align == alignment::right ? padding : (spec.align == alignment::center ? padding / 2 : 0);

    ctx.fill(spec.fill, left);
    ctx.push(quote);
    for (size_t i = 0; i < count; ++i)
    {
        ctx.append(buf, escape_char_body(data[i], quote, buf));
    }
    ctx.push(quote);
    ctx.fill(spec.fill, padding - left);
    return format_error::none;
}

#endif // VX_FORMAT_ESCAPED_SUPPORT

//==============================================================================
// kinds
//==============================================================================

// A kind has
//     parts         what its specification may contain
//     write()       writes a value with a specification
//     format()      the function that an argument points to
// and get() to take the value out of an argument.

template <typename Kind, typename C>
constexpr format_error format_kind(basic_format_context<C>& ctx, const basic_parse_context<C>& parse_ctx, const format_value<C>& value) noexcept
{
    basic_format_spec<C> spec;
    if (parse_ctx.size() != 0 && !parse_spec(parse_ctx.data(), parse_ctx.size(), spec, Kind::parts))
    {
        return format_error::invalid_format;
    }
    return Kind::write(ctx, spec, Kind::get(value));
}

template <typename C>
struct format_signed
{
    static constexpr uint32_t parts = spec_numeric;

    static constexpr uint64_t magnitude(int64_t v) noexcept
    {
        return v < 0 ? ~static_cast<uint64_t>(v) + 1 : static_cast<uint64_t>(v);
    }

    static constexpr format_error write(basic_format_context<C>& ctx, const basic_format_spec<C>& spec, int64_t v) noexcept
    {
        return write_integer_spec(ctx, spec, magnitude(v), v < 0);
    }

    static constexpr format_error format(basic_format_context<C>& ctx, basic_parse_context<C> parse_ctx, const format_value<C>& value) noexcept
    {
        return format_integer(ctx, parse_ctx, magnitude(value.i), value.i < 0);
    }
};

template <typename C>
struct format_unsigned
{
    static constexpr uint32_t parts = spec_numeric;

    static constexpr format_error write(basic_format_context<C>& ctx, const basic_format_spec<C>& spec, uint64_t v) noexcept
    {
        return write_integer_spec(ctx, spec, v, false);
    }

    static constexpr format_error format(basic_format_context<C>& ctx, basic_parse_context<C> parse_ctx, const format_value<C>& value) noexcept
    {
        return format_integer(ctx, parse_ctx, value.u, false);
    }
};

template <typename C>
struct format_character
{
    static constexpr uint32_t parts = spec_numeric;

    static constexpr uint64_t get(const format_value<C>& value) noexcept
    {
        return value.u;
    }

    static constexpr format_error write(basic_format_context<C>& ctx, const basic_format_spec<C>& spec, uint64_t v) noexcept
    {
        const C c = static_cast<C>(v);

        if (spec.type == C('\0') || spec.type == C('c'))
        {
            return ctx.write_padded(spec, &c, 1, alignment::left);
        }
#if defined(VX_FORMAT_ESCAPED_SUPPORT)
        if (spec.type == C('?'))
        {
            return write_escaped(ctx, spec, &c, 1, C('\''));
        }
#endif
        return write_integer_spec(ctx, spec, v, false);
    }

    static constexpr format_error format(basic_format_context<C>& ctx, basic_parse_context<C> parse_ctx, const format_value<C>& value) noexcept
    {
        return format_kind<format_character>(ctx, parse_ctx, value);
    }
};

template <typename C>
struct format_bool
{
    static constexpr uint32_t parts = spec_numeric;

    static constexpr bool get(const format_value<C>& value) noexcept
    {
        return value.u != 0;
    }

    static constexpr format_error write(basic_format_context<C>& ctx, const basic_format_spec<C>& spec, bool v) noexcept
    {
        if (spec.type == C('\0') || spec.type == C('s'))
        {
            using text = boolean_text<C>;
            return ctx.write_padded(spec, v ? text::true_text : text::false_text, v ? 4 : 5, alignment::left);
        }
        return write_integer_spec(ctx, spec, v, false);
    }

    static constexpr format_error format(basic_format_context<C>& ctx, basic_parse_context<C> parse_ctx, const format_value<C>& value) noexcept
    {
        return format_kind<format_bool>(ctx, parse_ctx, value);
    }
};

template <typename C>
struct format_text
{
    static constexpr uint32_t parts = spec_precision;

    static constexpr format_error write(basic_format_context<C>& ctx, const basic_format_spec<C>& spec, str::basic_string_view<C> v) noexcept
    {
        const size_t count = spec.has_precision && v.size() > spec.precision ? spec.precision : v.size();

        if (spec.type == C('\0') || spec.type == C('s'))
        {
            return ctx.write_padded(spec, v.data(), count, alignment::left);
        }
#if defined(VX_FORMAT_ESCAPED_SUPPORT)
        if (spec.type == C('?'))
        {
            return write_escaped(ctx, spec, v.data(), count, C('"'));
        }
#endif
        return format_error::invalid_format;
    }

    static constexpr str::basic_string_view<C> get(const format_value<C>& value) noexcept
    {
        return { value.s.data, value.s.size };
    }

    static constexpr format_error format(basic_format_context<C>& ctx, basic_parse_context<C> parse_ctx, const format_value<C>& value) noexcept
    {
        if (parse_ctx.size() == 0)
        {
            ctx.append(value.s.data, value.s.size);
            return format_error::none;
        }
        return format_kind<format_text>(ctx, parse_ctx, value);
    }
};

template <typename C, typename F>
struct format_float
{
    static constexpr uint32_t parts = spec_numeric | spec_precision;
    static constexpr const strconv::detail::float_layout& layout = strconv::detail::float_layout_of<F>::value;

    static constexpr uint64_t to_bits(F v) noexcept
    {
        return bit::bit_cast<typename float_traits<F>::uint_type>(v);
    }

    static constexpr format_error write(basic_format_context<C>& ctx, const basic_format_spec<C>& spec, F v) noexcept
    {
        return write_float_spec(ctx, spec, to_bits(v), layout);
    }

    static constexpr format_error format(basic_format_context<C>& ctx, basic_parse_context<C> parse_ctx, const format_value<C>& value) noexcept
    {
        if constexpr (traits::is_same<F, float>::value)
        {
            return format_float_bits(ctx, parse_ctx, to_bits(value.f), layout);
        }
        else
        {
            return format_float_bits(ctx, parse_ctx, to_bits(value.d), layout);
        }
    }
};

template <typename C>
struct format_pointer
{
    static constexpr uint32_t parts = spec_basic;

    static constexpr const void* get(const format_value<C>& value) noexcept
    {
        return value.p;
    }

    static format_error write(basic_format_context<C>& ctx, basic_format_spec<C> spec, const void* v) noexcept
    {
        if (spec.type != C('\0') && spec.type != C('p') && spec.type != C('P'))
        {
            return format_error::invalid_format;
        }

        // the same as {:#x}
        spec.type = spec.type == C('P') ? C('X') : C('x');
        spec.alternate = true;
        return write_integer_spec(ctx, spec, reinterpret_cast<uintptr_t>(v), false);
    }

    static format_error format(basic_format_context<C>& ctx, basic_parse_context<C> parse_ctx, const format_value<C>& value) noexcept
    {
        return format_kind<format_pointer>(ctx, parse_ctx, value);
    }
};

template <typename C, typename T>
struct format_custom
{
    static format_error format(basic_format_context<C>& ctx, basic_parse_context<C> parse_ctx, const format_value<C>& value) noexcept
    {
        formatter<T, C> f;
        return f.parse(parse_ctx) ? f.format(ctx, *static_cast<const T*>(value.p)) : format_error::invalid_format;
    }
};

//==============================================================================
// kind of a type
//==============================================================================

// Maps T to its kind, and convert() to what that kind takes. No kind means that
// it is not a builtin type.

template <typename Kind, typename T>
struct kind_base
{
    using kind = Kind;
    using type = T;
};

template <typename T, typename C, typename = void>
struct kind_of
{
    using kind = void;
};

// clang-format off
template <typename T, typename C>
struct kind_of<T, C, VX_TRAITS_REQUIRES_TYPE(traits::is_integral<T>::value && !traits::is_char<T>::value && !traits::is_same<T, bool>::value)>
    : kind_base<
          typename traits::conditional<traits::is_signed<T>::value, format_signed<C>, format_unsigned<C>>::type,
          typename traits::conditional<traits::is_signed<T>::value, int64_t, uint64_t>::type>
// clang-format on
{
    static constexpr auto convert(T v) noexcept
    {
        return static_cast<typename kind_of::type>(v);
    }
};

template <typename C>
struct kind_of<bool, C> : kind_base<format_bool<C>, uint64_t>
{
    static constexpr uint64_t convert(bool v) noexcept
    {
        return v;
    }
};

template <typename T, typename C>
struct kind_of<T, C, VX_TRAITS_REQUIRES_TYPE(traits::is_char<T>::value)> : kind_base<format_character<C>, uint64_t>
{
    static constexpr uint64_t convert(T v) noexcept
    {
        static_assert(sizeof(T) <= sizeof(C), "a larger character type can't be written as a smaller one");
        return code_unit(v);
    }
};

template <typename T, typename C>
struct kind_of<T, C, VX_TRAITS_REQUIRES_TYPE(traits::is_floating_point<T>::value)> : kind_base<format_float<C, T>, T>
{
    static_assert((!traits::is_same<T, long double>::value), "long double is not supported");

    static constexpr T convert(T v) noexcept
    {
        return v;
    }
};

template <typename C>
struct kind_of<const C*, C> : kind_base<format_text<C>, str::basic_string_view<C>>
{
    static constexpr str::basic_string_view<C> convert(const C* s) noexcept
    {
        return { s, str::length(s) };
    }
};

template <typename C>
struct kind_of<C*, C> : kind_of<const C*, C>
{};

// An array may have unused space after the terminator, or no terminator.
template <typename C, size_t N>
struct kind_of<C[N], C> : kind_base<format_text<C>, str::basic_string_view<C>>
{
    static constexpr str::basic_string_view<C> convert(const C (&s)[N]) noexcept
    {
        const C* const end = str::find_n(s, N, C('\0'));
        return { s, end ? static_cast<size_t>(end - s) : N };
    }
};

template <typename S, typename C>
struct kind_of<S, C, VX_TRAITS_REQUIRES_TYPE(traits::is_string_of<S, C>::value)> : kind_base<format_text<C>, str::basic_string_view<C>>
{
    static constexpr str::basic_string_view<C> convert(const S& s) noexcept
    {
        return { s.data(), s.size() };
    }
};

// A pointer to another character type is more likely a mistake than an address.
template <typename T, typename C>
struct kind_of<T*, C, VX_TRAITS_REQUIRES_TYPE(!traits::is_char<T>::value && !traits::is_function<T>::value)> : kind_base<format_pointer<C>, const void*>
{
    static constexpr const void* convert(const volatile void* p) noexcept
    {
        return const_cast<const void*>(p);
    }
};

template <typename C>
struct kind_of<decltype(nullptr), C> : kind_base<format_pointer<C>, const void*>
{
    static constexpr const void* convert(decltype(nullptr)) noexcept
    {
        return nullptr;
    }
};

template <typename T, typename C>
struct is_builtin_format : traits::bool_constant<!traits::is_same<typename kind_of<T, C>::kind, void>::value>
{};

template <typename C, typename T>
constexpr format_arg<C> make_format_arg(const T& value) noexcept
{
    using U = typename traits::remove_cv<T>::type;

    if constexpr (is_builtin_format<U, C>::value)
    {
        using kind = kind_of<U, C>;
        return { format_value<C>(kind::convert(value)), &kind::kind::format };
    }
    else
    {
        static_assert(is_formattable<U, C>::value, "no formatter for this type");
        return { format_value<C>(static_cast<const void*>(mem::addressof(value))), &format_custom<C, U>::format };
    }
}

//==============================================================================
// format
//==============================================================================

template <typename C>
VX_NO_INLINE constexpr format_error format_to_context(
    basic_format_context<C>& ctx,
    const C* fmt,
    size_t fmt_size,
    const format_arg<C>* args,
    size_t arg_count) noexcept
{
    const C* p = fmt;
    const C* const end = fmt + fmt_size;
    field_indexer indexer;

    while (!ctx.truncated())
    {
        const C* const text = p;
        while (p != end && *p != C('{') && *p != C('}'))
        {
            ++p;
        }

        // the first of two braces is text, the second one gets skipped
        const bool escaped = end - p > 1 && p[0] == p[1];
        const size_t count = static_cast<size_t>(p - text) + escaped;
        if (count != 0)
        {
            ctx.append(text, count);
        }
        if (escaped)
        {
            p += 2;
            continue;
        }

        if (p == end)
        {
            break;
        }
        if (*p++ == C('}'))
        {
            return format_error::invalid_format;
        }

        replacement_field<C> field;
        format_error err = static_cast<format_error>(parse_replacement_field(p, end, indexer, arg_count, field));
        if (err == format_error::none)
        {
            const format_arg<C>& arg = args[field.index];
            err = arg.fn(ctx, { field.spec, field.spec_size }, arg.value);
        }
        if (err != format_error::none)
        {
            return err;
        }
    }

    return format_error::none;
}

template <typename C>
VX_NO_INLINE constexpr format_result format_to_buffer(C* out, size_t out_size, const C* fmt, size_t fmt_size, const format_arg<C>* args, size_t arg_count) noexcept
{
    basic_format_context<C> ctx = format_access::make(out, out_size);
    const format_error err = format_to_context(ctx, fmt, fmt_size, args, arg_count);
    return format_access::finish(ctx, err);
}

template <typename S, typename C>
VX_NO_INLINE format_result format_to_string(S& out, const C* fmt, size_t fmt_size, const format_arg<C>* args, size_t arg_count)
{
    basic_format_context<C> ctx = format_access::make_growing(out);
    const format_error err = format_to_context(ctx, fmt, fmt_size, args, arg_count);
    const format_result res = format_access::finish(ctx, err);

    // only ever gets smaller
    return str::try_resize_for_overwrite(out, res.count) == err::none ? res : format_result{ 0, format_error::allocation_failed };
}

template <typename C>
VX_NO_INLINE str::basic_string<C> format_new_string(const C* fmt, size_t fmt_size, const format_arg<C>* args, size_t arg_count)
{
    str::basic_string<C> out;
    format_to_string(out, fmt, fmt_size, args, arg_count);
    return out;
}

// The arguments of one call. Lives until the end of the full expression.
template <typename C, size_t N>
struct format_args
{
    format_arg<C> data[N];
};

template <typename C>
struct format_args<C, 0>
{
    static constexpr const format_arg<C>* data = nullptr;
};

template <typename C, typename... Args>
constexpr format_args<C, sizeof...(Args)> make_format_args(const Args&... args) noexcept
{
    if constexpr (sizeof...(Args) == 0)
    {
        return {};
    }
    else
    {
        return { { make_format_arg<C>(args)... } };
    }
}

} // namespace detail

//==============================================================================
// builtin formatters
//==============================================================================

// To derive from. format() doesn't go through these for the builtin types.
template <typename T, typename C>
struct formatter<T, C, VX_TRAITS_REQUIRES_TYPE(detail::is_builtin_format<T, C>::value)> : basic_format_spec<C>
{
private:

    using kind = detail::kind_of<T, C>;

public:

    constexpr bool parse(const basic_parse_context<C>& ctx) noexcept
    {
        return detail::parse_spec(ctx.data(), ctx.size(), static_cast<basic_format_spec<C>&>(*this), kind::kind::parts);
    }

    constexpr format_error format(basic_format_context<C>& ctx, const T& value) const noexcept
    {
        return kind::kind::write(ctx, *this, kind::convert(value));
    }
};

//==============================================================================
// format
//==============================================================================

// In every overload, text is a literal, a const C*, or any string type.

//------------------------------------------------------------------------------
// Into a buffer. Never allocates, never writes a terminator.
//------------------------------------------------------------------------------

// A format string given as a pointer needs its size. A literal never takes one:
// in format(buf, n, "{}", 2) the 2 is an argument.
template <typename C, typename Ptr, typename... Args, VX_REQUIRES(traits::is_char<C>::value && (traits::is_same<Ptr, const C*>::value || traits::is_same<Ptr, C*>::value))>
constexpr format_result format(C* out, size_t out_size, const Ptr& fmt, size_t fmt_size, const Args&... args) noexcept
{
    return detail::format_to_buffer<C>(out, out_size, fmt, fmt_size, detail::make_format_args<C>(args...).data, sizeof...(Args));
}

template <typename C, typename Text, typename... Args, VX_REQUIRES(detail::is_sized_text_of<Text, C>::value)>
constexpr format_result format(C* out, size_t out_size, Text&& fmt, const Args&... args) noexcept
{
    const auto f = detail::text_arg<Text>::get(fmt);
    return detail::format_to_buffer<C>(out, out_size, f.data(), f.size(), detail::make_format_args<C>(args...).data, sizeof...(Args));
}

template <typename C, size_t N, typename Text, typename... Args, VX_REQUIRES(detail::is_sized_text_of<Text, C>::value)>
constexpr format_result format(C (&out)[N], Text&& fmt, const Args&... args) noexcept
{
    const auto f = detail::text_arg<Text>::get(fmt);
    return detail::format_to_buffer<C>(out, N, f.data(), f.size(), detail::make_format_args<C>(args...).data, sizeof...(Args));
}

//------------------------------------------------------------------------------
// Into an existing string, replacing what it holds. The arguments must not
// refer to that string.
//------------------------------------------------------------------------------

template <typename Text, typename S, typename... Args, VX_REQUIRES(traits::is_mutable_string_like<S>::value&& traits::is_same<detail::text_char_t<Text>, typename S::value_type>::value)>
format_result format_string(Text&& fmt, S& out, const Args&... args)
{
    using C = typename S::value_type;
    const auto f = detail::text_arg<Text>::get(fmt);
    return detail::format_to_string<S, C>(out, f.data(), f.size(), detail::make_format_args<C>(args...).data, sizeof...(Args));
}

//------------------------------------------------------------------------------
// As a new string. An error leaves what was written up to that point.
//------------------------------------------------------------------------------

template <typename Text, typename... Args, VX_REQUIRES(detail::text_arg<Text>::valid)>
str::basic_string<detail::text_char_t<Text>> format(Text&& fmt, const Args&... args)
{
    using C = detail::text_char_t<Text>;
    const auto f = detail::text_arg<Text>::get(fmt);
    return detail::format_new_string<C>(f.data(), f.size(), detail::make_format_args<C>(args...).data, sizeof...(Args));
}

//------------------------------------------------------------------------------
// A single value, the same as "{}"
//------------------------------------------------------------------------------

template <typename C, typename T, VX_REQUIRES(traits::is_char<C>::value)>
constexpr format_result format_simple(C* out, size_t out_size, const T& value) noexcept
{
    auto ctx = detail::format_access::make(out, out_size);
    const detail::format_arg<C> arg = detail::make_format_arg<C>(value);
    return detail::format_access::finish(ctx, arg.fn(ctx, { nullptr, 0 }, arg.value));
}

template <typename S, typename T, VX_REQUIRES(traits::is_mutable_string_like<S>::value)>
format_result format_simple(S& out, const T& value)
{
    using C = typename S::value_type;
    constexpr C fmt[] = { C('{'), C('}') };
    const detail::format_arg<C> arg = detail::make_format_arg<C>(value);
    return detail::format_to_string<S, C>(out, fmt, 2, &arg, 1);
}

template <typename C, typename T, VX_REQUIRES(traits::is_char<C>::value)>
str::basic_string<C> format_simple_as(const T& value)
{
    str::basic_string<C> out;
    format_simple(out, value);
    return out;
}

template <typename T>
str::basic_string<char> format_simple(const T& value)
{
    return format_simple_as<char>(value);
}

} // namespace fmt
} // namespace vx
