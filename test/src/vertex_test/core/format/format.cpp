// Tests for vx::fmt::format. See test_base.hpp for how the cases work.
//
// Run one group with --filter, e.g. --filter format_float.

#include <limits>

#define VX_FORMAT_ESCAPED_SUPPORT

#include "vertex/core/format/format.hpp"
#include "vertex/core/string/static_string.hpp"
#include "vertex_test/core/format/test_base.hpp"

const char* const vx::test::case_file = __FILE__;

using namespace vx;
using namespace vx::test;
using fmt::format_error;

constexpr format_error fe_none = format_error::none;
constexpr format_error fe_buffer = format_error::buffer_too_small;
constexpr format_error fe_format = format_error::invalid_format;
constexpr format_error fe_argument = format_error::invalid_argument;
constexpr format_error fe_index_mode = format_error::index_mode_mismatch;
constexpr format_error fe_allocation = format_error::allocation_failed;

//==============================================================================
// custom type
//==============================================================================

namespace vx {
namespace fmt {

// "{x,y}", with the fill, alignment, width and type of a basic spec
template <typename C>
struct formatter<point, C> : basic_format_spec<C>
{
    constexpr bool parse(const basic_parse_context<C>& ctx) noexcept
    {
        return ctx.parse_basic_spec(*this) && (this->type == C('\0') || this->type == C('p'));
    }

    format_error format(basic_format_context<C>& ctx, const point& value) const noexcept
    {
        C buf[32];
        const format_result res = fmt::format(buf, str::basic_string_view<C>(VX_LIT(C, "{{{},{}}}")), value.x, value.y);
        return res.err == format_error::none ? ctx.write_padded(*this, buf, res.count, alignment::right) : res.err;
    }
};

} // namespace fmt
} // namespace vx

//==============================================================================
// helpers
//==============================================================================

namespace {

const char* name_of(format_error e)
{
    switch (e)
    {
        case format_error::none: return "none";
        case format_error::buffer_too_small: return "buffer_too_small";
        case format_error::invalid_format: return "invalid_format";
        case format_error::invalid_argument: return "invalid_argument";
        case format_error::index_mode_mismatch: return "index_mode_mismatch";
        case format_error::allocation_failed: return "allocation_failed";
    }
    return "?";
}

template <typename C>
std::string show_result(format_error err, const std::basic_string<C>& s)
{
    return std::string(name_of(err)) + " " + show(s);
}

// Strings are written narrow in the cases, and passed in the character type of
// the test. Everything else is passed as it is.
template <typename C, typename T>
T adapt(const T& value)
{
    return value;
}

template <typename C>
std::basic_string<C> adapt(const char* s)
{
    return text("").as<C>() + std::basic_string<C>(s, s + std::char_traits<char>::length(s));
}

template <typename C>
struct format_cases
{
    // Runs with every buffer size from 0 to just past the result. A short buffer
    // has to be filled with the start of the result, and nothing outside of the
    // buffer may be written. Then the same again into a string that has to grow.
    template <typename... Args>
    void ok(text fmt, text expected, const Args&... args) const
    {
        expect(fmt, expected.as<C>(), args...);
    }

    template <typename... Args>
    void expect(text fmt, const std::basic_string<C>& expected, const Args&... args) const
    {
        run(fmt.as<C>(), fmt.line, expected, adapt<C>(args)...);
    }

    template <typename... Args>
    void fails(text fmt, format_error expected, const Args&... args) const
    {
        run_error(fmt.as<C>(), fmt.line, expected, adapt<C>(args)...);
    }

    template <typename... Args>
    static void run(const std::basic_string<C>& fmt, int line, const std::basic_string<C>& expected, const Args&... args)
    {
        constexpr size_t guard = 16;
        constexpr C mark = C('@');

        const exact_copy<C> f(fmt);
        const size_t step = expected.size() > 300 ? expected.size() / 100 : 1;

        for (size_t n = 0; n <= expected.size() + 3; n += (n + step < expected.size() ? step : 1))
        {
            std::basic_string<C> buf(guard + n + guard, mark);
            const fmt::format_result res = fmt::format(&buf[guard], n, f.data(), f.size(), args...);

            const bool fits = n >= expected.size();
            const format_error err = fits ? fe_none : fe_buffer;
            const size_t count = fits ? expected.size() : n;
            const std::basic_string<C> got = buf.substr(guard, res.count <= n ? res.count : n);

            if (res.err != err || res.count != count || got != expected.substr(0, count))
            {
                report(line, "format " + show(fmt) + " with a buffer of " + std::to_string(n),
                    show_result(err, expected.substr(0, count)), show_result(res.err, got) + " count " + std::to_string(res.count));
                return;
            }

            if (buf.substr(0, guard) != std::basic_string<C>(guard, mark) || buf.substr(guard + n) != std::basic_string<C>(guard, mark))
            {
                report(line, "format " + show(fmt) + " with a buffer of " + std::to_string(n), "nothing written outside", show(buf));
                return;
            }
        }

        str::basic_string<C> grown;
        const fmt::format_result res = fmt::format_string(str::basic_string_view<C>(f.data(), f.size()), grown, args...);
        const std::basic_string<C> got(grown.data(), grown.size());

        if (res.err != fe_none || res.count != expected.size() || got != expected)
        {
            report(line, "format " + show(fmt) + " into a string", show_result(fe_none, expected), show_result(res.err, got));
        }
    }

    template <typename... Args>
    static void run_error(const std::basic_string<C>& fmt, int line, format_error expected, const Args&... args)
    {
        const exact_copy<C> f(fmt);
        std::basic_string<C> buf(256, C('@'));
        const fmt::format_result res = fmt::format(&buf[0], buf.size(), f.data(), f.size(), args...);

        if (res.err != expected || res.count > buf.size())
        {
            report(line, "format " + show(fmt), name_of(expected), show_result(res.err, buf.substr(0, res.count)));
        }
    }
};

} // namespace

#define EXPECT(...) VX_SOFT_CHECK(__VA_ARGS__)

//==============================================================================
// the format string
//==============================================================================

template <typename C>
void syntax_cases()
{
    const format_cases<C> t;

    // empty
    t.ok("", "");

    t.ok("", "", 42);

    // escaped braces
    t.ok("{{", "{", 42); // -> "{"
    t.ok("}}", "}", 42); // -> "}"
    t.ok("{{}}", "{}", 42); // -> "{}"
    t.fails("{{{", fe_format, 42);
    t.fails("}}}", fe_format, 42);
    t.ok("{{{0}}}", "{42}", 42);
    t.ok("{{{0}", "{42", 42);
    t.ok("{0}}}", "42}", 42);
    t.ok("{{0}}", "{0}");
    t.ok("{{:}}", "{:}");
    t.ok("{{:+f.5}}", "{:+f.5}");

    // bad format
    t.fails("{", fe_format, 42);
    t.fails("}", fe_format, 42);
    t.fails("{0", fe_format, 42);
    t.fails("{0:", fe_format, 42);
    t.fails("{:", fe_format, 42);
    t.fails("{0}}", fe_format, 42);
    t.fails("{}}", fe_format, 42);
    t.fails("{-1}", fe_format, 42);
    t.fails("{+1}", fe_format, 42);
    t.fails("{a}", fe_format, 42);
    t.fails("{1a}", fe_format, 42);
    t.fails("{::}", fe_format, 42);
    t.fails("{0::}", fe_format, 42);
    t.fails("{0:x:}", fe_format, 42);
    t.fails("{0:x}}", fe_format, 42);
    t.fails("{999999999999999999999999999999}", fe_format, 42);

    // whitespace
    t.ok(" {0} ", " 42 ", 42);
    t.ok("\t{0}\n", "\t42\n", 42);
    t.fails("{ 0}", fe_format, 42);
    t.fails("{0 }", fe_format, 42);
}

VX_TEST_CASE(format_syntax)
{
    VX_TEST_FOR_ALL_CHARS(syntax_cases);
}

template <typename C>
void indexing_cases()
{
    const format_cases<C> t;

    // valid cases
    t.ok("{}", "42", 42);
    t.ok("hello {}", "hello 42", 42);
    t.ok("{} world", "42 world", 42);
    t.ok("hello {} world", "hello 42 world", 42);

    // valid manual indexing
    t.ok("{0}", "42", 42);
    t.ok("{0} {0}", "42 42", 42);
    t.ok("hello {0}", "hello 42", 42);
    t.ok("{0} world", "42 world", 42);
    t.ok("hello {0} world", "hello 42 world", 42);
    t.ok("a{0}b{0}c", "a42b42c", 42);

    // argument index boundaries
    t.ok("{0}", "1", 1, 2, 3);
    t.ok("{1}", "2", 1, 2, 3);
    t.ok("{2}", "3", 1, 2, 3);

    // multiple arguments
    t.ok("{} {}", "1 2", 1, "2");
    t.ok("{}-{}", "1-2", 1, "2");
    t.ok("{1} {0}", "2 1", 1, "2");
    t.ok("{1}{1}{0}", "221", 1, "2");

    // repeated automatic indexing
    t.ok("{} {}", "1 2", 1, "2");
    t.fails("{} {} {}", fe_argument, 1, "2");

    // argument index errors
    t.fails("{} {}", fe_argument, 42);
    t.fails("{1}", fe_argument, 42);
    t.fails("{42}", fe_argument, 42);

    // mismatched auto/manual indexing
    t.fails("{} {0}", fe_index_mode, 42);
    t.fails("{0} {}", fe_index_mode, 42);
}

VX_TEST_CASE(format_indexing)
{
    VX_TEST_FOR_ALL_CHARS(indexing_cases);
}

//==============================================================================
// integers
//==============================================================================

template <typename C>
void integer_cases()
{
    const format_cases<C> t;

    // Basic decimal formatting
    t.ok("{}", "42", 42);
    t.ok("{:d}", "42", 42);

    // Base conversions
    t.ok("{:x}", "2a", 42);
    t.ok("{:X}", "2A", 42);
    t.ok("{:o}", "52", 42);
    t.ok("{:b}", "101010", 42);
    t.ok("{:B}", "101010", 42);

    // Signs
    t.ok("{:+d}", "+42", 42);
    t.ok("{:+d}", "-42", -42);
    t.ok("{: d}", " 42", 42);
    t.ok("{: d}", "-42", -42);

    // Sign handling for non-decimal
    t.ok("{:+x}", "+2a", 42);
    t.ok("{:+x}", "-2a", -42);
    t.ok("{: x}", " 2a", 42);
    t.ok("{: x}", "-2a", -42);

    // Negative base conversions
    t.ok("{:x}", "-2a", -42);
    t.ok("{:X}", "-2A", -42);
    t.ok("{:o}", "-52", -42);
    t.ok("{:b}", "-101010", -42);
    t.ok("{:B}", "-101010", -42);

    // Width and padding
    t.ok("{:8d}", "      42", 42);
    t.ok("{:08d}", "00000042", 42);
    t.ok("{:+08d}", "+0000042", 42);
    t.ok("{: 08d}", " 0000042", 42);
    t.ok("{:8d}", "     -42", -42);
    t.ok("{:08d}", "-0000042", -42);
    t.ok("{:+08d}", "-0000042", -42);

    // Width and padding (non-decimal)
    t.ok("{:8x}", "      2a", 42);
    t.ok("{:08x}", "0000002a", 42);
    t.ok("{:+08x}", "+000002a", 42);
    t.ok("{:08x}", "-000002a", -42);

    // Alignment
    t.ok("{:<8d}", "42      ", 42);
    t.ok("{:^8d}", "   42   ", 42);
    t.ok("{:>8d}", "      42", 42);
    t.ok("{:*^7d}", "**42***", 42);
    t.ok("{:*^8d}", "***42***", 42);

    // Alignment (negative)
    t.ok("{:<8d}", "-42     ", -42);
    t.ok("{:^8d}", "  -42   ", -42);
    t.ok("{:>8d}", "     -42", -42);

    // Alternate forms
    t.ok("{:#x}", "0x2a", 42);
    t.ok("{:#X}", "0X2A", 42);
    t.ok("{:#o}", "052", 42);
    t.ok("{:#b}", "0b101010", 42);
    t.ok("{:#B}", "0B101010", 42);

    // Alternate forms with sign (hexadecimal)
    t.ok("{:+#x}", "+0x2a", 42);
    t.ok("{:+#x}", "-0x2a", -42);
    t.ok("{: #x}", " 0x2a", 42);

    // Alternate forms with sign (uppercase hexadecimal)
    t.ok("{:+#X}", "+0X2A", 42);
    t.ok("{:+#X}", "-0X2A", -42);
    t.ok("{: #X}", " 0X2A", 42);

    // Alternate forms with sign (octal)
    t.ok("{:+#o}", "+052", 42);
    t.ok("{:+#o}", "-052", -42);
    t.ok("{: #o}", " 052", 42);

    // Alternate forms with sign (binary)
    t.ok("{:+#b}", "+0b101010", 42);
    t.ok("{:+#b}", "-0b101010", -42);
    t.ok("{: #b}", " 0b101010", 42);

    // Alternate forms with sign (uppercase binary)
    t.ok("{:+#B}", "+0B101010", 42);
    t.ok("{:+#B}", "-0B101010", -42);
    t.ok("{: #B}", " 0B101010", 42);

    // Zero padding with sign and alternate forms (hexadecimal)
    t.ok("{:+#08x}", "+0x0002a", 42);
    t.ok("{:+#08x}", "-0x0002a", -42);

    // Zero padding with sign and alternate forms (uppercase hexadecimal)
    t.ok("{:+#08X}", "+0X0002A", 42);
    t.ok("{:+#08X}", "-0X0002A", -42);

    // Zero padding with sign and alternate forms (octal)
    t.ok("{:+#08o}", "+0000052", 42);
    t.ok("{:+#08o}", "-0000052", -42);

    // Zero padding with sign and alternate forms (binary)
    t.ok("{:+#012b}", "+0b000101010", 42);
    t.ok("{:+#012b}", "-0b000101010", -42);

    // Zero padding with sign and alternate forms (uppercase binary)
    t.ok("{:+#012B}", "+0B000101010", 42);
    t.ok("{:+#012B}", "-0B000101010", -42);

    // Zero padding with space sign and alternate forms
    t.ok("{: #08x}", " 0x0002a", 42);
    t.ok("{: #08X}", " 0X0002A", 42);
    t.ok("{: #012b}", " 0b000101010", 42);

    // Zero padding left align
    t.ok("{:0<8d}", "42000000", 42);
    t.ok("{:0<8d}", "-4200000", -42);
    t.ok("{:0< #12b}", " 0b101010000", 42);

    // Zero handling
    t.ok("{}", "0", 0);
    t.ok("{:x}", "0", 0);
    t.ok("{:+d}", "+0", 0);

    // Zero alternate forms
    t.ok("{:#x}", "0x0", 0);
    t.ok("{:#X}", "0X0", 0);
    t.ok("{:#b}", "0b0", 0);
    t.ok("{:#B}", "0B0", 0);
    t.ok("{:#o}", "00", 0);

    // Invalid type specifiers
    t.fails("{:D}", fe_format, 42);
    t.fails("{:O}", fe_format, 42);
    t.fails("{:f}", fe_format, 42);
    t.fails("{:g}", fe_format, 42);
    t.fails("{:.2d}", fe_format, 42);
    t.fails("{:z}", fe_format, 42);
    t.fails("{:1.0d}", fe_format, 42);

    // Max size
    t.ok("{:+#b}", "+0b1111111111111111111111111111111", std::numeric_limits<int>::max());
}

VX_TEST_CASE(format_integer)
{
    VX_TEST_FOR_ALL_CHARS(integer_cases);
}

//==============================================================================
// characters and bool
//==============================================================================

template <typename C>
void character_cases()
{
    const format_cases<C> t;

    // character formatting
    // Default / character formatting
    t.ok("{}", "A", 'A');
    t.ok("{:c}", "A", 'A');
    t.ok("{:c}", " ", ' ');
    t.ok("{:c}", "\n", '\n');

    // Width and alignment
    t.ok("{:4c}", "A   ", 'A');
    t.ok("{:<4c}", "A   ", 'A');
    t.ok("{:^4c}", " A  ", 'A');
    t.ok("{:>4c}", "   A", 'A');
    t.ok("{:*^4c}", "*A**", 'A');
    t.ok("{:*^5c}", "**A**", 'A');
    t.ok("{:0>4c}", "000A", 'A');

    // Integer formatting fallback
    t.ok("{:d}", "65", 'A');
    t.ok("{:x}", "41", 'A');
    t.ok("{:X}", "41", 'A');
    t.ok("{:o}", "101", 'A');
    t.ok("{:b}", "1000001", 'A');
    t.ok("{:B}", "1000001", 'A');

    // Integer formatting with width
    t.ok("{:4d}", "  65", 'A');
    t.ok("{:04x}", "0041", 'A');
    t.ok("{:+d}", "+65", 'A');
    t.ok("{: d}", " 65", 'A');

    // Alternate forms
    t.ok("{:#x}", "0x41", 'A');
    t.ok("{:#X}", "0X41", 'A');
    t.ok("{:#o}", "0101", 'A');
    t.ok("{:#b}", "0b1000001", 'A');
    t.ok("{:#B}", "0B1000001", 'A');

    // Zero character
    //{ LIT("{:c}"),    LIT("\0"),        fmt::format_error::none,           { '\0' } },
    t.ok("{:d}", "0", '\0');
    t.ok("{:#x}", "0x0", '\0');

    // Invalid character format
    t.fails("{:.2c}", fe_format, 'A');

    // Invalid integer format (forwarded to integer formatter)
    t.fails("{:D}", fe_format, 'A');
    t.fails("{:O}", fe_format, 'A');
    t.fails("{:f}", fe_format, 'A');
    t.fails("{:g}", fe_format, 'A');
    t.fails("{:.2d}", fe_format, 'A');
    t.fails("{:z}", fe_format, 'A');
    t.fails("{:1.0d}", fe_format, 'A');

    // escaped character
    t.ok("{:?}", "'A'", 'A');
    t.ok("{:?}", "'\\\\'", '\\');
    t.ok("{:?}", "'\\''", '\'');
    t.ok("{:?}", "'\\n'", '\n');
    t.ok("{:?}", "'\\t'", '\t');
    t.ok("{:?}", "'\\r'", '\r');
    t.ok("{:?}", "'\\x01'", char(0x01));
    t.ok("{:?}", "'\\x7f'", char(0x7f));

    // width + center alignment, '*' fill
    t.ok("{:*^7?}", "**'A'**", 'A');
}

VX_TEST_CASE(format_character)
{
    VX_TEST_FOR_ALL_CHARS(character_cases);
}

template <typename C>
void bool_cases()
{
    const format_cases<C> t;

    // Default / boolean formatting
    t.ok("{}", "true", true);
    t.ok("{}", "false", false);

    // Explicit boolean formatting
    t.ok("{:s}", "true", true);
    t.ok("{:s}", "false", false);

    // Width and alignment
    t.ok("{:6}", "true  ", true);
    t.ok("{:6}", "false ", false);
    t.ok("{:<6}", "true  ", true);
    t.ok("{:<6}", "false ", false);
    t.ok("{:^6}", " true ", true);
    t.ok("{:^7}", " false ", false);
    t.ok("{:>6}", "  true", true);
    t.ok("{:>7}", "  false", false);
    t.ok("{:*^6}", "*true*", true);
    t.ok("{:*^7}", "*false*", false);

    // Alternate boolean representations (if supported)
    t.ok("{:d}", "1", true);
    t.ok("{:d}", "0", false);

    // Invalid boolean formats
    t.fails("{:S}", fe_format, true);
    t.fails("{:c}", fe_format, true);
    t.fails("{:f}", fe_format, true);
    t.fails("{:.2s}", fe_format, true);
    t.fails("{:z}", fe_format, true);
}

VX_TEST_CASE(format_bool)
{
    VX_TEST_FOR_ALL_CHARS(bool_cases);
}

//==============================================================================
// strings
//==============================================================================

template <typename C>
void string_cases()
{
    const format_cases<C> t;

    // literal formatting
    // Default literal formatting
    t.ok("{}", "hello", "hello");
    t.ok("{}", "", "");
    t.ok("{}", "A", "A");

    // Explicit string formatting
    t.ok("{:s}", "hello", "hello");
    t.ok("{:s}", "", "");
    t.ok("{:s}", "A", "A");

    // Width and alignment
    t.ok("{:8}", "hello   ", "hello");
    t.ok("{:<8}", "hello   ", "hello");
    t.ok("{:>8}", "   hello", "hello");
    t.ok("{:^8}", " hello  ", "hello");
    t.ok("{:*^9}", "**hello**", "hello");

    // String formatting with width and alignment
    t.ok("{:8s}", "hello   ", "hello");
    t.ok("{:<8s}", "hello   ", "hello");
    t.ok("{:>8s}", "   hello", "hello");
    t.ok("{:^8s}", " hello  ", "hello");

    // Precision / truncation
    t.ok("{:.0}", "", "hello");
    t.ok("{:.1}", "h", "hello");
    t.ok("{:.3}", "hel", "hello");
    t.ok("{:.5}", "hello", "hello");
    t.ok("{:.10}", "hello", "hello");

    // String formatting with precision
    t.ok("{:.0s}", "", "hello");
    t.ok("{:.3s}", "hel", "hello");
    t.ok("{:.5s}", "hello", "hello");

    // Width combined with precision
    t.ok("{:8.3}", "hel     ", "hello");
    t.ok("{:<8.3}", "hel     ", "hello");
    t.ok("{:>8.3}", "     hel", "hello");
    t.ok("{:^8.3}", "  hel   ", "hello");

    // Empty literal
    t.ok("{}", "", "");
    t.ok("{:4}", "    ", "");

    // Invalid literal format specs
    t.fails("{:+}", fe_format, "hello");
    t.fails("{:#}", fe_format, "hello");
    t.fails("{:d}", fe_format, "hello");
    t.fails("{:x}", fe_format, "hello");
    t.fails("{:S}", fe_format, "hello");

    // string formatting
    // Default literal formatting
    t.ok("{}", "hello", "hello");
    t.ok("{}", "", "");
    t.ok("{}", "A", "A");

    // Explicit string formatting
    t.ok("{:s}", "hello", "hello");
    t.ok("{:s}", "", "");
    t.ok("{:s}", "A", "A");

    // Invalid literal format specs
    t.fails("{:+}", fe_format, "hello");
    t.fails("{:#}", fe_format, "hello");
    t.fails("{:d}", fe_format, "hello");
    t.fails("{:x}", fe_format, "hello");
    t.fails("{:S}", fe_format, "hello");

    // Default literal formatting
    t.ok("{}", "hello", "hello");
    t.ok("{}", "", "");
    t.ok("{}", "A", "A");

    // Explicit string formatting
    t.ok("{:s}", "hello", "hello");
    t.ok("{:s}", "", "");
    t.ok("{:s}", "A", "A");

    // Invalid literal format specs
    t.fails("{:+}", fe_format, "hello");
    t.fails("{:#}", fe_format, "hello");
    t.fails("{:d}", fe_format, "hello");
    t.fails("{:x}", fe_format, "hello");
    t.fails("{:S}", fe_format, "hello");

    // escaped string
    t.ok("{:?}", "\"hi\"", "hi");
    t.ok("{:?}", "\"\"", "");

    // escapes
    t.ok("{:?}", "\"a\\\\b\"", "a\\b");
    t.ok("{:?}", "\"a\\\"b\"", "a\"b");
    t.ok("{:?}", "\"a\\nb\"", "a\nb");
    t.ok("{:?}", "\"a\\tb\"", "a\tb");
    t.ok("{:?}", "\"a\\rb\"", "a\rb");

    // non-printable / high bytes fall back to \xHH
    //{ LIT("{:?}"),     LIT("\"a\\x01b\""),  fmt::format_error::none, { SV{ LIT("a\x01b") } } },
    //{ LIT("{:?}"),     LIT("\"a\\x7fb\""),  fmt::format_error::none, { SV{ LIT("a\x7fb") } } },
    // precision truncates BEFORE escaping
    t.ok("{:.2?}", "\"he\"", "hello");

    // width + center alignment, '*' fill
    t.ok("{:*^10?}", "***\"hi\"***", "hi");
}

VX_TEST_CASE(format_string)
{
    VX_TEST_FOR_ALL_CHARS(string_cases);
}

//==============================================================================
// floats
//==============================================================================

template <typename C>
void float_cases()
{
    const format_cases<C> t;

    // Basic fixed formatting
    t.ok("{}", "42.000000", 42.0f);
    t.ok("{:f}", "42.000000", 42.0f);
    t.ok("{:.2f}", "42.00", 42.0f);

    // Signs
    t.ok("{:+.2f}", "+42.00", 42.0f);
    t.ok("{:+.2f}", "-42.00", -42.0f);
    t.ok("{: .2f}", " 42.00", 42.0f);
    t.ok("{: .2f}", "-42.00", -42.0f);

    // Fixed width and padding
    t.ok("{:10.2f}", "     42.00", 42.0f);
    t.ok("{:010.2f}", "0000042.00", 42.0f);
    t.ok("{:+010.2f}", "+000042.00", 42.0f);
    t.ok("{: 010.2f}", " 000042.00", 42.0f);
    t.ok("{:010.2f}", "-000042.00", -42.0f);

    // Fixed alignment
    t.ok("{:<10.2f}", "42.00     ", 42.0f);
    t.ok("{:^10.2f}", "  42.00   ", 42.0f);
    t.ok("{:>10.2f}", "     42.00", 42.0f);
    t.ok("{:*^10.2f}", "**42.00***", 42.0f);

    // Scientific notation (short exponent)
    t.ok("{:e}", "4.200000e1", 42.0f);
    t.ok("{:E}", "4.200000E1", 42.0f);
    t.ok("{:.2e}", "4.20e1", 42.0f);
    t.ok("{:.2E}", "4.20E1", 42.0f);

    // Scientific negative exponent
    t.ok("{:e}", "1.000000e-6", 0.000001f);
    t.ok("{:.2e}", "1.00e-6", 0.000001f);

    // Scientific positive exponent with alternate form
    t.ok("{:#e}", "4.200000e+1", 42.0f);
    t.ok("{:#.0e}", "4e+1", 42.0f);
    t.ok("{:#.2e}", "4.20e+1", 42.0f);

    // Scientific signs
    t.ok("{:+e}", "+4.200000e1", 42.0f);
    t.ok("{:+e}", "-4.200000e1", -42.0f);
    t.ok("{: e}", " 4.200000e1", 42.0f);

    // Scientific width/padding
    t.ok("{:12e}", "  4.200000e1", 42.0f);
    t.ok("{:012e}", "004.200000e1", 42.0f);
    t.ok("{:+012e}", "+04.200000e1", 42.0f);
    t.ok("{:+012e}", "-04.200000e1", -42.0f);
    t.ok("{: 012e}", " 04.200000e1", 42.0f);

    // Scientific alignment
    t.ok("{:<12.2e}", "4.20e1      ", 42.0f);
    t.ok("{:^12.2e}", "   4.20e1   ", 42.0f);
    t.ok("{:>12.2e}", "      4.20e1", 42.0f);

    // Hexadecimal floating point
    t.ok("{:a}", "0x1.500000p5", 42.0f);
    t.ok("{:A}", "0X1.500000P5", 42.0f);
    t.ok("{:.2a}", "0x1.50p5", 42.0f);
    t.ok("{:.2A}", "0X1.50P5", 42.0f);

    // Hex float signs
    t.ok("{:+a}", "+0x1.500000p5", 42.0f);
    t.ok("{:+a}", "-0x1.500000p5", -42.0f);
    t.ok("{: a}", " 0x1.500000p5", 42.0f);

    // Hex float alternate form
    t.ok("{:#a}", "0x1.500000p+5", 42.0f);
    t.ok("{:#.0a}", "0x1p+6", 64.0f);
    t.ok("{:+#a}", "+0x1.500000p+5", 42.0f);

    // Hex float width/padding
    t.ok("{:20a}", "        0x1.500000p5", 42.0f);
    t.ok("{:020a}", "0x000000001.500000p5", 42.0f);
    t.ok("{:+020a}", "+0x00000001.500000p5", 42.0f);

    // General formatting
    t.ok("{:g}", "42.000000", 42.0f);

    // Zero
    t.ok("{}", "0.000000", 0.0f);
    t.ok("{:+f}", "+0.000000", 0.0f);

    // Invalid types
    t.fails("{:d}", fe_format, 42.0f);
    t.fails("{:x}", fe_format, 42.0f);
    t.fails("{:b}", fe_format, 42.0f);
    t.fails("{:.2d}", fe_format, 42.0f);
}

VX_TEST_CASE(format_float)
{
    VX_TEST_FOR_ALL_CHARS(float_cases);
}

template <typename C>
void float_special_cases()
{
    const format_cases<C> t;

    using limits = std::numeric_limits<float>;
    const float nan = limits::quiet_NaN();
    const float pos_inf = limits::infinity();
    const float neg_inf = -pos_inf;
    const float neg_zero = -0.0f;

    // Nan
    t.ok("{}", "nan", nan);
    t.ok("{:f}", "nan", nan);
    t.ok("{:e}", "nan", nan);
    t.ok("{:E}", "NAN", nan);
    t.ok("{:a}", "nan", nan);
    t.ok("{:A}", "NAN", nan);
    t.ok("{:g}", "nan", nan);
    t.ok("{:G}", "NAN", nan);

    // sign handling
    t.ok("{:+f}", "+nan", nan);
    t.ok("{: f}", " nan", nan);

    // width/alignment
    t.ok("{:8f}", "     nan", nan);
    t.ok("{:<8f}", "nan     ", nan);
    t.ok("{:^8f}", "  nan   ", nan);
    t.ok("{:*^8f}", "**nan***", nan);

    // zero padding
    t.ok("{:08f}", "00000nan", nan);
    t.ok("{:+08f}", "+0000nan", nan);
    t.ok("{: 08f}", " 0000nan", nan);

    // inf
    t.ok("{}", "inf", pos_inf);
    t.ok("{:f}", "inf", pos_inf);
    t.ok("{:e}", "inf", pos_inf);
    t.ok("{:E}", "INF", pos_inf);
    t.ok("{:a}", "inf", pos_inf);
    t.ok("{:A}", "INF", pos_inf);
    t.ok("{:g}", "inf", pos_inf);
    t.ok("{:G}", "INF", pos_inf);

    // sign handling
    t.ok("{:+f}", "+inf", pos_inf);
    t.ok("{: f}", " inf", pos_inf);

    // width/alignment
    t.ok("{:8f}", "     inf", pos_inf);
    t.ok("{:<8f}", "inf     ", pos_inf);
    t.ok("{:^8f}", "  inf   ", pos_inf);
    t.ok("{:*^8f}", "**inf***", pos_inf);

    // zero padding
    t.ok("{:08f}", "00000inf", pos_inf);
    t.ok("{:+08f}", "+0000inf", pos_inf);
    t.ok("{: 08f}", " 0000inf", pos_inf);

    // -inf
    t.ok("{}", "-inf", neg_inf);
    t.ok("{:f}", "-inf", neg_inf);
    t.ok("{:e}", "-inf", neg_inf);
    t.ok("{:E}", "-INF", neg_inf);
    t.ok("{:a}", "-inf", neg_inf);
    t.ok("{:A}", "-INF", neg_inf);
    t.ok("{:g}", "-inf", neg_inf);
    t.ok("{:G}", "-INF", neg_inf);

    // width/alignment
    t.ok("{:8f}", "    -inf", neg_inf);
    t.ok("{:<8f}", "-inf    ", neg_inf);
    t.ok("{:^8f}", "  -inf  ", neg_inf);
    t.ok("{:*^8f}", "**-inf**", neg_inf);

    // zero padding
    t.ok("{:08f}", "-0000inf", neg_inf);
    t.ok("{:+08f}", "-0000inf", neg_inf);

    // -0
    t.ok("{}", "-0.000000", neg_zero);
    t.ok("{:f}", "-0.000000", neg_zero);
    t.ok("{:.2f}", "-0.00", neg_zero);
    t.ok("{:+.2f}", "-0.00", neg_zero);
    t.ok("{: .2f}", "-0.00", neg_zero);
    t.ok("{:08.2f}", "-0000.00", neg_zero);
    t.ok("{:+08.2f}", "-0000.00", neg_zero);
    t.ok("{:e}", "-0.000000e0", neg_zero);
    t.ok("{:E}", "-0.000000E0", neg_zero);
    t.ok("{:a}", "-0x0.000000p0", neg_zero);
    t.ok("{:A}", "-0X0.000000P0", neg_zero);

    // large precision should not affect output
    t.ok("{:.2000f}", "inf", pos_inf);
    t.ok("{:.2000e}", "inf", pos_inf);
    t.ok("{:.2000a}", "inf", pos_inf);
    t.ok("{:.2000f}", "nan", nan);
    t.ok("{:.2000e}", "nan", nan);
    t.ok("{:.2000a}", "nan", nan);
}

VX_TEST_CASE(format_float_special)
{
    VX_TEST_FOR_ALL_CHARS(float_special_cases);
}

//==============================================================================
// pointers
//==============================================================================

template <typename C>
void pointer_cases()
{
    const format_cases<C> t;

    // Basic formatting
    t.ok("{}", "0x2a", ptr(0x2a));
    t.ok("{:p}", "0x2a", ptr(0x2a));
    t.ok("{:P}", "0X2A", ptr(0x2a));

    // Null pointer
    t.ok("{}", "0x0", ptr(0));
    t.ok("{:p}", "0x0", ptr(0));
    t.ok("{:P}", "0X0", ptr(0));

    // Larger address
    t.ok("{}", "0xdeadbeef", ptr(0xdeadbeef));
    t.ok("{:P}", "0XDEADBEEF", ptr(0xdeadbeef));

    // Alignment
    t.ok("{:<12p}", "0x2a        ", ptr(0x2a));
    t.ok("{:^12p}", "    0x2a    ", ptr(0x2a));
    t.ok("{:>12p}", "        0x2a", ptr(0x2a));
    t.ok("{:*^12p}", "****0x2a****", ptr(0x2a));
    t.ok("{:*^11p}", "***0x2a****", ptr(0x2a));
    t.ok("{:<12P}", "0X2A        ", ptr(0x2a));
    t.ok("{:^12P}", "    0X2A    ", ptr(0x2a));
    t.ok("{:>12P}", "        0X2A", ptr(0x2a));
    t.ok("{:*^12P}", "****0X2A****", ptr(0x2a));
    t.ok("{:*^11P}", "***0X2A****", ptr(0x2a));

    // Invalid type specifiers (pointers shouldn't accept numeric-style specs)
    t.fails("{:d}", fe_format, ptr(0x2a));
    t.fails("{:x}", fe_format, ptr(0x2a));
    t.fails("{:+p}", fe_format, ptr(0x2a));
    t.fails("{:#p}", fe_format, ptr(0x2a));
    t.fails("{:.2p}", fe_format, ptr(0x2a));
    t.fails("{:012p}", fe_format, ptr(0x2a));
}

VX_TEST_CASE(format_pointer)
{
    VX_TEST_FOR_ALL_CHARS(pointer_cases);
}

//==============================================================================
// custom type
//==============================================================================

template <typename C>
void custom_cases()
{
    const format_cases<C> t;

    // Default formatter
    t.ok("{}", "{1,2}", point{ 1, 2 });
    t.ok("{}", "{-5,8}", point{ -5, 8 });

    // Explicit custom type
    t.ok("{:p}", "{1,2}", point{ 1, 2 });

    // Width and alignment
    t.ok("{:10}", "     {1,2}", point{ 1, 2 });
    t.ok("{:<10}", "{1,2}     ", point{ 1, 2 });
    t.ok("{:>10}", "     {1,2}", point{ 1, 2 });
    t.ok("{:^10}", "  {1,2}   ", point{ 1, 2 });
    t.ok("{:*>10}", "*****{1,2}", point{ 1, 2 });
    t.ok("{:*<10}", "{1,2}*****", point{ 1, 2 });
    t.ok("{:*^10}", "**{1,2}***", point{ 1, 2 });

    // Negative values
    t.ok("{}", "{-10,-20}", point{ -10, -20 });

    // Invalid formatter type
    t.fails("{:x}", fe_format, point{ 1, 2 });
    t.fails("{:d}", fe_format, point{ 1, 2 });
    t.fails("{:s}", fe_format, point{ 1, 2 });

    // Invalid format syntax
    t.fails("{:", fe_format, point{ 1, 2 });
    t.fails("{:.2}", fe_format, point{ 1, 2 });
    t.fails("{:+}", fe_format, point{ 1, 2 });
    t.fails("{:#}", fe_format, point{ 1, 2 });
    t.fails("{:04}", fe_format, point{ 1, 2 });
}

VX_TEST_CASE(format_custom)
{
    VX_TEST_FOR_ALL_CHARS(custom_cases);
}

//==============================================================================
// precision beyond what the conversion needs
//==============================================================================

// Precision past the last digit that a value can have is filled with zeros.
template <typename C>
void long_precision()
{
    const format_cases<C> t;
    const std::string zeros(1138, '0');

    const auto wide = [](const std::string& s) { return std::basic_string<C>(s.begin(), s.end()); };

    t.expect("{:.1138f}", wide("1." + zeros), 1.0);
    t.expect("{:.1138F}", wide("1." + zeros), 1.0f);
    t.expect("{:.1138e}", wide("1." + zeros + "e0"), 1.0);
    t.expect("{:.1138E}", wide("1." + zeros + "E0"), 1.0f);
    t.expect("{:.1138a}", wide("0x1." + zeros + "p0"), 1.0);
    t.expect("{:.1138A}", wide("0X1." + zeros + "P0"), 1.0f);

    // padding goes around the extra zeros, and the exponent after them
    t.expect("{:*^1150.1138e}", wide("***-1." + zeros + "e0****"), -1.0);
    t.expect("{:01150.1138e}", wide("-00000001." + zeros + "e0"), -1.0);
}

VX_TEST_CASE(format_long_precision)
{
    VX_TEST_FOR_ALL_CHARS(long_precision);
}

// The smallest subnormals have the most digits of any value.
VX_TEST_CASE(format_min_subnormal)
{
    const std::string float_digits = std::string(44, '0') +
        "14012984643248170709237295"
        "8328991613128026194187651577175706828388979108268586060148663818836212"
        "158203125";

    const std::string double_digits = std::string(323, '0') +
        "494065645841246544176568792"
        "8682213723650598026143247644255856825006755072702087518652998363616359"
        "9237979656469544571773092665671035593979639877479601078187812630071319"
        "0311404527845817167848982103688718636056998730723050006387409153564984"
        "3873124733972731696151400317153853980741262385655911710266585566867681"
        "8703956031062493194527159149245532930545654440112748012970999954193198"
        "9409080416563324524757147869014726780159355238611550134803526493472019"
        "3790268107107491703332226844753335720832431936092382893458368060106011"
        "5061698097530783422773183292479049825247307763759272478746560847782037"
        "3446969953364701797267771758512566055119913150489110145103786273816725"
        "0955837389733598993664809941164205702637090279242767544565229087538682"
        "506419718265533447265625";

    const format_cases<char> t;
    t.expect("{:.149f}", "0." + float_digits, std::numeric_limits<float>::denorm_min());
    t.expect("{:.213f}", "0." + float_digits + std::string(64, '0'), std::numeric_limits<float>::denorm_min());
    t.expect("{:.1074f}", "0." + double_digits, std::numeric_limits<double>::denorm_min());
    t.expect("{:.1138f}", "0." + double_digits + std::string(64, '0'), std::numeric_limits<double>::denorm_min());
}

//==============================================================================
// argument types
//==============================================================================

VX_TEST_CASE(format_integer_types)
{
    const format_cases<char> t;

    t.ok("{}", "-128", std::numeric_limits<signed char>::min());
    t.ok("{}", "255", std::numeric_limits<unsigned char>::max());
    t.ok("{}", "-32768", std::numeric_limits<short>::min());
    t.ok("{}", "65535", std::numeric_limits<unsigned short>::max());
    t.ok("{}", "-2147483648", std::numeric_limits<int>::min());
    t.ok("{}", "4294967295", std::numeric_limits<unsigned int>::max());
    t.ok("{}", "-9223372036854775808", std::numeric_limits<long long>::min());
    t.ok("{}", "18446744073709551615", std::numeric_limits<unsigned long long>::max());
    t.ok("{} {}", "-1 1", -1L, 1UL);
    t.ok("{} {}", "1.500000 -1.500000", 1.5f, -1.5);

    // the longest integer results
    t.ok("{:#b}", "-0b1000000000000000000000000000000000000000000000000000000000000000", std::numeric_limits<long long>::min());
    t.ok("{:#b}", "0b1111111111111111111111111111111111111111111111111111111111111111", std::numeric_limits<unsigned long long>::max());
    t.ok("{:#x}", "-0x8000000000000000", std::numeric_limits<long long>::min());
}

// A character of another type is converted to the type of the output.
VX_TEST_CASE(format_other_characters)
{
    format_cases<char32_t>{}.ok("{} {:d} {:#x}", "A 65 0x41", 'A', 'A', 'A');
    format_cases<char16_t>{}.ok("{:^5c}", "  A  ", 'A');

#if VX_HAVE_STD_CHAR8_T
    format_cases<char>{}.ok("{} {:d} {:<4c}|", "A 65 A   |", u8'A', u8'A', u8'A');
    format_cases<char8_t>{}.ok("{} {:d} {:<4c}|", "A 65 A   |", 'A', 'A', 'A');
#endif

    const format_cases<char32_t> t;
    t.expect("{}", U"\u03A9", u'\u03A9');
    t.expect("{:^5c}", U"  \u03A9  ", u'\u03A9');
    t.expect("{:d} {:#x}", U"937 0x3a9", u'\u03A9', u'\u03A9');
}

VX_TEST_CASE(format_string_types)
{
    char mutable_array[16] = "abc";
    char* mutable_pointer = mutable_array;
    const char* pointer = "abc";

    EXPECT(fmt::format("{}|", "abc") == "abc|");
    EXPECT(fmt::format("{}|", pointer) == "abc|");
    EXPECT(fmt::format("{}|", mutable_pointer) == "abc|");
    EXPECT(fmt::format("{}|", mutable_array) == "abc|"); // not all 16
    EXPECT(fmt::format("{}|", string("abc")) == "abc|");
    EXPECT(fmt::format("{}|", string_view("abc")) == "abc|");
    EXPECT(fmt::format("{}|", str::basic_static_string<char, 8>("abc")) == "abc|");
    EXPECT(fmt::format("{}|", std::string("abc")) == "abc|");
    EXPECT(fmt::format("{}|", std::string_view("abc")) == "abc|");

    // an array doesn't need a terminator
    const char full[3] = { 'a', 'b', 'c' };
    EXPECT(fmt::format("{}|", full) == "abc|");

    // nulls inside of a sized string are kept
    EXPECT(fmt::format("{}", std::string("a\0b", 3)).size() == 3);
}

VX_TEST_CASE(format_pointer_types)
{
    int i = 0;
    int* p = &i;
    const int* cp = &i;
    const void* cv = &i;

    const string expected = fmt::format("{}", static_cast<void*>(&i));
    EXPECT(fmt::format("{}", p) == expected);
    EXPECT(fmt::format("{}", cp) == expected);
    EXPECT(fmt::format("{}", cv) == expected);
    EXPECT(fmt::format("{}", nullptr) == "0x0");
}

// Arguments can be const, temporaries, or too big to copy.
struct no_copy
{
    no_copy() = default;
    no_copy(const no_copy&) = delete;
    no_copy& operator=(const no_copy&) = delete;
};

template <typename C>
struct vx::fmt::formatter<no_copy, C> : basic_format_spec<C>
{
    constexpr bool parse(const basic_parse_context<C>& ctx) noexcept
    {
        return ctx.parse_basic_spec(*this);
    }

    constexpr format_error format(basic_format_context<C>& ctx, const no_copy&) const noexcept
    {
        ctx.push(C('<'));
        ctx.fill(C('-'), 3);
        ctx.push(C('>'));
        return format_error::none;
    }
};

VX_TEST_CASE(format_custom_argument)
{
    const no_copy a;
    no_copy b;
    EXPECT(fmt::format("{}{}{}", a, b, no_copy{}) == "<---><---><--->");
}

// A type that formats like an int, by passing its value on.
struct id
{
    int value;
};

template <typename C>
struct vx::fmt::formatter<id, C> : vx::fmt::formatter<int, C>
{
    constexpr format_error format(basic_format_context<C>& ctx, const id& v) const noexcept
    {
        return vx::fmt::formatter<int, C>::format(ctx, v.value);
    }
};

VX_TEST_CASE(format_derived_formatter)
{
    const format_cases<char> t;
    t.ok("{} {:05} {:#x}", "42 -0042 0x2a", id{ 42 }, id{ -42 }, id{ 42 });
    t.fails("{:s}", fe_format, id{ 42 });
    t.fails("{:.2}", fe_format, id{ 42 });
}

struct not_formattable
{};

VX_TEST_CASE(format_traits)
{
    VX_STATIC_CHECK(fmt::is_formattable<int, char>::value);
    VX_STATIC_CHECK(fmt::is_formattable<double, char>::value);
    VX_STATIC_CHECK(fmt::is_formattable<const char*, char>::value);
    VX_STATIC_CHECK(fmt::is_formattable<string, char>::value);
    VX_STATIC_CHECK(fmt::is_formattable<void*, char>::value);
    VX_STATIC_CHECK(fmt::is_formattable<point, char>::value);
    VX_STATIC_CHECK(!fmt::is_formattable<not_formattable, char>::value);
    VX_STATIC_CHECK(!fmt::is_formattable<wstring, char>::value);
}

//==============================================================================
// entry points
//==============================================================================

VX_TEST_CASE(format_entry_points)
{
    char buf[32];
    const auto written = [&](fmt::format_result r) { return r.err == fe_none ? std::string(buf, r.count) : std::string("?"); };

    const std::string std_fmt = "{}-{}";
    const char* ptr_fmt = "{}-{}";

    // into a buffer
    EXPECT(written(fmt::format(buf, "{}-{}", 1, 2)) == "1-2");
    EXPECT(written(fmt::format(buf, std_fmt, 1, 2)) == "1-2");
    EXPECT(written(fmt::format(buf, 32, "{}-{}", 1, 2)) == "1-2");
    EXPECT(written(fmt::format(buf, sizeof(buf), std_fmt, 1, 2)) == "1-2");
    EXPECT(written(fmt::format(buf, sizeof(buf), string_view(ptr_fmt), 1, 2)) == "1-2");
    EXPECT(written(fmt::format(buf, sizeof(buf), ptr_fmt, 5, 1, 2)) == "1-2");

    // a number after a literal is an argument, never its size
    const size_t two = 2;
    EXPECT(written(fmt::format(buf, sizeof(buf), "{}-{}", two, 1)) == "2-1");

    // as a new string
    EXPECT(fmt::format("{}-{}", 1, 2) == "1-2");
    EXPECT(fmt::format(ptr_fmt, 1, 2) == "1-2");
    EXPECT(fmt::format(std_fmt, 1, 2) == "1-2");
    EXPECT(fmt::format(string_view("{}-{}"), 1, 2) == "1-2");
    EXPECT(fmt::format(L"{}-{}", 1, 2) == L"1-2");
    EXPECT(fmt::format("").size() == 0);

    // into an existing string, which is replaced
    string s = "something that was here before";
    EXPECT(fmt::format_string("{}-{}", s, 1, 2).err == fe_none);
    EXPECT(s == "1-2");
    std::string std_s;
    EXPECT(fmt::format_string(std_fmt, std_s, 1, 2).count == 3);
    EXPECT(std_s == "1-2");

    // a single value
    EXPECT(written(fmt::format_simple(buf, sizeof(buf), 42)) == "42");
    EXPECT(written(fmt::format_simple(buf, sizeof(buf), "abc")) == "abc");
    EXPECT(written(fmt::format_simple(buf, sizeof(buf), point{ 1, 2 })) == "{1,2}");
    EXPECT(fmt::format_simple(buf, 1, 42).err == fe_buffer);
    EXPECT(fmt::format_simple(2.5) == "2.500000");
    EXPECT(fmt::format_simple('c') == "c");
    EXPECT(fmt::format_simple(true) == "true");
    EXPECT(fmt::format_simple_as<wchar_t>(42) == L"42");
    EXPECT(fmt::format_simple(s, -7).count == 2);
    EXPECT(s == "-7");
}

// Results much longer than the first size that is tried.
VX_TEST_CASE(format_growing)
{
    const std::string big(5000, 'x');
    string s;

    EXPECT(fmt::format_string("<{}>{:>3000}", s, big, 1).count == 8002);
    EXPECT(s.size() == 8002 && s[0] == '<' && s[5001] == '>' && s[8001] == '1');

    // an error keeps what came before it
    EXPECT(fmt::format_string("{}{", s, big).err == fe_format);
    EXPECT(s.size() == 5000);

    // a string that can't grow any further
    small_string small;
    EXPECT(fmt::format_string("{}", small, 1234).err == fe_none);
    EXPECT(small.len == 4);
    EXPECT(fmt::format_string("{}", small, 12345).err == fe_allocation);

    str::basic_static_string<char, 20> fixed;
    EXPECT(fmt::format_string("{:20}", fixed, 7).err == fe_none);
    EXPECT(fixed.size() == 20);
    EXPECT(fmt::format_string("{:21}", fixed, 7).err == fe_allocation);
}

//==============================================================================
// constexpr
//==============================================================================

template <size_t N, typename... Args>
constexpr bool formats_to(const char (&expected)[N], string_view fmt, const Args&... args)
{
    char buf[64] = {};
    const fmt::format_result res = fmt::format(buf, fmt, args...);
    return res.err == format_error::none && string_view(buf, res.count) == string_view(expected);
}

VX_TEST_CASE(format_constexpr)
{
#if VX_HAVE_IS_CONSTANT_EVALUATED
    VX_STATIC_CHECK(formats_to("a {b} c", "a {{b}} c"));
    VX_STATIC_CHECK(formats_to("42 -7", "{} {}", 42, -7));
    VX_STATIC_CHECK(formats_to("0x00ff|   1", "{:#06x}|{:4}", 255, 1u));
    VX_STATIC_CHECK(formats_to("abc  |a", "{:5}|{}", "abc", 'a'));
    VX_STATIC_CHECK(formats_to("true|  false", "{}|{:>7}", true, false));
    VX_STATIC_CHECK(formats_to("'\\n' \"x\"", "{:?} {:?}", '\n', "x"));
    VX_STATIC_CHECK(formats_to("3.14 1.000000e10", "{:.2f} {}", 3.14159, 1e10));
#else
    VX_SKIP("needs is_constant_evaluated");
#endif
}

//==============================================================================
// regressions
//==============================================================================

// A format string that ends inside of a replacement field was read past its end.
template <typename C>
void truncated_field_cases()
{
    const format_cases<C> t;
    t.fails("{", fe_format, 42);
    t.fails("{0", fe_format, 42);
    t.fails("{12", fe_format, 42);
    t.fails("{:", fe_format, 42);
    t.fails("{:>", fe_format, 42);
    t.fails("{:>8", fe_format, 42);
    t.fails("{:.", fe_format, 1.0);
    t.fails("}", fe_format, 42);
}

VX_TEST_CASE(format_regression_truncated_field)
{
    VX_TEST_FOR_ALL_CHARS(truncated_field_cases);
}

// Pointers are numbers, so they align right by default, like the scanner expects.
VX_TEST_CASE(format_regression_pointer_alignment)
{
    format_cases<char>{}.ok("{:8}|{:8p}", "    0x2a|    0x2a", ptr(0x2a), ptr(0x2a));
}

// A char above 127 is negative on most platforms, and was sign extended when
// written as a wider character: 0xFFFFFFE9 instead of 0xE9.
VX_TEST_CASE(format_regression_negative_char)
{
    format_cases<char>{}.ok("{:d} {:x} {:?}", "233 e9 '\\xe9'", '\xE9', '\xE9', '\xE9');

    const format_cases<char32_t> t;
    t.expect("{}", U"\u00E9", '\xE9');
    t.expect("{:d} {:x}", U"233 e9", '\xE9', '\xE9');
}

// Only the low byte of wide characters was escaped.
VX_TEST_CASE(format_regression_escape_wide)
{
    const format_cases<char32_t> t;
    t.expect("{:?}", U"'\u03A9'", U'\u03A9');
    t.expect("{:?}", U"\"a\u03A9\"", u32string_view(U"a\u03A9"));
    t.expect("{:?}", U"'\\xe9'", U'\u00E9');
}

// Sizes near the limit of size_t overflowed the math of the padding. Anything
// above 2^31 - 1 is rejected now.
VX_TEST_CASE(format_regression_huge_sizes)
{
    const format_cases<char> t;
    t.fails("{:18446744073709551615}", fe_format, 42);
    t.fails("{:.18446744073709551615f}", fe_format, 1.0);
    t.fails("{:2147483648}", fe_format, 42);
    t.fails("{2147483648}", fe_format, 42);
    t.fails("{:.2147483648}", fe_format, "abc");

    // accepted, and fills whatever is there
    t.fails("{:2147483647}", fe_buffer, 42);
    t.fails("{:.2147483647f}", fe_buffer, 1.0);
    t.fails("{:>2147483647.2147483647e}", fe_buffer, 1.0);
}

// The context of a custom formatter held the '}' for "{}", but not for "{:}".
struct spec_size
{};

template <typename C>
struct vx::fmt::formatter<spec_size, C> : basic_format_spec<C>
{
    size_t size = 0;

    constexpr bool parse(const basic_parse_context<C>& ctx) noexcept
    {
        size = ctx.size();
        return true;
    }

    format_error format(basic_format_context<C>& ctx, const spec_size&) const noexcept
    {
        ctx.push(static_cast<C>('0' + size));
        return format_error::none;
    }
};

VX_TEST_CASE(format_regression_spec_context)
{
    format_cases<char>{}.ok("{}{:}{:abc}", "003", spec_size{}, spec_size{}, spec_size{});
    format_cases<char>{}.ok("{0}{0:}{0:abc}", "003", spec_size{});
}

// The new size of a string wrapped around for huge requests. It was then made
// smaller, and written to as if it had the space.
struct huge_reserve
{};

template <typename C>
struct vx::fmt::formatter<huge_reserve, C> : basic_format_spec<C>
{
    constexpr bool parse(const basic_parse_context<C>&) noexcept
    {
        return true;
    }

    format_error format(basic_format_context<C>& ctx, const huge_reserve&) const noexcept
    {
        constexpr size_t max = static_cast<size_t>(-1);
        const bool any = ctx.reserve(max) || ctx.reserve(max - 1) || ctx.reserve(max / 2);
        ctx.push(any ? C('y') : C('n'));
        return format_error::none;
    }
};

VX_TEST_CASE(format_regression_huge_reserve)
{
    EXPECT(fmt::format("abc{}", huge_reserve{}) == "abcn");
}

// a format string in an array ends at the terminator, not at the end of the array
VX_TEST_CASE(format_regression_array_text)
{
    const char padded[16] = "x{}y";
    const wchar_t wide[16] = L"x{}y";
    const char full[4] = { 'x', '{', '}', 'y' }; // no terminator
    const char reused[16] = "x{}y\0{} old";
    const char empty[4] = {};

    EXPECT(fmt::format(padded, 1) == "x1y");
    EXPECT(fmt::format(wide, 1) == L"x1y");
    EXPECT(fmt::format(full, 1) == "x1y");
    EXPECT(fmt::format(reused, 1) == "x1y");
    EXPECT(fmt::format(empty).size() == 0);

    char buf[32];
    EXPECT(fmt::format(buf, padded, 1).count == 3);
    EXPECT(fmt::format(buf, sizeof(buf), padded, 1).count == 3);
    string s;
    EXPECT(fmt::format_string(padded, s, 1).count == 3 && s == "x1y");

    // the same as for an argument. A view keeps everything.
    EXPECT(fmt::format("{}", padded) == "x{}y");
    EXPECT(fmt::format("a\0b").size() == 1);
    EXPECT(fmt::format(string_view("a\0b", 3)).size() == 3);
}

int main(int argc, char** argv)
{
    return VX_RUN_TESTS(argc, argv);
}
