// Tests for vx::fmt::scan. See test_base.hpp for how the cases work.
//
// Run one group with --filter, e.g. --filter scan_float.

#include <cmath>
#include <limits>

#define VX_FORMAT_ESCAPED_SUPPORT
#define VX_STRING_CONVERT_IND_NAN_SUPPORT
#define VX_STRING_CONVERT_SNAN_SUPPORT

#include "vertex/core/format/format.hpp"
#include "vertex/core/format/scan.hpp"
#include "vertex_test/core/format/test_base.hpp"

const char* const vx::test::case_file = __FILE__;

using namespace vx;
using namespace vx::test;
using fmt::scan_error;

constexpr scan_error se_none = scan_error::none;
constexpr scan_error se_end = scan_error::end_of_input;
constexpr scan_error se_format = scan_error::invalid_format;
constexpr scan_error se_argument = scan_error::invalid_argument;
constexpr scan_error se_field = scan_error::invalid_scanned_field;
constexpr scan_error se_range = scan_error::result_out_of_range;
constexpr scan_error se_index_mode = scan_error::index_mode_mismatch;

//==============================================================================
// custom type
//==============================================================================

namespace vx {
namespace fmt {

// "{x,y}", with the fill, alignment, width and type of a basic spec
template <typename C>
struct scanner<point, C> : basic_scanner<point, C>
{
private:

    static scan_error scan_int(basic_scan_context<C>& ctx, int& out) noexcept
    {
        const strconv::from_string_result res = strconv::parse_integer(ctx.in(), ctx.remaining(), out);
        ctx.consume(res.count);

        return res.err == strconv::from_string_error::none ? scan_error::none
            : res.err == strconv::from_string_error::out_of_range ? scan_error::result_out_of_range
            : scan_error::invalid_scanned_field;
    }

public:

    constexpr bool parse(const basic_parse_context<C>& ctx) noexcept
    {
        return ctx.parse_basic_spec(*this) && (this->type == C('\0') || this->type == C('p'));
    }

    scan_error scan_field(basic_scan_context<C>& ctx, point& value) const noexcept
    {
        return ctx.scan_field(*this, value, alignment::right);
    }

    scan_error scan(basic_scan_context<C>& ctx, point& value) const noexcept
    {
        if (this->width == 0)
        {
            ctx.consume_whitespace();
        }

        constexpr C marks[] = { C('{'), C(','), C('}') };
        int numbers[2] = {};

        for (size_t i = 0; i < 3; ++i)
        {
            if (!ctx.consume_character(marks[i]))
            {
                return scan_error::invalid_scanned_field;
            }
            if (i < 2)
            {
                const scan_error err = scan_int(ctx, numbers[i]);
                if (err != scan_error::none)
                {
                    return err;
                }
            }
        }

        value = { numbers[0], numbers[1] };
        return scan_error::none;
    }
};

} // namespace fmt
} // namespace vx

//==============================================================================
// helpers
//==============================================================================

namespace {

const char* name_of(scan_error e)
{
    switch (e)
    {
        case scan_error::none: return "none";
        case scan_error::end_of_input: return "end_of_input";
        case scan_error::invalid_format: return "invalid_format";
        case scan_error::invalid_argument: return "invalid_argument";
        case scan_error::invalid_scanned_field: return "invalid_scanned_field";
        case scan_error::result_out_of_range: return "result_out_of_range";
        case scan_error::index_mode_mismatch: return "index_mode_mismatch";
    }
    return "?";
}

// string_view in a case stands for a view in the character type of the test
template <typename C, typename T>
struct scanned
{
    using type = T;
};

template <typename C>
struct scanned<C, string_view>
{
    using type = str::basic_string_view<C>;
};

template <typename T>
bool equal(const T& a, const T& b)
{
    if constexpr (std::is_floating_point<T>::value)
    {
        return (std::isnan(a) && std::isnan(b)) || (a == b && std::signbit(a) == std::signbit(b));
    }
    else
    {
        return a == b;
    }
}

template <typename C>
bool equal_text(const str::basic_string_view<C>& got, const string_view& expected)
{
    bool same = got.size() == expected.size();
    for (size_t i = 0; same && i < got.size(); ++i)
    {
        same = got[i] == static_cast<C>(static_cast<unsigned char>(expected[i]));
    }
    return same;
}

template <typename T>
std::string show_value(const T& value)
{
    if constexpr (std::is_arithmetic<T>::value)
    {
        return std::to_string(value);
    }
    else if constexpr (std::is_same<T, point>::value)
    {
        return "{" + std::to_string(value.x) + "," + std::to_string(value.y) + "}";
    }
    else if constexpr (std::is_pointer<T>::value)
    {
        return std::to_string(reinterpret_cast<uintptr_t>(value));
    }
    else
    {
        return show(value);
    }
}

template <typename C, typename... Args>
struct scan_cases
{
    using values = std::tuple<typename scanned<C, Args>::type...>;

    // count is the number of characters read
    void ok(text in, text fmt, size_t count) const
    {
        values got{};
        check(in, fmt, se_none, count, got);
    }

    void ok(text in, text fmt, size_t count, const Args&... expected) const
    {
        values got{};
        if (check(in, fmt, se_none, count, got))
        {
            compare(in, fmt, got, std::tuple<const Args&...>(expected...), std::index_sequence_for<Args...>{});
        }
    }

    void fails(text in, text fmt, scan_error expected) const
    {
        values got{};
        check(in, fmt, expected, static_cast<size_t>(-1), got);
    }

private:

    // the copies live as long as the tester, because scanned views point into them
    bool check(text in, text fmt, scan_error expected, size_t count, values& got) const
    {
        m_in = std::make_unique<exact_copy<C>>(in.as<C>());
        const exact_copy<C> f(fmt.as<C>());

        const fmt::scan_result res = std::apply(
            [&](auto&... args) { return fmt::scan(m_in->data(), m_in->size(), f.data(), f.size(), args...); }, got);

        if (res.err != expected || (expected == se_none && res.count != count) || res.count > in.size)
        {
            report(fmt.line, "scan " + show(in.data, in.size) + " with " + show(fmt.data, fmt.size),
                name_of(expected) + (expected == se_none ? " count " + std::to_string(count) : std::string()),
                name_of(res.err) + (" count " + std::to_string(res.count)));
            return false;
        }

        // whatever happened, a view must stay inside of the input
        std::apply([&](const auto&... args) { (check_view(fmt, args), ...); }, got);
        return true;
    }

    template <typename T>
    void check_view(text fmt, const T& value) const
    {
        if constexpr (std::is_same<T, str::basic_string_view<C>>::value)
        {
            const C* const end = m_in->data() + m_in->size();
            if (value.size() != 0 && (value.data() < m_in->data() || value.data() + value.size() > end))
            {
                report(fmt.line, "scan with " + show(fmt.data, fmt.size), "a view inside of the input", "one that leaves it");
            }
        }
    }

    template <typename Expected, size_t... I>
    void compare(text in, text fmt, const values& got, const Expected& expected, std::index_sequence<I...>) const
    {
        (compare_one(in, fmt, std::get<I>(got), std::get<I>(expected)), ...);
    }

    template <typename T, typename E>
    void compare_one(text in, text fmt, const T& got, const E& expected) const
    {
        bool same = false;
        if constexpr (std::is_same<E, string_view>::value)
        {
            same = equal_text(got, expected);
        }
        else
        {
            same = equal(got, expected);
        }

        if (!same)
        {
            report(fmt.line, "scan " + show(in.data, in.size) + " with " + show(fmt.data, fmt.size), show_value(expected), show_value(got));
        }
    }

    mutable std::unique_ptr<exact_copy<C>> m_in;
};

} // namespace

#define EXPECT(...) VX_SOFT_CHECK(__VA_ARGS__)

//==============================================================================
// the scan string
//==============================================================================

template <typename C>
void syntax_cases()
{
    const scan_cases<C, int> t;

    // empty
    t.ok("", "", 0);
    t.ok("42", "", 0);
    t.fails("", "42", se_end);
    t.fails("", " \n\t242", se_end);
    t.ok("", " \n\t", 0);

    // escaped braces
    t.ok("{", "{{", 1);
    t.ok("}", "}}", 1);
    t.ok("{}", "{{}}", 2);
    t.ok("{42}", "{{{}}}", 4, 42);
    t.ok("{42", "{{{}", 3, 42);
    t.ok("42}", "{}}}", 3, 42);

    // bad format
    t.fails("{", "{{{", se_format);
    t.fails("}", "}}}", se_format);
    t.fails("42", "{0", se_format);
    t.fails("42", "{0:", se_format);
    t.fails("42", "{:", se_format);
    t.fails("42", "{0}}", se_format);
    t.fails("42", "{}}", se_format);
    t.fails("42", "{-1}", se_format);
    t.fails("42", "{+1}", se_format);
    t.fails("42", "{a}", se_format);
    t.fails("42", "{1a}", se_format);
    t.fails("42", "{::}", se_format);
    t.fails("42", "{0::}", se_format);
    t.fails("42", "{0:x:}", se_format);
    t.fails("42", "{0:x}}", se_format);
    t.fails("42", "{999999999999999999999999999999}", se_format);

    // Fill requires an alignment specifier.
    t.fails("42", "{:*}", se_format);

    // valid cases
    t.ok("42", "{}", 2, 42);
    t.ok(" \n\t42\t\n ", "{}", 5, 42);
    t.ok("42", " \n\t{}\t\n ", 2, 42);
}

VX_TEST_CASE(scan_syntax)
{
    VX_TEST_FOR_ALL_CHARS(syntax_cases);
}

template <typename C>
void indexing_cases()
{
    {
        const scan_cases<C, int> t;

        // argument index errors
        t.fails("42", "{} {}", se_end);
        t.fails("42", "{1}", se_argument);
        t.fails("42", "{42}", se_argument);

        // mismatched auto/manual indexing
        t.fails("42 43", "{} {0}", se_index_mode);
        t.fails("42 43", "{0} {}", se_index_mode);
    }

    {
        const scan_cases<C, int, string_view> t;

        t.ok("1 2", "{}{}", 3, 1, "2");
        t.ok("1 2", "{} {}", 3, 1, "2");
        t.ok("2 1", "{1}{0}", 3, 1, "2");
        t.ok("2 1 2", "{1}{1}{0}", 5, 2, "1");
    }
}

VX_TEST_CASE(scan_indexing)
{
    VX_TEST_FOR_ALL_CHARS(indexing_cases);
}

template <typename C>
void alignment_cases()
{
    const scan_cases<C, int> t;

    // width, alignment, padding
    t.ok("12345", "{:1}", 1, 1);
    t.ok("12345", "{:2}", 2, 12);
    t.ok("12345", "{:3}", 3, 123);
    t.ok("12345", "{:5}", 5, 12345);
    t.ok("42", "{:2}", 2, 42);

    // Invalid width specifications.
    t.fails("123", "{:0}", se_format);
    t.fails("123", "{:-1}", se_format);
    t.fails("123", "{:*3}", se_format);

    // Shortfall with and without remaining input.
    t.fails("123", "{:10}", se_end);
    t.fails("123abc", "{:6}", se_field);

    t.ok("   42", "{:5}", 5, 42);

    // Padding consumes the field before the value.
    t.fails("   12345", "{:2}", se_field);
    t.fails("   12345", "{:3}", se_field);
    t.fails("   ", "{:3}", se_end);

    t.ok("***42", "{:*>5}", 5, 42);

    // Width truncates into the value.
    t.ok("***42", "{:*>4}", 4, 4);

    // Missing required padding.
    t.fails("42xxx", "{:*>5}", se_field);
    t.fails("42", "{:*>5}", se_end);

    t.ok("42***", "{:*<5}", 5, 42);

    // Missing required padding.
    t.fails("42*xxx", "{:*<5}", se_field);
    t.fails("42*", "{:*<5}", se_end);

    t.ok("**42**", "{:*^6}", 6, 42);

    // Odd padding puts the extra character on the right.
    t.ok("*42**", "{:*^5}", 5, 42);

    // Center alignment requires the expected split.
    t.fails("**42*", "{:*^5}", se_field);
    t.fails("**42*", "{:*^6}", se_end);
    t.ok("42", "{:*^2}", 2, 42);

    t.ok("**-42**", "{:*^7}", 7, -42);
    t.ok("***-42", "{:*>6}", 6, -42);
    t.ok("-42***", "{:*<6}", 6, -42);

    t.ok("0x2abc", "{:4x}", 4, 0x2a);
    t.ok("**0x2a***", "{:*^9x}", 9, 0x2a);

    // alignment without width (unbounded)
    // Left/right consume any amount of fill.
    t.ok("***42", "{:*>}", 5, 42);
    t.ok("42***", "{:*<}", 5, 42);
    t.ok("42", "{:*>}", 2, 42);
    t.ok("42", "{:*<}", 2, 42);
    t.ok("***42xyz", "{:*>}", 5, 42);
    t.ok("42**x", "{:*<}", 4, 42);

    // Center requires balanced padding.
    t.ok("*42*", "{:*^}", 4, 42);
    t.ok("42", "{:*^}", 2, 42);
    t.fails("**42", "{:*^}", se_end);
    t.fails("**42*", "{:*^}", se_end);
    t.ok("   42", "{:>}", 5, 42);
    t.ok("42   ", "{:<}", 5, 42);
    t.ok(" 42 ", "{:^}", 4, 42);
    t.ok("*-42*", "{:*^}", 5, -42);
    t.ok("***0x2a", "{:*>x}", 7, 0x2a);
}

VX_TEST_CASE(scan_alignment)
{
    VX_TEST_FOR_ALL_CHARS(alignment_cases);
}

//==============================================================================
// integers
//==============================================================================

template <typename C>
void integer_cases()
{
    const scan_cases<C, int> t;

    // whitespace skipping
    t.ok("42", "{}", 2, 42);
    t.ok(" 42", "{}", 3, 42);
    t.ok("\t42", "{}", 3, 42);
    t.ok("\n42", "{}", 3, 42);
    t.ok(" \t\n42", "{}", 5, 42);

    // stop at first invalid digit
    t.ok("42abc", "{}", 2, 42);
    t.ok(" 42xyz", "{}", 3, 42);
    t.ok("+42xyz", "{}", 3, 42);
    t.ok("-42xyz", "{}", 3, -42);
    t.ok("1010102", "{:b}", 6, 42);
    t.ok("529", "{:o}", 2, 42);
    t.ok("2ag", "{:x}", 2, 42);

    // base 10
    t.ok("42", "{}", 2, 42);
    t.ok("42", "{:d}", 2, 42);
    t.ok("-42", "{:d}", 3, -42);
    t.ok("+42", "{:d}", 3, 42); // '+' always allowed
    t.ok("0", "{:d}", 1, 0);

    // base 2
    t.ok("101010", "{:b}", 6, 42);
    t.ok("101010", "{:B}", 6, 42);
    t.ok("+101010", "{:b}", 7, 42);
    t.ok("-101010", "{:B}", 7, -42);
    t.ok("0b101010", "{:b}", 8, 42);
    t.ok("0B101010", "{:B}", 8, 42);
    t.ok("+0b101010", "{:b}", 9, 42);
    t.ok("-0B101010", "{:B}", 9, -42);
    t.ok("-0B101010", "{:B}", 9, -42);

    // base 8
    t.ok("52", "{:o}", 2, 42);
    t.ok("+52", "{:o}", 3, 42);
    t.ok("052", "{:o}", 3, 42);
    t.ok("+052", "{:o}", 4, 42);
    t.ok("-052", "{:o}", 4, -42);
    t.fails("52", "{:O}", se_format);

    // base 16
    t.ok("2a", "{:x}", 2, 42);
    t.ok("2A", "{:X}", 2, 42);
    t.ok("+2a", "{:x}", 3, 42);
    t.ok("-2A", "{:X}", 3, -42);
    t.ok("0x2a", "{:x}", 4, 42);
    t.ok("0X2A", "{:X}", 4, 42);
    t.ok("+0x2a", "{:x}", 5, 42);
    t.ok("-0X2A", "{:X}", 5, -42);

    // hex is case-insensitive
    t.ok("0x0aF", "{:x}", 5, 175);

    // default alignment (right)
    t.ok("    42", "{:6}", 6, 42);
    t.fails("42    ", "{:6}", se_field);
    t.ok("    42", "{:6d}", 6, 42);
    t.fails("42    ", "{:6d}", se_field);
    t.ok(" 101010", "{:7b}", 7, 42);
    t.fails("101010 ", "{:7B}", se_field);
    t.ok(" 101010", "{:7b}", 7, 42);
    t.fails("101010 ", "{:7b}", se_field);
    t.ok("    52", "{:6o}", 6, 42);
    t.fails("52    ", "{:6o}", se_field);
    t.ok("  0x2a", "{:6x}", 6, 42);
    t.fails("0x2a  ", "{:6x}", se_field);
    t.ok("  0X2A", "{:6X}", 6, 42);
    t.fails("0X2A  ", "{:6X}", se_field);

    // character type
    t.ok("A", "{:c}", 1, 'A');

    // character type does not shave whitespace
    t.ok("   A", "{:c}", 1, ' ');

    // character type is default left aligned (correct order: width before type)
    t.ok("A     ", "{:6c}", 6, 'A');
    t.fails("     A", "{:6c}", se_field);

    // invalid type specifiers for int
    t.fails("42", "{:s}", se_format);
    t.fails("42", "{:f}", se_format);
    t.fails("42", "{:z}", se_format);

    // overflow
    t.fails("999999999999999999999999999999", "{}", se_range);
}

VX_TEST_CASE(scan_integer)
{
    VX_TEST_FOR_ALL_CHARS(integer_cases);
}

//==============================================================================
// characters and bool
//==============================================================================

template <typename C>
void bool_cases()
{
    const scan_cases<C, bool> t;

    // no specifier accept either form
    t.ok("true", "{}", 4, true);
    t.ok("false", "{}", 5, false);
    t.ok("1", "{}", 1, true);
    t.ok("2", "{}", 1, true);
    t.ok("0", "{}", 1, false);

    // stop at valid match
    t.ok("trueeee", "{}", 4, true);
    t.ok("falseeee", "{}", 5, false);
    t.ok("1xyz", "{}", 1, true);
    t.ok("0xyz", "{}", 1, false);
    t.ok("001xyz", "{}", 3, true);
    t.ok("000xyz", "{}", 3, false);
    t.ok("111xyz", "{}", 3, true);
    t.ok("true1", "{}", 4, true);
    t.ok("false0", "{}", 5, false);
    t.ok("true false", "{}", 4, true);
    t.ok("false true", "{}", 5, false);

    // s specifier, only accept strings
    t.ok("true", "{:s}", 4, true);
    t.ok("false", "{:s}", 5, false);
    t.fails("1", "{:s}", se_field);
    t.fails("2", "{:s}", se_field);
    t.fails("0", "{:s}", se_field);

    // other specifier, only accept numbers
    t.fails("true", "{:d}", se_field);
    t.fails("false", "{:d}", se_field);
    t.ok("1", "{:d}", 1, true);
    t.ok("2", "{:d}", 1, true);
    t.ok("0", "{:d}", 1, false);

    // parsing is case sensative
    t.ok("TRUE", "{:s}", 4, true);
    t.ok("truE", "{:s}", 4, true);
    t.ok("FALSE", "{:s}", 5, false);
    t.ok("falsE", "{:s}", 5, false);

    // whitespace skipping
    t.ok(" true", "{}", 5, true);
    t.ok(" false", "{}", 6, false);
    t.ok("\t\ntrue", "{}", 6, true);
    t.ok(" 1", "{}", 2, true);
    t.ok(" 0", "{}", 2, false);
    t.ok("\t\n2", "{}", 3, true);

    // default alignment (left)
    t.fails("  true", "{:6s}", se_field);
    t.ok("true  ", "{:6s}", 6, true);
    t.fails(" false", "{:6s}", se_field);
    t.ok("false ", "{:6s}", 6, false);

    // whitespace skipping (decimal)
    t.ok(" \t\n1", "{:d}", 4, true);

    // base 10
    t.ok("1234567890", "{:d}", 10, true);
    t.ok("1", "{:d}", 1, true);
    t.ok("0", "{:d}", 1, false);
    t.ok("+0", "{:d}", 2, false);
    t.ok("-0", "{:d}", 2, false);
    t.ok("+1", "{:d}", 2, true);
    t.ok("-1", "{:d}", 2, true);

    // base 2
    t.ok("1", "{:b}", 1, true);
    t.ok("1", "{:B}", 1, true);
    t.ok("0", "{:b}", 1, false);
    t.ok("+1", "{:b}", 2, true);
    t.ok("-1", "{:B}", 2, true);
    t.ok("-0", "{:b}", 2, false);
    t.ok("0b1", "{:b}", 3, true);
    t.ok("0B1", "{:B}", 3, true);
    t.ok("+0b1", "{:b}", 4, true);
    t.ok("-0B1", "{:B}", 4, true);
    t.ok("0b0", "{:b}", 3, false);

    // base 8
    t.ok("1", "{:o}", 1, true);
    t.ok("0", "{:o}", 1, false);
    t.ok("+1", "{:o}", 2, true);
    t.ok("-1", "{:o}", 2, true);
    t.ok("01", "{:o}", 2, true);
    t.ok("+01", "{:o}", 3, true);
    t.ok("-01", "{:o}", 3, true);
    t.ok("00", "{:o}", 2, false);
    t.fails("1", "{:O}", se_format);

    // base 16
    t.ok("1", "{:x}", 1, true);
    t.ok("1", "{:X}", 1, true);
    t.ok("0", "{:x}", 1, false);
    t.ok("+1", "{:x}", 2, true);
    t.ok("-1", "{:X}", 2, true);
    t.ok("0x1", "{:x}", 3, true);
    t.ok("0X1", "{:X}", 3, true);
    t.ok("+0x1", "{:x}", 4, true);
    t.ok("-0X1", "{:X}", 4, true);
    t.ok("0x0", "{:x}", 3, false);

    // hex is case-insensitive
    t.ok("0x0aF", "{:x}", 5, true);

    // default alignment (right)
    t.ok("     1", "{:6d}", 6, true);
    t.fails("1     ", "{:6d}", se_field);
    t.ok("      0", "{:7b}", 7, false);
    t.fails("0      ", "{:7B}", se_field);
    t.ok("      1", "{:7b}", 7, true);
    t.fails("1      ", "{:7b}", se_field);
    t.ok("    01", "{:6o}", 6, true);
    t.fails("01    ", "{:6o}", se_field);
    t.ok("   0x1", "{:6x}", 6, true);
    t.fails("0x1   ", "{:6x}", se_field);
    t.ok("   0X0", "{:6X}", 6, false);
    t.fails("0X0   ", "{:6X}", se_field);

    // character type
    t.ok("A", "{:c}", 1, true);

    // character type does not shave whitespace
    t.ok("   A", "{:c}", 1, true);

    // character type is default left aligned (correct order: width before type)
    t.ok("A     ", "{:6c}", 6, true);
    t.fails("     A", "{:6c}", se_field);

    // invalid type specifiers for bool
    t.fails("1", "{:f}", se_format);
    t.fails("1", "{:z}", se_format);
}

VX_TEST_CASE(scan_bool)
{
    VX_TEST_FOR_ALL_CHARS(bool_cases);
}

template <typename C>
void escaped_character_cases()
{
    const scan_cases<C, char> t;

    // basic quoted character, no escape
    t.ok("'A'", "{:?}", 3, 'A');

    // escapes ARE decoded (owned value, not a view)
    t.ok("'\\n'", "{:?}", 4, '\n');
    t.ok("'\\t'", "{:?}", 4, '\t');
    t.ok("'\\r'", "{:?}", 4, '\r');
    t.ok("'\\\\'", "{:?}", 4, '\\');
    t.ok("'\\''", "{:?}", 4, '\'');
    t.ok("'\\x41'", "{:?}", 6, 'A');

    // does not skip leading whitespace before the opening quote
    t.fails(" 'A'", "{:?}", se_field);

    // missing opening quote
    t.fails("A'", "{:?}", se_field);

    // unrecognized escape sequence
    t.fails("'\\q'", "{:?}", se_field);

    // missing closing quote after an unescaped character
    t.fails("'A", "{:?}", se_end);

    // missing closing quote after a decoded multi-char escape
    t.fails("'\\x41", "{:?}", se_end);

    // empty input after the opening quote
    t.fails("'", "{:?}", se_end);
}

VX_TEST_CASE(scan_escaped_character)
{
    VX_TEST_FOR_ALL_CHARS(escaped_character_cases);
}

//==============================================================================
// floats
//==============================================================================

template <typename C>
void float_cases()
{
    const scan_cases<C, double> t;
    const double inf = std::numeric_limits<double>::infinity();
    const double nan = std::numeric_limits<double>::quiet_NaN();

    // no specifier accept either form
    t.ok("42", "{}", 2, 42.0);
    t.ok("42", "{:g}", 2, 42.0);
    t.ok("42", "{:f}", 2, 42.0);
    t.ok("42", "{:G}", 2, 42.0);
    t.ok("42", "{:F}", 2, 42.0);
    t.ok("3.14", "{}", 4, 3.14);
    t.ok("3.", "{}", 2, 3.0);
    t.ok(".5", "{}", 2, 0.5);
    t.ok("0.5", "{}", 3, 0.5);
    t.ok("+3.14", "{}", 5, 3.14);
    t.ok("-3.14", "{}", 5, -3.14);
    t.ok("-0.0", "{}", 4, -0.0);
    t.fails("42", "{:e}", se_field);
    t.fails("42", "{:E}", se_field);

    // whitespace
    t.ok(" 3.14", "{}", 5, 3.14);
    t.ok(" \t\n3.14", "{}", 7, 3.14);

    // scientific
    t.ok("1e3", "{}", 3, 1000.0);
    t.ok("1E3", "{}", 3, 1000.0);
    t.ok("1e+3", "{}", 4, 1000.0);
    t.ok("1e-3", "{}", 4, 0.001);
    t.ok("3.14e2", "{}", 6, 314.0);
    t.ok("1e3", "{:e}", 3, 1000.0);
    t.ok("1e3", "{:E}", 3, 1000.0);
    t.ok("1e3", "{:g}", 3, 1000.0);
    t.ok("1e3", "{:G}", 3, 1000.0);

    // hexadecimal floating point
    t.ok("0x1p0", "{:a}", 5, 1.0);
    t.ok("0X1P0", "{:A}", 5, 1.0);
    t.ok("0x1p1", "{:a}", 5, 2.0);
    t.ok("0x1.8p1", "{:a}", 7, 3.0);
    t.ok("0x1.fp3", "{:a}", 7, 15.5);

    // optional prefix
    t.ok("1p0", "{:a}", 3, 1.0);
    t.ok("1.8p1", "{:a}", 5, 3.0);
    t.ok("1.fp3", "{:a}", 5, 15.5);
    t.ok("+0x1.fp3", "{:a}", 8, 15.5);
    t.ok("-0x1.fp3", "{:A}", 8, -15.5);

    // infinities
    t.ok("inf", "{}", 3, inf);
    t.ok("+inf", "{}", 4, inf);
    t.ok("-inf", "{}", 4, -inf);
    t.ok("infinity", "{}", 8, inf);

    // NaN
    t.ok("nan", "{}", 3, nan);
    t.ok("nan(payload)", "{}", 12, nan);

    // stop at invalid character
    t.ok("3.14abc", "{}", 4, 3.14);
    t.ok("1e3xyz", "{}", 3, 1000.0);
    t.ok("0x1.fp3!", "{:a}", 7, 15.5);
    t.ok("3..14", "{}", 2, 3.0);
    t.ok("1e", "{}", 1, 1.0);
    t.ok("1e+", "{}", 1, 1.0);
    t.ok("0x1p", "{:a}", 3, 1.0);

    // default alignment (right)
    t.ok("  3.14", "{:6}", 6, 3.14);
    t.fails("3.14  ", "{:6}", se_field);
    t.ok("  3.14", "{:6f}", 6, 3.14);
    t.fails("3.14  ", "{:6f}", se_field);
    t.ok(" 1e3", "{:4e}", 4, 1000.0);
    t.fails("1e3 ", "{:4e}", se_field);
    t.ok(" 0x1p0", "{:6a}", 6, 1.0);
    t.fails("0x1p0 ", "{:6a}", se_field);

    // overflow
    t.fails("1e5000", "{}", se_range);
    t.fails("-1e5000", "{}", se_range);

    // underflow
    t.fails("1e-5000", "{}", se_range);
}

VX_TEST_CASE(scan_float)
{
    VX_TEST_FOR_ALL_CHARS(float_cases);
}

//==============================================================================
// strings
//==============================================================================

template <typename C>
void string_view_cases()
{
    const scan_cases<C, string_view> t;

    // string_view
    // default / s specifier
    t.ok("hello", "{}", 5, "hello");
    t.ok("hello", "{:s}", 5, "hello");

    // whitespace skipping
    t.ok(" hello", "{}", 6, "hello");
    t.ok("\t\nhello", "{:s}", 7, "hello");

    // stop at whitespace
    t.ok("hello world", "{}", 5, "hello");
    t.ok("hello\tworld", "{}", 5, "hello");
    t.ok("hello\nworld", "{}", 5, "hello");

    // width
    t.ok("abcdef", "{:3s}", 3, "abc");
    t.ok("abc", "{:3s}", 3, "abc");
    t.fails("abc", "{:5s}", se_end);

    // default alignment (left)
    t.ok("abc   ", "{:6s}", 6, "abc");
    t.fails("   abc", "{:6s}", se_field);

    // c specifier scans exactly width characters
    t.ok("abc", "{:3c}", 3, "abc");
    t.ok("abcdef", "{:3c}", 3, "abc");

    // preserves whitespace
    t.ok("a b", "{:3c}", 3, "a b");
    t.ok("   ", "{:3c}", 3, "   ");
    t.ok("\t\n ", "{:3c}", 3, "\t\n ");

    // exact width required
    t.fails("ab", "{:3c}", se_end);
    t.fails("", "{:1c}", se_end);

    // invalid format
    t.fails("abc", "{:c}", se_format); // c requires width
    t.fails("abc", "{:d}", se_format);
    t.fails("abc", "{:b}", se_format);
    t.fails("abc", "{:o}", se_format);
    t.fails("abc", "{:x}", se_format);
    t.fails("abc", "{:f}", se_format);
    t.fails("abc", "{:p}", se_format);

    // escaped string_view
    // basic quoted string, no escapes
    t.ok("\"hi\"", "{:?}", 4, "hi");
    t.ok("\"\"", "{:?}", 2, "");

    // leading whitespace is skipped (unbounded field)
    t.ok("  \"hi\"", "{:?}", 6, "hi");

    // escaped closing quote does not terminate the string early;
    // the RETURNED VIEW is the raw content, backslashes included
    t.ok("\"he\\\"llo\"", "{:?}", 9, "he\\\"llo");

    // escaped backslash, raw view keeps both backslashes
    t.ok("\"a\\\\b\"", "{:?}", 6, "a\\\\b");

    // valid \xHH escape, raw view keeps the literal escape text
    t.ok("\"\\x41\"", "{:?}", 6, "\\x41");

    // missing opening quote
    t.fails("hi\"", "{:?}", se_field);

    // unrecognized escape sequence
    t.fails("\"a\\qb\"", "{:?}", se_field);

    // truncated \xHH escape (second hex digit missing/invalid)
    t.fails("\"a\\x1\"", "{:?}", se_field);

    // unterminated string (no closing quote at all)
    t.fails("\"hello", "{:?}", se_field);

    // invalid type combo (string_view doesn't reject ? at parse
    // time for other reasons, but a numeric type should still fail)
    t.fails("\"hi\"", "{:d}", se_format);
}

VX_TEST_CASE(scan_string_view)
{
    VX_TEST_FOR_ALL_CHARS(string_view_cases);
}

//==============================================================================
// pointers
//==============================================================================

template <typename C>
void pointer_cases()
{
    const scan_cases<C, void*> t;

    // default / p specifier
    t.ok("0x0", "{}", 3, ptr(0));
    t.ok("0x42", "{}", 4, ptr(0x42));
    t.ok("0x2a", "{:p}", 4, ptr(0x2a));
    t.ok("0X2A", "{:p}", 4, ptr(0x2a));

    // required prefix
    t.ok(" 0x2a", "{:p}", 5, ptr(0x2a));
    t.ok("\t\n0x2a", "{:p}", 6, ptr(0x2a));

    // stop at first invalid digit
    t.ok("0x2ag", "{:p}", 4, ptr(0x2a));
    t.ok("0x2axyz", "{:p}", 4, ptr(0x2a));

    // default alignment (right)
    t.ok("  0x2a", "{:6p}", 6, ptr(0x2a));
    t.fails("0x2a  ", "{:6p}", se_field);

    // invalid input
    t.fails("", "{:p}", se_end);
    t.fails("0x", "{:p}", se_field);
    t.fails("xyz", "{:p}", se_field);

    // missing required prefix
    t.fails("0", "{}", se_field);
    t.fails("42", "{}", se_field);
    t.fails("2a", "{:p}", se_field);
    t.fails("2A", "{:p}", se_field);
    t.fails("2ag", "{:p}", se_field);

    // signs are not permitted
    t.fails("+2a", "{:p}", se_field);
    t.fails("-2a", "{:p}", se_field);
    t.fails("+0x2a", "{:p}", se_field);
    t.fails("-0x2a", "{:p}", se_field);

    // invalid presentation types
    t.fails("0x2a", "{:P}", se_format);
    t.fails("0x2a", "{:d}", se_format);
    t.fails("0x2a", "{:x}", se_format);
    t.fails("0x2a", "{:X}", se_format);
    t.fails("0x2a", "{:b}", se_format);
    t.fails("0x2a", "{:o}", se_format);
    t.fails("0x2a", "{:s}", se_format);
    t.fails("0x2a", "{:c}", se_format);
    t.fails("0x2a", "{:f}", se_format);

    // overflow
    t.fails("0xfffffffffffffffffffffff", "{:p}", se_range);
}

VX_TEST_CASE(scan_pointer)
{
    VX_TEST_FOR_ALL_CHARS(pointer_cases);
}

//==============================================================================
// custom type
//==============================================================================

template <typename C>
void custom_cases()
{
    const scan_cases<C, point> t;

    // basic
    t.ok("{42,43}", "{}", 7, point{ 42, 43 });
    t.ok("{42,43}", "{:p}", 7, point{ 42, 43 });
    t.ok("{-1,-2}", "{}", 7, point{ -1, -2 });

    // leading whitespace is skipped like other unbounded fields
    t.ok("  {42,43}", "{}", 9, point{ 42, 43 });

    // malformed input
    t.fails("42,43}", "{}", se_field);
    t.fails("{42;43}", "{}", se_field);
    t.fails("{42,43", "{}", se_end);

    // invalid presentation type
    t.fails("{42,43}", "{:x}", se_format);

    // width + explicit fill/alignment
    t.ok("***{42,43}", "{:*>10}", 10, point{ 42, 43 });
    t.fails("{42,43}xxx", "{:*>10}", se_field);
}

VX_TEST_CASE(scan_custom)
{
    VX_TEST_FOR_ALL_CHARS(custom_cases);
}

//==============================================================================
// argument types
//==============================================================================

// Without a type, a character is read as it is. With one, it is read as a number,
// which can be given as the signed or as the unsigned value.
template <typename C>
void character_cases()
{
    const scan_cases<C, char> t;

    t.ok("A", "{}", 1, 'A');
    t.ok("A", "{:c}", 1, 'A');

    // characters do not skip whitespace
    t.ok(" A", "{}", 1, ' ');
    t.ok(" A", "{:c}", 1, ' ');
    t.ok("42", "{}", 1, '4');
    t.ok("\n42", "{}", 1, '\n');

    // numbers do
    t.ok("42", "{:d}", 2, char(42));
    t.ok(" \t\n42", "{:d}", 5, char(42));
    t.ok("+42xyz", "{:d}", 3, char(42));
    t.ok("1010102", "{:b}", 6, char(42));
    t.ok("0b101010", "{:B}", 8, char(42));
    t.ok("529", "{:o}", 2, char(42));
    t.ok("0x2a", "{:x}", 4, char(42));
    t.ok("2A", "{:X}", 2, char(42));

    // default alignment: left for a character, right for a number
    t.ok("A     ", "{:6}", 6, 'A');
    t.fails("     A", "{:6}", se_field);
    t.ok("A     ", "{:6c}", 6, 'A');
    t.ok("    42", "{:6d}", 6, char(42));
    t.fails("42    ", "{:6d}", se_field);
    t.ok("  0x2a", "{:6x}", 6, char(42));

    t.fails("42", "{:s}", se_format);
    t.fails("42", "{:f}", se_format);
    t.fails("42", "{:O}", se_format);
    t.fails("42", "{:z}", se_format);
    t.fails("999", "{:d}", se_range);
}

VX_TEST_CASE(scan_character)
{
    VX_TEST_FOR_ALL_CHARS(character_cases);
}

VX_TEST_CASE(scan_integer_types)
{
    scan_cases<char, signed char, unsigned char>{}.ok("-128 255", "{} {}", 8, -128, 255);
    scan_cases<char, short, unsigned short>{}.ok("-32768 65535", "{} {}", 12, -32768, 65535);
    scan_cases<char, long, unsigned long>{}.ok("-1 1", "{} {}", 4, -1, 1);
    scan_cases<char, long long, unsigned long long>{}.ok("-9223372036854775808 18446744073709551615", "{} {}", 41,
        std::numeric_limits<long long>::min(), std::numeric_limits<unsigned long long>::max());

    // one past the end of each type
    scan_cases<char, signed char>{}.fails("-129", "{}", se_range);
    scan_cases<char, signed char>{}.fails("128", "{}", se_range);
    scan_cases<char, unsigned char>{}.fails("256", "{}", se_range);
    scan_cases<char, short>{}.fails("32768", "{}", se_range);
    scan_cases<char, unsigned short>{}.fails("65536", "{}", se_range);
    scan_cases<char, int>{}.fails("-2147483649", "{}", se_range);
    scan_cases<char, unsigned>{}.fails("4294967296", "{}", se_range);
    scan_cases<char, long long>{}.fails("9223372036854775808", "{}", se_range);
    scan_cases<char, unsigned long long>{}.fails("18446744073709551616", "{}", se_range);

    // an unsigned type takes no minus
    scan_cases<char, unsigned>{}.fails("-1", "{}", se_field);
    scan_cases<char, unsigned>{}.ok("+1", "{}", 2, 1u);
}

VX_TEST_CASE(scan_float_types)
{
    scan_cases<char, float>{}.ok("0.1", "{}", 3, 0.1f);
    scan_cases<char, float>{}.fails("1e39", "{}", se_range);
    scan_cases<char, double>{}.ok("1e39", "{}", 4, 1e39);
}

VX_TEST_CASE(scan_pointer_types)
{
    int* p = nullptr;
    const void* cv = nullptr;
    EXPECT(fmt::scan_string("0x10 0x20", "{} {}", p, cv).err == se_none);
    EXPECT(static_cast<void*>(p) == ptr(0x10) && cv == ptr(0x20));
}

// A type that scans like an int.
struct id
{
    int value;
};

template <typename C>
struct vx::fmt::scanner<id, C> : vx::fmt::scanner<int, C>
{
    scan_error scan_field(basic_scan_context<C>& ctx, id& v) const noexcept
    {
        return vx::fmt::scanner<int, C>::scan_field(ctx, v.value);
    }
};

VX_TEST_CASE(scan_derived_scanner)
{
    id a{};
    id b{};
    EXPECT(fmt::scan_string("42 0x2a**", "{} {:*<6x}", a, b).err == se_none && a.value == 42 && b.value == 42);
    EXPECT(fmt::scan_string("42", "{:s}", a).err == se_format);
}

struct not_scannable
{};

VX_TEST_CASE(scan_traits)
{
    VX_STATIC_CHECK(fmt::is_scannable<int, char>::value);
    VX_STATIC_CHECK(fmt::is_scannable<double, char>::value);
    VX_STATIC_CHECK(fmt::is_scannable<string_view, char>::value);
    VX_STATIC_CHECK(fmt::is_scannable<point, char>::value);
    VX_STATIC_CHECK(!fmt::is_scannable<not_scannable, char>::value);
    VX_STATIC_CHECK(!fmt::is_scannable<const char*, char>::value);
}

// A value that fails to scan is left alone.
VX_TEST_CASE(scan_failure_keeps_value)
{
    int i = 7;
    bool b = true;
    string_view s = "before";

    EXPECT(fmt::scan_string("x", "{}", i).err == se_field && i == 7);
    EXPECT(fmt::scan_string("99999999999", "{}", i).err == se_range && i == 7);
    EXPECT(fmt::scan_string("x", "{}", b).err == se_field && b);
    EXPECT(fmt::scan_string("ab", "{:3c}", s).err == se_end && s == "before");

    // but the ones before it are already written
    int first = 0;
    EXPECT(fmt::scan_string("1 x", "{} {}", first, i).err == se_field && first == 1 && i == 7);
}

//==============================================================================
// entry points
//==============================================================================

VX_TEST_CASE(scan_entry_points)
{
    int a = 0;
    int b = 0;
    const auto scanned_12 = [&](fmt::scan_result r) {
        const bool ok = r.err == se_none && r.count == 3 && a == 1 && b == 2;
        a = b = 0;
        return ok;
    };

    const char* in = "1-2";
    const char* f = "{}-{}";

    EXPECT(scanned_12(fmt::scan(in, 3, f, 5, a, b)));
    EXPECT(scanned_12(fmt::scan_string("1-2", "{}-{}", a, b)));
    EXPECT(scanned_12(fmt::scan_string(in, f, a, b)));
    EXPECT(scanned_12(fmt::scan_string(std::string(in), string_view(f), a, b)));
    EXPECT(scanned_12(fmt::scan_string(string(in), "{}-{}", a, b)));
    EXPECT(scanned_12(fmt::scan_string(L"1-2", L"{}-{}", a, b)));

    // a single value, the same as "{}"
    EXPECT(fmt::scan_simple("  42", a).count == 4 && a == 42);
    EXPECT(fmt::scan_simple(in, 1, a).count == 1 && a == 1);

    char c = 0;
    EXPECT(fmt::scan_simple("x", c).err == se_none && c == 'x');
    bool flag = false;
    EXPECT(fmt::scan_simple("true", flag).err == se_none && flag);
    string_view s;
    EXPECT(fmt::scan_simple(" word ", s).err == se_none && s == "word");
    double d = 0.0;
    EXPECT(fmt::scan_simple("2.5", d).err == se_none && d == 2.5);
    point p{};
    EXPECT(fmt::scan_simple("{1,2}", p).err == se_none && p == point{ 1, 2 });
    EXPECT(fmt::scan_simple("", a).err == se_end);
}

// What format writes, scan reads back with the same string.
VX_TEST_CASE(scan_round_trip)
{
    const auto check = [](auto value, auto spec) {
        const string s = fmt::format(spec, value);
        decltype(value) back{};
        const fmt::scan_result res = fmt::scan_string(s, spec, back);
        EXPECT(res.err == se_none && res.count == s.size() && back == value);
    };

    for (const char* spec : { "{}", "{:d}", "{:x}", "{:X}", "{:o}", "{:b}", "{:10}", "{:<10}", "{:*^10}", "{:>10x}" })
    {
        for (const int value : { 0, 7, -7, 12345 })
        {
            check(value, spec);
        }
    }

    for (const char* spec : { "{}", "{:f}", "{:e}", "{:a}", "{:14}", "{:*^14}" })
    {
        check(1.5, spec);
        check(-0.25f, spec);
    }

    for (const char* spec : { "{}", "{:p}", "{:12}", "{:<12}", "{:*^12}" })
    {
        check(ptr(0x2a), spec);
    }

    for (const char* spec : { "{}", "{:s}", "{:d}", "{:8}", "{:>8s}" })
    {
        check(true, spec);
        check(false, spec);
    }

    for (const char* spec : { "{}", "{:c}", "{:d}", "{:x}", "{:?}", "{:5}", "{:>5}" })
    {
        check('A', spec);
    }
}

//==============================================================================
// regressions
//==============================================================================

// A scan string that ends inside of a replacement field was read past its end.
template <typename C>
void truncated_field_cases()
{
    const scan_cases<C, int> t;
    t.fails("42", "{", se_format);
    t.fails("42", "{0", se_format);
    t.fails("42", "{:", se_format);
    t.fails("42", "{:>", se_format);
    t.fails("42", "{:>8", se_format);
}

VX_TEST_CASE(scan_regression_truncated_field)
{
    VX_TEST_FOR_ALL_CHARS(truncated_field_cases);
}

// 'c' always took width characters, even if fewer were left. With padding in
// front, that succeeded and gave a view that ended outside of the input.
template <typename C>
void raw_string_cases()
{
    const scan_cases<C, string_view> t;
    t.ok("***ab", "{:*>5c}", 5, "ab");
    t.ok("***abcd", "{:*>5c}", 5, "ab");
    t.ok("ab***", "{:*<5c}", 5, "ab***");
    t.fails("ab", "{:5c}", se_end);
    t.fails("**ab", "{:*>5c}", se_end);
}

VX_TEST_CASE(scan_regression_raw_string)
{
    VX_TEST_FOR_ALL_CHARS(raw_string_cases);
}

// Whitespace was only flexible at the start of a literal.
template <typename C>
void literal_whitespace_cases()
{
    const scan_cases<C, int> t;
    t.ok("x = 1", "x = {}", 5, 1);
    t.ok("x=1", "x = {}", 3, 1);
    t.ok("x  =\t1", "x = {}", 6, 1);
    t.ok("a b1", "a\n\tb{}", 4, 1);
    t.fails("x = 1", "x={}", se_field);
}

VX_TEST_CASE(scan_regression_literal_whitespace)
{
    VX_TEST_FOR_ALL_CHARS(literal_whitespace_cases);
}

// Text that doesn't match was reported as end_of_input.
template <typename C>
void literal_mismatch_cases()
{
    const scan_cases<C, int> t;
    t.fails("y = 1", "x = {}", se_field);
    t.fails("[1]", "{{{}}}", se_field);
    t.fails("1]", "{}}}", se_field);
    t.fails("ab", "abc", se_end);
    t.fails("", "abc", se_end);
}

VX_TEST_CASE(scan_regression_literal_mismatch)
{
    VX_TEST_FOR_ALL_CHARS(literal_mismatch_cases);
}

// Two signs were accepted, and 0x was skipped for decimal numbers.
template <typename C>
void float_prefix_cases()
{
    const scan_cases<C, double> t;
    t.fails("+-5", "{}", se_field);
    t.fails("--5", "{}", se_field);
    t.fails("-0x-1p0", "{:a}", se_field);
    t.ok("0x10", "{}", 1, 0.0);
    t.ok("0x10", "{:f}", 1, 0.0);
    t.ok("0x10", "{:a}", 4, 16.0);
}

VX_TEST_CASE(scan_regression_float_prefix)
{
    VX_TEST_FOR_ALL_CHARS(float_prefix_cases);
}

// Characters that don't fit in the result were cut off.
VX_TEST_CASE(scan_regression_narrow_character)
{
    char c = '?';
    signed char i = 1;
    char32_t wide = 0;
    EXPECT(fmt::scan_string(U"\u03A9", U"{}", c).err == se_range && c == '?');
    EXPECT(fmt::scan_string(U"\u03A9", U"{:c}", i).err == se_range && i == 1);
    EXPECT(fmt::scan_string(U"\u03A9", U"{}", wide).err == se_none && wide == U'\u03A9');
}

// The value of a character above 127 depended on the sign of char.
VX_TEST_CASE(scan_regression_negative_char)
{
    const char c = '\xE9';
    scan_cases<char, int>{}.ok("\xE9", "{:c}", 1, 233);
    scan_cases<char, char>{}.ok("\xE9", "{}", 1, c);

    // format writes 233, which did not scan. -23 is the same character.
    scan_cases<char, char>{}.ok("233", "{:d}", 3, c);
    scan_cases<char, char>{}.ok("-23", "{:d}", 3, c);
    scan_cases<char, char>{}.fails("256", "{:d}", se_range);
    scan_cases<char, char>{}.fails("-129", "{:d}", se_range);
}

VX_TEST_CASE(scan_regression_huge_sizes)
{
    const scan_cases<char, int> t;
    t.fails("42", "{:18446744073709551615}", se_format);
    t.fails("42", "{2147483648}", se_format);
    t.fails("   42", "{:2147483647}", se_end);
}

// text in an array ends at the terminator, not at the end of the array
VX_TEST_CASE(scan_regression_array_text)
{
    const char in[16] = "1-2";
    const char f[16] = "{}-{}";
    const wchar_t wide_in[16] = L"1-2";
    const char full[3] = { '1', '-', '2' }; // no terminator
    int a = 0;
    int b = 0;

    const auto scanned_12 = [&](fmt::scan_result r) {
        const bool ok = r.err == se_none && r.count == 3 && a == 1 && b == 2;
        a = b = 0;
        return ok;
    };
    EXPECT(scanned_12(fmt::scan_string(in, "{}-{}", a, b)));
    EXPECT(scanned_12(fmt::scan_string("1-2", f, a, b)));
    EXPECT(scanned_12(fmt::scan_string(in, f, a, b)));
    EXPECT(scanned_12(fmt::scan_string(wide_in, L"{}-{}", a, b)));
    EXPECT(scanned_12(fmt::scan_string(full, "{}-{}", a, b)));

    const char word[16] = "word";
    string_view s;
    EXPECT(fmt::scan_simple(word, s).err == se_none && s == "word");
    EXPECT(fmt::scan_simple(string_view("a\0b", 3), s).err == se_none && s.size() == 3);

    const char empty[4] = {};
    EXPECT(fmt::scan_simple(empty, a).err == se_end);
}

int main(int argc, char** argv)
{
    return VX_RUN_TESTS(argc, argv);
}
