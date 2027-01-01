#pragma once

#include "vertex/config/attributes.hpp"
#include "vertex/core/error/assert.hpp"
#include "vertex/core/hex.hpp"
#include "vertex/core/memory.hpp"
#include "vertex/core/memory/addressof.hpp"
#include "vertex/core/requires.hpp"
#include "vertex/core/string/character.hpp"
#include "vertex/core/string/cstring.hpp"
#include "vertex/core/string/string_view.hpp"
#include "vertex/core/string_convert/_common/convert_helpers.hpp"
#include "vertex/core/traits/conditional.hpp"
#include "vertex/core/traits/is_array.hpp"
#include "vertex/core/traits/is_character.hpp"
#include "vertex/core/traits/is_const.hpp"
#include "vertex/core/traits/is_floating_point.hpp"
#include "vertex/core/traits/is_function.hpp"
#include "vertex/core/traits/is_integral.hpp"
#include "vertex/core/traits/is_pointer.hpp"
#include "vertex/core/traits/is_same.hpp"
#include "vertex/core/traits/is_signed.hpp"
#include "vertex/core/traits/make_unsigned.hpp"
#include "vertex/core/traits/make_void.hpp"
#include "vertex/core/traits/remove_cv.hpp"
#include "vertex/core/traits/remove_cv_ref.hpp"
#include "vertex/core/traits/remove_reference.hpp"
#include "vertex/core/traits/string_traits.hpp"
#include "vertex/core/types.hpp"

// What format.hpp and scan.hpp share: the replacement field syntax, the format
// specification, and the escapes of the '?' type.
//
// Options. Define them the same way in every file of a program:
//
//   VX_FORMAT_ESCAPED_SUPPORT
//       Adds the '?' type, for quoted and escaped strings and characters.
//
//   VX_FORMAT_DISABLE_FORMAT_STRING_CHECKS
//       Asserts that format strings are valid instead of returning an error.
//       Saves a little code. An invalid format string is undefined behavior
//       then, so every one of them has to come from the program itself.

#if !defined(VX_FORMAT_DISABLE_FORMAT_STRING_CHECKS)
    #define VX_DETAIL_FORMAT_CHECK(cond) \
        do \
        { \
            if (VX_UNLIKELY(!(cond))) \
            { \
                return false; \
            } \
        } while (false)
#else
    // cond does work that is needed either way
    #define VX_DETAIL_FORMAT_CHECK(cond) \
        do \
        { \
            const bool format_check_ok = (cond); \
            VX_ASSERT(format_check_ok); \
            VX_UNUSED(format_check_ok); \
        } while (false)
#endif

namespace vx {
namespace fmt {

//==============================================================================
// format specification
//==============================================================================

enum class alignment : char
{
    none = 0,
    left = '<',
    right = '>',
    center = '^'
};

enum class sign_option : char
{
    none = 0,
    force = '+',
    space = ' '
};

// [fill][alignment][sign][#][0][width][.precision][type]
//
// One struct holds the options of every type. Which of them may be given depends
// on the function that parses it, the others keep their defaults.
template <typename C>
struct basic_format_spec
{
    C fill = C(' ');
    C type = C('\0');
    alignment align = alignment::none;
    sign_option sign = sign_option::none;
    bool alternate = false;
    bool zero_pad = false;
    bool has_precision = false;
    uint32_t width = 0;
    uint32_t precision = 0;
};

template <typename C>
using basic_string_format_spec = basic_format_spec<C>;

template <typename C>
using basic_integer_format_spec = basic_format_spec<C>;

template <typename C>
using basic_float_format_spec = basic_format_spec<C>;

template <typename C>
using basic_scan_spec = basic_format_spec<C>;

namespace detail {

// Largest width, precision and index. Anything above is an invalid format, so
// that sums of sizes can't overflow.
inline constexpr uint32_t max_format_number = 0x7FFFFFFF;

// Reads digits and moves p past them. False if the number is too large. No digits
// at all gives 0 and leaves p where it is.
template <typename C>
constexpr bool parse_format_number(const C*& p, const C* end, uint32_t& value) noexcept
{
    uint64_t result = 0;

    for (; p != end; ++p)
    {
        const uint32_t digit = static_cast<uint32_t>(*p) - '0';
        if (digit >= 10)
        {
            break;
        }

        result = result * 10 + digit;
        VX_DETAIL_FORMAT_CHECK(result <= max_format_number);
    }

    value = static_cast<uint32_t>(result);
    return true;
}

template <typename C>
constexpr bool is_alignment(C c) noexcept
{
    return c == C('<') || c == C('>') || c == C('^');
}

// Parts of a specification that only some types take.
enum : uint32_t
{
    spec_basic = 0,
    spec_numeric = 1, // sign, '#' and '0'
    spec_precision = 2
};

// [p, p + size) is what comes after the ':'. Empty is valid, and leaves the
// defaults. The type is not checked, except that it is a single character.
template <typename C>
VX_NO_INLINE constexpr bool parse_spec(const C* p, size_t size, basic_format_spec<C>& spec, uint32_t parts) noexcept
{
    const C* const end = p + size;

    if (size > 1 && is_alignment(p[1]))
    {
        spec.fill = p[0];
        spec.align = static_cast<alignment>(p[1]);
        p += 2;
    }
    else if (size != 0 && is_alignment(p[0]))
    {
        spec.align = static_cast<alignment>(p[0]);
        ++p;
    }

    if (parts & spec_numeric)
    {
        if (p != end && (*p == C('+') || *p == C(' ')))
        {
            spec.sign = static_cast<sign_option>(*p++);
        }
        if (p != end && *p == C('#'))
        {
            spec.alternate = true;
            ++p;
        }
        if (p != end && *p == C('0'))
        {
            spec.zero_pad = true;
            ++p;
        }
    }
    else if (parts == spec_basic)
    {
        // otherwise these would pass as the type or as part of the width
        VX_DETAIL_FORMAT_CHECK(p == end || !(*p == C('+') || *p == C(' ') || *p == C('#') || *p == C('0')));
    }

    const C* const width = p;
    VX_DETAIL_FORMAT_CHECK(parse_format_number(p, end, spec.width));
    VX_DETAIL_FORMAT_CHECK(p == width || spec.width != 0);

    if ((parts & spec_precision) && p != end && *p == C('.'))
    {
        const C* const precision = ++p;
        VX_DETAIL_FORMAT_CHECK(parse_format_number(p, end, spec.precision));
        VX_DETAIL_FORMAT_CHECK(p != precision);
        spec.has_precision = true;
    }

    if (p != end)
    {
        spec.type = *p++;
    }

    VX_DETAIL_FORMAT_CHECK(p == end);
    return true;
}

} // namespace detail

//==============================================================================
// parse context
//==============================================================================

// The specification of one replacement field: what is between ':' and '}', or
// nothing for "{}". Passed to parse() of a formatter or scanner.
template <typename C>
class basic_parse_context
{
public:

    constexpr basic_parse_context(const C* data, size_t size) noexcept
        : m_data(data), m_size(size)
    {}

    constexpr const C* data() const noexcept
    {
        return m_data;
    }

    constexpr size_t size() const noexcept
    {
        return m_size;
    }

    // Each returns false if the specification is not valid. Checking that the type
    // is one that you support is up to you.

    // [fill][alignment][width][type]
    constexpr bool parse_basic_spec(basic_format_spec<C>& spec) const noexcept
    {
        return m_size == 0 || detail::parse_spec(m_data, m_size, spec, detail::spec_basic);
    }

    // [fill][alignment][width][.precision][type]
    constexpr bool parse_basic_string_spec(basic_format_spec<C>& spec) const noexcept
    {
        return m_size == 0 || detail::parse_spec(m_data, m_size, spec, detail::spec_precision);
    }

    // [fill][alignment][sign][#][0][width][type]
    constexpr bool parse_basic_integer_spec(basic_format_spec<C>& spec) const noexcept
    {
        return m_size == 0 || detail::parse_spec(m_data, m_size, spec, detail::spec_numeric);
    }

    // [fill][alignment][sign][#][0][width][.precision][type]
    constexpr bool parse_basic_float_spec(basic_format_spec<C>& spec) const noexcept
    {
        return m_size == 0 || detail::parse_spec(m_data, m_size, spec, detail::spec_numeric | detail::spec_precision);
    }

private:

    const C* m_data;
    size_t m_size;
};

using parse_context = basic_parse_context<char>;

//==============================================================================
// replacement fields
//==============================================================================

namespace detail {

// Values of the errors that format_error and scan_error have in common.
enum class field_error
{
    none = 0,
    invalid_format = 2,
    invalid_argument = 3,
    index_mode_mismatch = 4
};

template <typename C>
struct replacement_field
{
    const C* spec = nullptr;
    size_t spec_size = 0;
    size_t index = 0;
};

// Keeps track of automatic and manual numbering, which can't be mixed.
struct field_indexer
{
    // number of automatic fields so far, or -1 once there was a manual one
    int next = 0;
};

// [index][:spec]} with p just past the '{'. Returns false if it is malformed.
template <typename C>
constexpr bool split_replacement_field(const C*& p, const C* end, replacement_field<C>& field, bool& has_index) noexcept
{
    const C* const digits = p;
    uint32_t index = 0;
    VX_DETAIL_FORMAT_CHECK(parse_format_number(p, end, index));
    field.index = index;
    has_index = p != digits;

    if (p != end && *p == C(':'))
    {
        field.spec = ++p;
        while (p != end && *p != C('}'))
        {
            ++p;
        }
        field.spec_size = static_cast<size_t>(p - field.spec);
    }

    VX_DETAIL_FORMAT_CHECK(p != end && *p == C('}'));
    ++p;
    return true;
}

template <typename C>
constexpr field_error parse_replacement_field(const C*& p, const C* end, field_indexer& indexer, size_t arg_count, replacement_field<C>& field) noexcept
{
    bool has_index = false;
    if (!split_replacement_field(p, end, field, has_index))
    {
        return field_error::invalid_format;
    }

    if (has_index ? indexer.next > 0 : indexer.next < 0)
    {
        return field_error::index_mode_mismatch;
    }

    if (has_index)
    {
        indexer.next = -1;
    }
    else
    {
        field.index = static_cast<size_t>(indexer.next++);
    }

    return field.index < arg_count ? field_error::none : field_error::invalid_argument;
}

//==============================================================================
// types
//==============================================================================

// Base for an integer type character, or 0 if it isn't one.
template <typename C>
constexpr uint32_t integer_base(C type) noexcept
{
    switch (type)
    {
        case C('\0'):
        case C('d'): return 10;
        case C('x'):
        case C('X'): return 16;
        case C('o'): return 8;
        case C('b'):
        case C('B'): return 2;
        default: return 0;
    }
}

// False if it isn't a floating point type character.
template <typename C>
constexpr bool parse_float_format(C type, strconv::float_format& format) noexcept
{
    const C lower = type ? str::ascii::to_lower(type) : C('g');
    format = static_cast<strconv::float_format>(static_cast<char>(lower));
    return lower == C('g') || lower == C('f') || lower == C('e') || lower == C('a');
}

// The value of a character as a number. Never negative, whatever the sign of C.
template <typename C>
constexpr uint32_t code_unit(C c) noexcept
{
    return static_cast<uint32_t>(static_cast<typename traits::make_unsigned<C>::type>(c));
}

template <typename C>
struct boolean_text
{
    static constexpr C true_text[] = { C('t'), C('r'), C('u'), C('e') };
    static constexpr C false_text[] = { C('f'), C('a'), C('l'), C('s'), C('e') };
};

//==============================================================================
// escapes
//==============================================================================

#if defined(VX_FORMAT_ESCAPED_SUPPORT)

// Writes c without quotes, as an escape if it needs one. out has to have room for
// 4 characters. Returns how many were written. quote is the character that the
// text is quoted with, the only one of the two kinds that gets escaped.
template <typename C>
constexpr size_t escape_char_body(const C c, const C quote, C* out) noexcept
{
    switch (c)
    {
        case C('\\'):
        {
            out[0] = C('\\');
            out[1] = C('\\');
            return 2;
        }
        case C('\n'):
        {
            out[0] = C('\\');
            out[1] = C('n');
            return 2;
        }
        case C('\t'):
        {
            out[0] = C('\\');
            out[1] = C('t');
            return 2;
        }
        case C('\r'):
        {
            out[0] = C('\\');
            out[1] = C('r');
            return 2;
        }
        case C('\0'):
        {
            out[0] = C('\\');
            out[1] = C('0');
            return 2;
        }
        default:
        {
            if (c == quote)
            {
                out[0] = C('\\');
                out[1] = quote;
                return 2;
            }

            if (c >= C(0x20) && c < C(0x7f))
            {
                out[0] = c;
                return 1;
            }

            // wide characters that don't fit in \xHH are kept as they are
            if (static_cast<uint32_t>(static_cast<typename traits::make_unsigned<C>::type>(c)) > 0xFF)
            {
                out[0] = c;
                return 1;
            }

            // \xHH: everything else outside of printable ASCII
            const unsigned char byte = static_cast<unsigned char>(c);
            out[0] = C('\\');
            out[1] = C('x');
            out[2] = hex::digit<C>(byte >> 4);
            out[3] = hex::digit<C>(byte & 0xF);
            return 4;
        }
    }
}

// Decodes one escape, where data starts after the backslash. Returns how many
// characters it took, or 0 if it is not valid.
template <typename C>
constexpr size_t unescape_char_body(const C* data, size_t size, C& out) noexcept
{
    if (size == 0)
    {
        return 0;
    }

    switch (data[0])
    {
        case C('\\'):
        {
            out = C('\\');
            return 1;
        }
        case C('\''):
        {
            out = C('\'');
            return 1;
        }
        case C('"'):
        {
            out = C('"');
            return 1;
        }
        case C('n'):
        {
            out = C('\n');
            return 1;
        }
        case C('t'):
        {
            out = C('\t');
            return 1;
        }
        case C('r'):
        {
            out = C('\r');
            return 1;
        }
        case C('0'):
        {
            out = C('\0');
            return 1;
        }
        case C('x'):
        {
            if (size < 3)
            {
                return 0;
            }

            const auto hi = hex::value(data[1]);
            const auto lo = hex::value(data[2]);

            if (hi == hex::invalid_value || lo == hex::invalid_value)
            {
                return 0;
            }

            out = static_cast<C>((hi << 4) | lo);
            return 3;
        }
        default:
        {
            return 0;
        }
    }
}

#endif // VX_FORMAT_ESCAPED_SUPPORT

//==============================================================================
// text arguments
//==============================================================================

// An array is text up to the terminator. It can have unused space after that, or no terminator.
template <typename C, size_t N>
constexpr str::basic_string_view<C> view_of_array(const C (&s)[N]) noexcept
{
    const C* const end = str::find_n(s, N, C('\0'));
    return { s, end ? static_cast<size_t>(end - s) : N };
}

// A format string or an input can be a literal, a const C* (null terminated) or
// any string type. text_view_of gives its character type and turns it into a view.
//
// A mutable C* or C[N] is not accepted as text. Those are output buffers, and
// taking them for a format string would make the overloads ambiguous.

template <typename T, typename = void>
struct text_view_of
{
    static constexpr bool valid = false;
    using char_type = void;
};

template <typename C>
struct text_view_of<const C*, VX_TRAITS_REQUIRES_TYPE(traits::is_char<C>::value)>
{
    static constexpr bool valid = true;
    using char_type = C;

    static constexpr str::basic_string_view<C> get(const C* s) noexcept
    {
        return { s, str::length(s) };
    }
};

// string literals and other arrays
template <typename C, size_t N>
struct text_view_of<const C[N], VX_TRAITS_REQUIRES_TYPE(traits::is_char<C>::value)>
{
    static constexpr bool valid = true;
    using char_type = C;

    static constexpr str::basic_string_view<C> get(const C (&s)[N]) noexcept
    {
        return view_of_array(s);
    }
};

template <typename S>
struct text_view_of<S, VX_TRAITS_REQUIRES_TYPE(traits::is_string_like<S>::value && !traits::is_const<S>::value)>
{
    static constexpr bool valid = true;
    using char_type = typename S::value_type;

    static constexpr str::basic_string_view<char_type> get(const S& s) noexcept
    {
        return { s.data(), s.size() };
    }
};

// T is what a forwarding reference deduced, so const is still visible. It only
// matters for arrays: for everything else the const of the argument is dropped.
template <typename T>
using text_arg = text_view_of<typename traits::conditional<
    traits::is_array<typename traits::remove_reference<T>::type>::value,
    typename traits::remove_reference<T>::type,
    typename traits::remove_cv<typename traits::remove_reference<T>::type>::type>::type>;

template <typename T>
using text_char_t = typename text_arg<T>::char_type;

// Text that knows its size, so anything but a const C*.
// clang-format off
template <typename T, typename C>
struct is_sized_text_of : traits::bool_constant<
    traits::is_same<text_char_t<T>, C>::value &&
    !traits::is_pointer<typename traits::remove_reference<T>::type>::value>
{};
// clang-format on

} // namespace detail

} // namespace fmt
} // namespace vx
