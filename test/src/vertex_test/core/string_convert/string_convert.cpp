// Tests for vx::strconv: integer, hex and floating point conversion.
//
// Every expected value is written out here or in the tables next to this file;
// nothing is compared against the standard library.
//
// A failure prints the type, the character type, the input, the options and both
// results. Failures from a table also name the table and index. Run one group
// with --filter, e.g. --filter float_to_string.

#include <array>
#include <cstdint>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>
#include <vector>

#define VX_STRING_CONVERT_BASE_36_SUPPORT
#define VX_STRING_CONVERT_IND_NAN_SUPPORT
#define VX_STRING_CONVERT_SNAN_SUPPORT

#include "vertex/base/float/float_bits.hpp"
#include "vertex/core/string/static_string.hpp"
#include "vertex/core/string_convert/from_string.hpp"
#include "vertex/core/string_convert/to_string.hpp"
#include "vertex_test/base/string/test_common.hpp"
#include "vertex_test/test.hpp"

#include "vertex_test/core/string_convert/test_base.hpp"

#include "vertex_test/core/string_convert/integer_to_string_test_data.hpp"

#include "vertex_test/core/string_convert/float_fixed_to_string_test_cases.hpp"
#include "vertex_test/core/string_convert/float_from_string_test_cases.hpp"
#include "vertex_test/core/string_convert/float_hex_to_string_test_cases.hpp"
#include "vertex_test/core/string_convert/float_scientific_to_string_test_cases.hpp"
#include "vertex_test/core/string_convert/float_to_string_test_cases.hpp"

#include "vertex_test/core/string_convert/double_fixed_to_string_test_cases_1.hpp"
#include "vertex_test/core/string_convert/double_fixed_to_string_test_cases_2.hpp"
#include "vertex_test/core/string_convert/double_fixed_to_string_test_cases_3.hpp"
#include "vertex_test/core/string_convert/double_fixed_to_string_test_cases_4.hpp"
#include "vertex_test/core/string_convert/double_from_string_test_cases.hpp"
#include "vertex_test/core/string_convert/double_hex_to_string_test_cases.hpp"
#include "vertex_test/core/string_convert/double_scientific_to_string_test_cases_1.hpp"
#include "vertex_test/core/string_convert/double_scientific_to_string_test_cases_2.hpp"
#include "vertex_test/core/string_convert/double_scientific_to_string_test_cases_3.hpp"
#include "vertex_test/core/string_convert/double_scientific_to_string_test_cases_4.hpp"
#include "vertex_test/core/string_convert/double_to_string_test_cases.hpp"

// The line of the caller, when used as a default argument. Without compiler
// support failures report line 0, and are found by their input instead.
#if VX_HAS_BUILTIN(__builtin_LINE) || (defined(__GNUC__) && !defined(__clang__)) || \
    (defined(_MSC_VER) && !defined(__clang__) && (_MSC_VER >= 1926))
    #define CASE_LINE __builtin_LINE()
#else
    #define CASE_LINE 0
#endif

#define LIT(x) VX_LIT(C, x)

// https://github.com/microsoft/STL/blob/020513e211529e7be30cb3e0ca310869701286da/tests/std/tests/P0067R5_charconv/test.cpp#L1012

//==============================================================================
// failure reporting
//==============================================================================

namespace {

// where the current case comes from, printed with each failure
struct case_context
{
    const char* table = nullptr;
    size_t index = 0;
};

case_context g_context;

// Prints the first few failures of a test in full and counts the rest.
struct report_scope
{
    static constexpr size_t max_reports = 5;
    static size_t count;

    report_scope() { count = 0; }

    ~report_scope()
    {
        if (count > max_reports)
        {
            std::fprintf(stderr, "  ... and %zu more failures in this test\n", count - max_reports);
        }
    }
};

size_t report_scope::count = 0;

template <typename T> constexpr const char* type_name() { return "?"; }
#define TYPE_NAME(T) template <> constexpr const char* type_name<T>() { return #T; }
TYPE_NAME(char)
TYPE_NAME(signed char)
TYPE_NAME(unsigned char)
TYPE_NAME(wchar_t)
#if defined(__cpp_lib_char8_t)
TYPE_NAME(char8_t)
#endif
TYPE_NAME(char16_t)
TYPE_NAME(char32_t)
TYPE_NAME(short)
TYPE_NAME(unsigned short)
TYPE_NAME(int)
TYPE_NAME(unsigned int)
TYPE_NAME(long)
TYPE_NAME(unsigned long)
TYPE_NAME(long long)
TYPE_NAME(unsigned long long)
TYPE_NAME(float)
TYPE_NAME(double)
#undef TYPE_NAME

// printable ascii as is, everything else as \{hex}; long strings are shortened
template <typename C>
std::string show(const C* s, size_t size)
{
    std::string r = "\"";
    for (size_t i = 0; i < size; ++i)
    {
        if (size > 80 && i == 40)
        {
            r += "...";
            i = size - 20;
        }

        const auto u = static_cast<uint32_t>(static_cast<typename std::make_unsigned<C>::type>(s[i]));
        if (u >= 0x20 && u < 0x7F)
        {
            r += static_cast<char>(u);
        }
        else
        {
            char tmp[16];
            std::snprintf(tmp, sizeof(tmp), "\\{%x}", static_cast<unsigned>(u));
            r += tmp;
        }
    }
    r += "\"";
    if (size > 80)
    {
        r += " (" + std::to_string(size) + " chars)";
    }
    return r;
}

template <typename T>
std::string show_value(T value)
{
    if constexpr (std::is_floating_point<T>::value)
    {
        using U = typename float_traits<T>::uint_type;
        char tmp[64];
        std::snprintf(tmp, sizeof(tmp), "%.17g (bits 0x%llx)", static_cast<double>(value),
            static_cast<unsigned long long>(bit::bit_cast<U>(value)));
        return tmp;
    }
    else
    {
        return std::to_string(value);
    }
}

const char* name_of(strconv::to_string_error e)
{
    switch (e)
    {
        case strconv::to_string_error::none: return "none";
        case strconv::to_string_error::buffer_too_small: return "buffer_too_small";
        case strconv::to_string_error::precision_too_large: return "precision_too_large";
        case strconv::to_string_error::allocation_failed: return "allocation_failed";
    }
    return "?";
}

const char* name_of(strconv::from_string_error e)
{
    switch (e)
    {
        case strconv::from_string_error::none: return "none";
        case strconv::from_string_error::invalid_argument: return "invalid_argument";
        case strconv::from_string_error::out_of_range: return "out_of_range";
        case strconv::from_string_error::buffer_too_small: return "buffer_too_small";
    }
    return "?";
}

const char* name_of(strconv::float_format f)
{
    switch (f)
    {
        case strconv::float_format::general: return "general";
        case strconv::float_format::fixed: return "fixed";
        case strconv::float_format::scientific: return "scientific";
        case strconv::float_format::hex: return "hex";
    }
    return "?";
}

std::string describe(const strconv::integer_to_string_format_options& f)
{
    std::string r = "base=" + std::to_string(f.base);
    if (f.uppercase) r += " uppercase";
    if (f.force_sign) r += " force_sign";
    return r;
}

template <typename C>
std::string describe(const strconv::float_to_string_format_options<C>& f)
{
    std::string r = std::string("format=") + name_of(f.format);
    r += " precision=" + (f.precision == strconv::detail::precision_unspecified ? std::string("default") : std::to_string(f.precision));
    if (f.decimal_point != static_cast<C>('.')) r += " decimal_point=" + show(&f.decimal_point, 1);
    if (f.uppercase) r += " uppercase";
    if (f.force_sign) r += " force_sign";
    if (f.force_exp_sign) r += " force_exp_sign";
    if (!f.round) r += " no_round";
    return r;
}

template <typename C>
std::string describe(const strconv::float_from_string_format_options<C>& f)
{
    std::string r = std::string("format=") + name_of(f.format);
    if (f.decimal_point != static_cast<C>('.')) r += " decimal_point=" + show(&f.decimal_point, 1);
    return r;
}

std::string describe(int base)
{
    return "base=" + std::to_string(base);
}

// `line` is the line of the failing case in this file
void report(int line, const std::string& what, const std::string& expected, const std::string& got)
{
    if (++report_scope::count > report_scope::max_reports)
    {
        // still marks the test as failed
        if (report_scope::count == report_scope::max_reports + 1)
        {
            vx::test::detail::check_failed(__FILE__, line, "further failures suppressed");
        }
        return;
    }

    std::string msg = what;
    if (g_context.table)
    {
        msg += "\n    table:    " + std::string(g_context.table) + "[" + std::to_string(g_context.index) + "]";
    }
    msg += "\n    expected: " + expected;
    msg += "\n    got:      " + got;
    vx::test::detail::check_failed(__FILE__, line, msg.c_str());
}

// a plain condition with a description of the case, for checks outside the helpers
#define EXPECT(cond, what) \
    do \
    { \
        if (!(cond)) report(__LINE__, what, #cond, "false"); \
    } while (0)

} // namespace

//==============================================================================
// helpers
//==============================================================================

// Local helpers, so the tests don't depend on the library under test.
template <typename C>
size_t str_length(const C* s)
{
    return std::char_traits<C>::length(s);
}

// ASCII-only conversion
template <typename C, typename S>
std::basic_string<C> widen(const S& s)
{
    const std::basic_string_view<typename std::decay<decltype(s[0])>::type> v(s);
    return std::basic_string<C>(v.begin(), v.end());
}

template <typename C>
bool all_of(const C* ptr, size_t count, C c)
{
    for (size_t i = 0; i < count; ++i)
    {
        if (ptr[i] != c)
        {
            return false;
        }
    }

    return true;
}

// Runs convert(buffer, size) with every size from 0 to just past the expected
// length. Short buffers must report buffer_too_small, and nothing outside the
// given range may ever be written.
template <typename C, typename Convert, typename Describe>
void check_every_buffer_size(int line, std::basic_string_view<C> correct, const Convert& convert, const Describe& what)
{
    // detect buffer underruns and overruns (specific values aren't important)
    constexpr size_t prefix = 20;
    constexpr size_t suffix = 30;
    constexpr size_t extra = 3;
    constexpr size_t space = 1 + 1076; // negative min subnormal double in fixed notation
    constexpr C fill_char = '@';

    std::array<C, prefix + space + suffix> buf;
    C* const first = buf.data() + prefix;

    for (size_t n = 0; n <= correct.size() + extra; ++n)
    {
        buf.fill(fill_char);
        const strconv::to_string_result res = convert(first, n);

        const bool fits = n >= correct.size();
        const bool result_ok = fits
            ? res.err == strconv::to_string_error::none && res.count == correct.size() &&
                std::basic_string_view<C>(first, res.count) == correct
            : res.err == strconv::to_string_error::buffer_too_small && res.count == 0;

        // [first, first + n) is unspecified on failure
        const C* const unused = fits ? first + correct.size() : first + n;
        const bool bounds_ok = all_of<C>(buf.data(), prefix, fill_char) && all_of<C>(unused, suffix, fill_char);

        if (!result_ok || !bounds_ok)
        {
            const size_t got_size = res.count <= space ? res.count : 0;
            report(line,
                what() + " buffer_size=" + std::to_string(n) + (bounds_ok ? "" : "  (wrote outside the buffer)"),
                fits ? show(correct.data(), correct.size()) : "buffer_too_small",
                show(first, got_size) + " count=" + std::to_string(res.count) + " err=" + name_of(res.err));
            return; // one report per case
        }
    }
}

template <typename T, typename C, typename Options>
void check_to_string(const T value, const Options& fmt, const std::basic_string_view<C> correct, int line = CASE_LINE)
{
    check_every_buffer_size<C>(line, correct,
        [&](C* buf, size_t n) { return strconv::to_string(value, buf, n, fmt); },
        [&]() {
            return std::string("to_string(") + type_name<T>() + " -> " + type_name<C>() + ") value=" +
                show_value(value) + " " + describe(fmt);
        });
}

enum class test_from_string_mode
{
    normal,
    signaling_nan
};

template <typename T>
struct optional
{
    optional()
        : has_value(false), value{}
    {}

    optional(const T& x)
        : has_value(true), value{ x }
    {}

    bool has_value;
    T value;
};

// value is compared bit for bit; on failure the output must be left alone,
// except that floats receive the clamped value when out of range
template <typename T, typename C, typename Options>
void test_from_string(
    const std::basic_string_view<C> input,
    const Options& fmt,
    const size_t correct_count,
    const strconv::from_string_error correct_err,
    optional<T> correct_value = {},
    const test_from_string_mode mode = test_from_string_mode::normal,
    int line = CASE_LINE)
{
    constexpr T unmodified = 111;
    T out = unmodified;
    const strconv::from_string_result res = strconv::from_string(input.data(), input.size(), out, fmt);

    const bool writes_value = correct_err == strconv::from_string_error::none ||
        (std::is_floating_point<T>::value && correct_err == strconv::from_string_error::out_of_range);

    bool value_ok = false;
    std::string expected_value;

    if (!writes_value)
    {
        value_ok = !correct_value.has_value && out == unmodified;
        expected_value = "unmodified";
    }
    else if constexpr (std::is_floating_point<T>::value)
    {
        if (mode == test_from_string_mode::signaling_nan)
        {
            value_ok = float_bits<T>{ out }.is_nan();
            expected_value = "a nan";
        }
        else
        {
            using U = typename float_traits<T>::uint_type;
            value_ok = correct_value.has_value && bit::bit_cast<U>(out) == bit::bit_cast<U>(correct_value.value);
            expected_value = show_value(correct_value.value);
        }
    }
    else
    {
        value_ok = correct_value.has_value && out == correct_value.value;
        expected_value = show_value(correct_value.value);
    }

    if (res.count != correct_count || res.err != correct_err || !value_ok)
    {
        report(line,
            std::string("from_string(") + type_name<C>() + " -> " + type_name<T>() + ") input=" +
                show(input.data(), input.size()) + " " + describe(fmt),
            "count=" + std::to_string(correct_count) + " err=" + name_of(correct_err) + " value=" + expected_value,
            "count=" + std::to_string(res.count) + " err=" + name_of(res.err) + " value=" + show_value(out));
    }
}

//==============================================================================
// integer
//==============================================================================

// converts both ways
template <typename I, typename C>
void check_integer(const I value, const strconv::integer_to_string_format_options& fmt, const std::basic_string_view<C> correct, int line = CASE_LINE)
{
    check_to_string(value, fmt, correct, line);
    test_from_string<I, C>(correct, fmt.base, correct.size(), fse_none, value, test_from_string_mode::normal, line);
}

template <typename I, typename C>
void test_integer_to_string()
{
    strconv::integer_to_string_format_options fmt;

    for (int base = 2; base <= 36; ++base)
    {
        fmt.base = base;

        check_integer<I, C>(static_cast<I>(0), fmt, LIT("0"));
        check_integer<I, C>(static_cast<I>(1), fmt, LIT("1"));

        // tests [3, 71]
        {
            const auto tmp = widen<C>(output_max_digit[base]);
            check_integer<I, C>(static_cast<I>(base * 2 - 1), fmt, tmp);
        }

        for (const auto& p : output_positive)
        {
            if (p.first <= static_cast<uint64_t>(std::numeric_limits<I>::max()))
            {
                const auto tmp = widen<C>(p.second[static_cast<size_t>(base)]);
                check_integer<I, C>(static_cast<I>(p.first), fmt, tmp);
            }
        }

        if constexpr (std::is_signed<I>::value)
        {
            check_integer<I, C>(static_cast<I>(-1), fmt, LIT("-1"));

            for (const auto& p : output_negative)
            {
                if (p.first >= static_cast<int64_t>(std::numeric_limits<I>::min()))
                {
                    const auto tmp = widen<C>(p.second[static_cast<size_t>(base)]);
                    check_integer<I, C>(static_cast<I>(p.first), fmt, tmp);
                }
            }
        }
    }

    fmt.base = 10;
    check_integer<I, C>(static_cast<I>(42), fmt, LIT("42"));
}

template <typename I, typename C>
void test_integer_from_string()
{
    using string_t = std::basic_string<C>;

    const string_t hundred_zeroes(100, '0');
    const string_t hundred_zeroes_and_11 = hundred_zeroes + LIT("11");
    const string_t minus_hundred_zeroes = string_t(LIT("-")) + hundred_zeroes;
    const string_t minus_hundred_zeroes_and_11 = LIT("-") + hundred_zeroes_and_11;
    const string_t plus_hundred_zeroes = string_t(LIT("+")) + hundred_zeroes;
    const string_t plus_hundred_zeroes_and_11 = LIT("+") + hundred_zeroes_and_11;

    const string_t hundred_ones(100, '1');
    const string_t hundred_ones_and_atatat = hundred_ones + LIT("@@@");
    const string_t minus_hundred_ones = string_t(LIT("-")) + hundred_ones;
    const string_t minus_hundred_ones_and_atatat = string_t(LIT("-")) + hundred_ones_and_atatat;
    const string_t plus_hundred_ones = string_t(LIT("+")) + hundred_ones;
    const string_t plus_hundred_ones_and_atatat = string_t(LIT("+")) + hundred_ones_and_atatat;

    for (int base = 2; base <= 36; ++base)
    {
        test_from_string<I, C>(LIT(""), base, 0, fse_inv_arg);   // no characters
        test_from_string<I, C>(LIT("@1"), base, 0, fse_inv_arg); // '@' is bogus
        test_from_string<I, C>(LIT(".1"), base, 0, fse_inv_arg); // '.' is bogus, for integers
                                                                 // "a minus sign is the only sign that may appear"
        test_from_string<I, C>(LIT(" 1"), base, 0, fse_inv_arg); // ' ' is bogus, no whitespace in subject sequence

        if constexpr (std::is_unsigned<I>::value)
        {                                                            // N4713 23.20.3 [charconv.from.chars]/3
            test_from_string<I, C>(LIT("-1"), base, 0, fse_inv_arg); // "and only if value has a signed type"
        }

        // N4713 23.20.3 [charconv.from.chars]/1 "[ Note: If the pattern allows for an optional sign,
        // but the string has no digit characters following the sign, no characters match the pattern. -end note ]"
        test_from_string<I, C>(LIT("-"), base, 0, fse_inv_arg);   // '-' followed by no characters
        test_from_string<I, C>(LIT("-@1"), base, 0, fse_inv_arg); // '-' followed by bogus '@'
        test_from_string<I, C>(LIT("-.1"), base, 0, fse_inv_arg); // '-' followed by bogus '.'
        test_from_string<I, C>(LIT("-+1"), base, 0, fse_inv_arg); // '-' followed by bogus '+'
        test_from_string<I, C>(LIT("- 1"), base, 0, fse_inv_arg); // '-' followed by bogus ' '
        test_from_string<I, C>(LIT("--1"), base, 0, fse_inv_arg); // '-' can't be repeated

        // Leading '+' is valid in this implementation (unlike std::from_string), so the same
        // "no digits following the sign" / "sign can't repeat or combine" rules apply to it.
        test_from_string<I, C>(LIT("+"), base, 0, fse_inv_arg);   // '+' followed by no characters
        test_from_string<I, C>(LIT("+@1"), base, 0, fse_inv_arg); // '+' followed by bogus '@'
        test_from_string<I, C>(LIT("+.1"), base, 0, fse_inv_arg); // '+' followed by bogus '.'
        test_from_string<I, C>(LIT("+-1"), base, 0, fse_inv_arg); // '+' followed by bogus '-'
        test_from_string<I, C>(LIT("+ 1"), base, 0, fse_inv_arg); // '+' followed by bogus ' '
        test_from_string<I, C>(LIT("++1"), base, 0, fse_inv_arg); // '+' can't be repeated

        std::array<C, 3> bogus_digits;
        size_t bogus_digit_count;

        if (base < 10)
        {
            bogus_digits = { static_cast<C>('0' + base), 'A', 'a' };
            bogus_digit_count = 3;
        }
        else
        {
            // '[' and '{' are bogus for base 36
            bogus_digits = { static_cast<C>('A' + (base - 10)), static_cast<C>('a' + (base - 10)) };
            bogus_digit_count = 2;
        }

        for (size_t i = 0; i < bogus_digit_count; ++i)
        {
            const C bogus = bogus_digits[i];
            test_from_string<I, C>(string_t(1, bogus) + LIT("1"), base, 0, fse_inv_arg);         // bogus digit (for this base)
            test_from_string<I, C>(string_t(LIT("-")) + bogus + LIT("1"), base, 0, fse_inv_arg); // '-' followed by bogus digit
            test_from_string<I, C>(string_t(LIT("+")) + bogus + LIT("1"), base, 0, fse_inv_arg); // '+' followed by bogus digit
        }

        // Test leading zeroes.
        test_from_string<I, C>(hundred_zeroes, base, 100, fse_none, static_cast<I>(0));
        test_from_string<I, C>(hundred_zeroes_and_11, base, 102, fse_none, static_cast<I>(base + 1));

        // Test negative zero and negative leading zeroes.
        if constexpr (std::is_signed<I>::value)
        {
            test_from_string<I, C>(LIT("-0"), base, 2, fse_none, static_cast<I>(0));
            test_from_string<I, C>(minus_hundred_zeroes, base, 101, fse_none, static_cast<I>(0));
            test_from_string<I, C>(minus_hundred_zeroes_and_11, base, 103, fse_none, static_cast<I>(-base - 1));
        }
        else
        {
            test_from_string<I, C>(LIT("-0"), base, 0, fse_inv_arg);
            test_from_string<I, C>(minus_hundred_zeroes, base, 0, fse_inv_arg);
            test_from_string<I, C>(minus_hundred_zeroes_and_11, base, 0, fse_inv_arg);
        }

        // Test explicit positive zero and positive leading zeroes. Valid for both signed and
        // unsigned types, since '+' never changes the sign of the parsed value.
        test_from_string<I, C>(LIT("+0"), base, 2, fse_none, static_cast<I>(0));
        test_from_string<I, C>(plus_hundred_zeroes, base, 101, fse_none, static_cast<I>(0));
        test_from_string<I, C>(plus_hundred_zeroes_and_11, base, 103, fse_none, static_cast<I>(base + 1));


        // N4713 23.20.3 [charconv.from.chars]/1 "The member ptr of the return value points to the
        // first character not matching the pattern, or has the value last if all characters match."
        test_from_string<I, C>(LIT("11"), base, 2, fse_none, static_cast<I>(base + 1));
        test_from_string<I, C>(LIT("11@@@"), base, 2, fse_none, static_cast<I>(base + 1));
        test_from_string<I, C>(LIT("+11"), base, 3, fse_none, static_cast<I>(base + 1));
        test_from_string<I, C>(LIT("+11@@@"), base, 3, fse_none, static_cast<I>(base + 1));

        // When overflowing, we need to keep consuming valid digits, in order to return ptr correctly.
        test_from_string<I, C>(hundred_ones, base, 100, fse_out_ran);
        test_from_string<I, C>(hundred_ones_and_atatat, base, 100, fse_out_ran);
        test_from_string<I, C>(plus_hundred_ones, base, 101, fse_out_ran);
        test_from_string<I, C>(plus_hundred_ones_and_atatat, base, 101, fse_out_ran);

        if constexpr (std::is_signed<I>::value)
        {
            test_from_string<I, C>(minus_hundred_ones, base, 101, fse_out_ran);
            test_from_string<I, C>(minus_hundred_ones_and_atatat, base, 101, fse_out_ran);
        }
        else
        {
            test_from_string<I, C>(minus_hundred_ones, base, 0, fse_inv_arg);
            test_from_string<I, C>(minus_hundred_ones_and_atatat, base, 0, fse_inv_arg);
        }
    }

    // N4713 23.20.3 [charconv.from.chars]/3 "The pattern is the expected form of the subject sequence
    // in the "C" locale for the given nonzero base, as described for strtol"
    // C11 7.22.1.4/3 "The letters from a (or A) through z (or Z) are ascribed the values 10 through 35"
    for (int i = 0; i < 26; ++i)
    {
        test_from_string<I, C>(string_t(1, static_cast<C>('A' + i)), 36, 1, fse_none, static_cast<I>(10 + i));
        test_from_string<I, C>(string_t(1, static_cast<C>('a' + i)), 36, 1, fse_none, static_cast<I>(10 + i));
    }

    // N4713 23.20.3 [charconv.from.chars]/3 "no "0x" or "0X" prefix shall appear if the value of base is 16"
    test_from_string<I, C>(LIT("0x1729"), 16, 1, fse_none, static_cast<I>(0));  // reads '0', stops at 'x'
    test_from_string<I, C>(LIT("0X1729"), 16, 1, fse_none, static_cast<I>(0));  // reads '0', stops at 'X'
    test_from_string<I, C>(LIT("+0x1729"), 16, 2, fse_none, static_cast<I>(0)); // reads "+0", stops at 'x'
    test_from_string<I, C>(LIT("+0X1729"), 16, 2, fse_none, static_cast<I>(0)); // reads "+0", stops at 'X'

    if constexpr (std::is_signed<I>::value)
    {
        test_from_string<I, C>(LIT("-0x1729"), 16, 2, fse_none, static_cast<I>(0)); // reads "-0", stops at 'x'
        test_from_string<I, C>(LIT("-0X1729"), 16, 2, fse_none, static_cast<I>(0)); // reads "-0", stops at 'X'
    }
    else
    {
        test_from_string<I, C>(LIT("-0x1729"), 16, 0, fse_inv_arg);
        test_from_string<I, C>(LIT("-0X1729"), 16, 0, fse_inv_arg);
    }
}

template <typename C>
void test_integer_overflow_scenarios()
{
    // Test overflow scenarios.
    test_from_string<unsigned int, C>(LIT("4294967289"), 10, 10, fse_none, 4294967289U); // not risky
    test_from_string<unsigned int, C>(LIT("4294967294"), 10, 10, fse_none, 4294967294U); // risky with good digit
    test_from_string<unsigned int, C>(LIT("4294967295"), 10, 10, fse_none, 4294967295U); // risky with max digit
    test_from_string<unsigned int, C>(LIT("4294967296"), 10, 10, fse_out_ran);           // risky with bad digit
    test_from_string<unsigned int, C>(LIT("4294967300"), 10, 10, fse_out_ran);           // beyond risky

    test_from_string<int, C>(LIT("2147483639"), 10, 10, fse_none, 2147483639); // not risky
    test_from_string<int, C>(LIT("2147483646"), 10, 10, fse_none, 2147483646); // risky with good digit
    test_from_string<int, C>(LIT("2147483647"), 10, 10, fse_none, 2147483647); // risky with max digit
    test_from_string<int, C>(LIT("2147483648"), 10, 10, fse_out_ran);          // risky with bad digit
    test_from_string<int, C>(LIT("2147483650"), 10, 10, fse_out_ran);          // beyond risky

    test_from_string<int, C>(LIT("-2147483639"), 10, 11, fse_none, -2147483639);     // not risky
    test_from_string<int, C>(LIT("-2147483647"), 10, 11, fse_none, -2147483647);     // risky with good digit
    test_from_string<int, C>(LIT("-2147483648"), 10, 11, fse_none, -2147483647 - 1); // risky with max digit
    test_from_string<int, C>(LIT("-2147483649"), 10, 11, fse_out_ran);               // risky with bad digit
    test_from_string<int, C>(LIT("-2147483650"), 10, 11, fse_out_ran);               // beyond risky
}

template <typename I, typename C>
void test_integer_format_options()
{
    strconv::integer_to_string_format_options fmt;

    // uppercase: letter digits (bases > 10) use A-Z instead of a-z
    {
        fmt.base = 16;
        fmt.uppercase = false;
        check_integer<I, C>(static_cast<I>(0x6F), fmt, LIT("6f"));

        fmt.uppercase = true;
        check_integer<I, C>(static_cast<I>(0x6F), fmt, LIT("6F"));
    }
    {
        fmt.base = 36;
        fmt.uppercase = false;
        check_integer<I, C>(static_cast<I>(100), fmt, LIT("2s"));

        fmt.uppercase = true;
        check_integer<I, C>(static_cast<I>(100), fmt, LIT("2S"));
    }

    // uppercase has no effect on digits 0-9
    {
        fmt.base = 10;
        fmt.uppercase = true;
        check_integer<I, C>(static_cast<I>(42), fmt, LIT("42"));
        fmt.uppercase = false;
    }

    // force_sign adds a leading '+' to non-negative values (including zero), and
    // never overrides the '-' that a negative value already gets
    {
        fmt.base = 10;
        fmt.force_sign = true;
        check_integer<I, C>(static_cast<I>(0), fmt, LIT("+0"));
        check_integer<I, C>(static_cast<I>(42), fmt, LIT("+42"));

        if constexpr (std::is_signed<I>::value)
        {
            check_integer<I, C>(static_cast<I>(-42), fmt, LIT("-42"));
        }

        fmt.force_sign = false;
    }

    // uppercase and force_sign combine independently of one another
    {
        fmt.base = 16;
        fmt.uppercase = true;
        fmt.force_sign = true;
        check_integer<I, C>(static_cast<I>(0x6F), fmt, LIT("+6F"));

        fmt.uppercase = false;
        fmt.force_sign = false;
    }

    // uppercase at base 11: the smallest base where letter digits ('a'/'A') appear
    {
        fmt.base = 11;
        fmt.uppercase = false;
        check_integer<I, C>(static_cast<I>(10), fmt, LIT("a"));

        fmt.uppercase = true;
        check_integer<I, C>(static_cast<I>(10), fmt, LIT("A"));

        fmt.uppercase = false;
    }

    // force_sign never adds a second sign to an already-negative value, even when
    // combined with uppercase and a non-decimal base
    {
        fmt.base = 16;
        fmt.uppercase = true;
        fmt.force_sign = true;

        if constexpr (std::is_signed<I>::value)
        {
            check_integer<I, C>(static_cast<I>(-0x6F), fmt, LIT("-6F"));
        }

        fmt.uppercase = false;
        fmt.force_sign = false;
    }

    // a default-constructed integer_to_string_format_options (base 10, no uppercase, no forced
    // sign) round-trips a plain value exactly as-is
    {
        const strconv::integer_to_string_format_options default_fmt;
        check_integer<I, C>(static_cast<I>(123), default_fmt, LIT("123"));
    }
}

// every digit boundary of an unsigned 64 bit value, in decimal
template <typename C>
void test_digit_boundaries()
{
    const strconv::integer_to_string_format_options fmt;
    std::basic_string<C> ones = LIT("1");
    std::basic_string<C> nines = LIT("9");
    uint64_t power = 10;

    for (int digits = 2; digits <= 20; ++digits)
    {
        ones += static_cast<C>('0');
        check_integer<uint64_t, C>(power, fmt, ones);
        check_integer<uint64_t, C>(power - 1, fmt, nines);
        nines += static_cast<C>('9');

        if (digits < 20)
        {
            power *= 10;
        }
    }
}

// characters whose low byte looks like a digit or sign must not be accepted
template <typename C>
void test_wide_characters()
{
    for (const uint32_t high : { 0x100u, 0x2000u, 0xFF00u })
    {
        for (const char low : { '0', '5', '9', 'a', 'F', '-', '+' })
        {
            const C bogus = static_cast<C>(high + static_cast<uint32_t>(low));
            const C alone[] = { bogus };
            const C after[] = { static_cast<C>('1'), bogus };

            for (const int base : { 2, 10, 16, 36 })
            {
                test_from_string<int, C>({ alone, 1 }, base, 0, fse_inv_arg);
                test_from_string<int, C>({ after, 2 }, base, 1, fse_none, 1);
            }
        }
    }
}

// the "0x" style prefix is opt in (write_integer<I, true>)
template <typename C>
void test_integer_prefix()
{
    struct prefix_case { int value; int base; bool uppercase; const char* text; };
    static const prefix_case cases[] = {
        { 255, 16, false, "0xff" },
        { -255, 16, false, "-0xff" },
        { 255, 16, true, "0XFF" },
        { 5, 2, false, "0b101" },
        { -5, 2, true, "-0B101" },
        { 8, 8, false, "010" },
        { -64, 8, false, "-0100" },
        { 42, 10, false, "42" },
        { 35, 36, false, "z" },
        { 0, 16, false, "0x0" },
    };

    for (const prefix_case& p : cases)
    {
        const auto correct = widen<C>(p.text);
        strconv::integer_to_string_format_options fmt;
        fmt.base = p.base;
        fmt.uppercase = p.uppercase;

        check_every_buffer_size<C>(__LINE__, correct,
            [&](C* buf, size_t n) { return strconv::write_integer<int, true>(p.value, buf, n, fmt); },
            [&]() { return std::string("write_integer<int, prefix>(") + type_name<C>() + ") value=" + std::to_string(p.value) + " " + describe(fmt); });
    }
}

template <typename I>
void for_each_char_integer_to_string(const char* type)
{
    VX_SECTION(type);
    test_integer_to_string<I, char>();
    test_integer_to_string<I, wchar_t>();
#if defined(__cpp_lib_char8_t)
    test_integer_to_string<I, char8_t>();
#endif
    test_integer_to_string<I, char16_t>();
    test_integer_to_string<I, char32_t>();
}

template <typename I>
void for_each_char_integer_from_string(const char* type)
{
    VX_SECTION(type);
    test_integer_from_string<I, char>();
    test_integer_from_string<I, wchar_t>();
#if defined(__cpp_lib_char8_t)
    test_integer_from_string<I, char8_t>();
#endif
    test_integer_from_string<I, char16_t>();
    test_integer_from_string<I, char32_t>();
}

template <typename C>
void test_integer_options_all_types()
{
    test_integer_format_options<char, C>();
    test_integer_format_options<signed char, C>();
    test_integer_format_options<unsigned char, C>();
    test_integer_format_options<short, C>();
    test_integer_format_options<unsigned short, C>();
    test_integer_format_options<int, C>();
    test_integer_format_options<unsigned int, C>();
    test_integer_format_options<long, C>();
    test_integer_format_options<unsigned long, C>();
    test_integer_format_options<long long, C>();
    test_integer_format_options<unsigned long long, C>();
}

#define FOR_EACH_INTEGER(function) \
    function<char>("char"); \
    function<signed char>("signed char"); \
    function<unsigned char>("unsigned char"); \
    function<short>("short"); \
    function<unsigned short>("unsigned short"); \
    function<int>("int"); \
    function<unsigned int>("unsigned int"); \
    function<long>("long"); \
    function<unsigned long>("unsigned long"); \
    function<long long>("long long"); \
    function<unsigned long long>("unsigned long long")

#if defined(__cpp_lib_char8_t)
    #define FOR_EACH_CHAR8(statement) statement(char8_t);
#else
    #define FOR_EACH_CHAR8(statement)
#endif

#define FOR_EACH_CHAR(statement) \
    statement(char); \
    statement(wchar_t); \
    FOR_EACH_CHAR8(statement) \
    statement(char16_t); \
    statement(char32_t)

VX_TEST_CASE(integer_to_string)
{
    const report_scope scope;

    FOR_EACH_INTEGER(for_each_char_integer_to_string);

    VX_SECTION("digit boundaries");
#define RUN(C) test_digit_boundaries<C>()
    FOR_EACH_CHAR(RUN);
#undef RUN

    VX_SECTION("prefix");
#define RUN(C) test_integer_prefix<C>()
    FOR_EACH_CHAR(RUN);
#undef RUN

    VX_SECTION("format options");
#define RUN(C) test_integer_options_all_types<C>()
    FOR_EACH_CHAR(RUN);
#undef RUN
}

VX_TEST_CASE(integer_from_string)
{
    const report_scope scope;

    FOR_EACH_INTEGER(for_each_char_integer_from_string);

    VX_SECTION("overflow boundaries");
#define RUN(C) test_integer_overflow_scenarios<C>()
    FOR_EACH_CHAR(RUN);
#undef RUN

    VX_SECTION("wide characters");
    test_wide_characters<char16_t>();
    test_wide_characters<char32_t>();
    test_wide_characters<wchar_t>();

    VX_SECTION("empty input");
    {
        const char* null = nullptr;
        test_from_string<int, char>({ null, 0 }, 10, 0, fse_inv_arg);
        test_from_string<unsigned, char>({ null, 0 }, 10, 0, fse_inv_arg);
    }
}

//==============================================================================
// hex
//==============================================================================

// both directions, with every buffer size
template <typename C>
void test_hex_case(const uint8_t* data, size_t data_size, const std::basic_string_view<C> lower, const std::basic_string_view<C> upper, int line = CASE_LINE)
{
    const std::string chars = type_name<C>();

    for (const bool uppercase : { false, true })
    {
        const auto correct = uppercase ? upper : lower;

        check_every_buffer_size<C>(line, correct,
            [&](C* buf, size_t n) { return strconv::to_hex_string<C>(data, data_size, buf, n, uppercase); },
            [&]() { return "to_hex_string(" + chars + ") " + std::to_string(data_size) + " bytes" + (uppercase ? " uppercase" : ""); });

        // decoding, with every buffer size
        constexpr uint8_t fill_byte = 0xCC;
        for (size_t n = 0; n <= data_size + 3; ++n)
        {
            std::array<uint8_t, 64> buf;
            buf.fill(fill_byte);
            const strconv::from_string_result res = strconv::from_hex_string(correct.data(), correct.size(), buf.data() + 8, n);

            const bool fits = n >= data_size;
            bool ok = fits
                ? res.err == strconv::from_string_error::none && res.count == data_size
                : res.err == strconv::from_string_error::buffer_too_small && res.count == 0;
            for (size_t i = 0; fits && i < data_size; ++i)
            {
                ok = ok && buf[8 + i] == data[i];
            }
            ok = ok && all_of<uint8_t>(buf.data(), 8, fill_byte);
            ok = ok && all_of<uint8_t>(buf.data() + 8 + (fits ? data_size : n), 8, fill_byte);

            if (!ok)
            {
                report(line, "from_hex_string(" + chars + ") input=" + show(correct.data(), correct.size()) + " buffer_size=" + std::to_string(n),
                    fits ? std::to_string(data_size) + " bytes" : "buffer_too_small",
                    "count=" + std::to_string(res.count) + " err=" + name_of(res.err));
                break;
            }
        }
    }

    // the string overload writes lowercase
    std::basic_string<C> out;
    const strconv::to_string_result res = strconv::to_hex_string(data, data_size, out);
    if (res.err != strconv::to_string_error::none || res.count != lower.size() || std::basic_string_view<C>(out) != lower)
    {
        report(line, "to_hex_string(" + chars + " string)", show(lower.data(), lower.size()), show(out.data(), out.size()));
    }
}

// decoding input that isn't a plain even length hex string
template <typename C>
void check_hex_decode(const std::basic_string_view<C> input, size_t buf_size, strconv::from_string_error err, std::initializer_list<uint8_t> bytes, int line = CASE_LINE)
{
    uint8_t out[8] = {};
    const strconv::from_string_result res = strconv::from_hex_string(input.data(), input.size(), out, buf_size);

    bool ok = res.err == err && res.count == bytes.size();
    size_t i = 0;
    for (const uint8_t b : bytes)
    {
        ok = ok && out[i++] == b;
    }

    if (!ok)
    {
        report(line, std::string("from_hex_string(") + type_name<C>() + ") input=" + show(input.data(), input.size()) + " buffer_size=" + std::to_string(buf_size),
            std::string("err=") + name_of(err) + " count=" + std::to_string(bytes.size()),
            std::string("err=") + name_of(res.err) + " count=" + std::to_string(res.count));
    }
}

template <typename C>
void test_hex_type()
{
    test_hex_case<C>(nullptr, 0, LIT(""), LIT(""));

    static const uint8_t single_00[] = { 0x00 };
    test_hex_case<C>(single_00, 1, LIT("00"), LIT("00"));

    static const uint8_t single_ff[] = { 0xFF };
    test_hex_case<C>(single_ff, 1, LIT("ff"), LIT("FF"));

    static const uint8_t word_deadbeef[] = { 0xDE, 0xAD, 0xBE, 0xEF };
    test_hex_case<C>(word_deadbeef, 4, LIT("deadbeef"), LIT("DEADBEEF"));

    static const uint8_t mixed[] = { 0xAB, 0xCD, 0xEF, 0x01, 0x23, 0x45, 0x67, 0x89 };
    test_hex_case<C>(mixed, 8, LIT("abcdef0123456789"), LIT("ABCDEF0123456789"));

    static const uint8_t digits_and_letters[] = { 0xA9, 0x1F };
    test_hex_case<C>(digits_and_letters, 2, LIT("a91f"), LIT("A91F"));

    static const uint8_t all_nibbles[] = {
        0x00, 0x11, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77,
        0x88, 0x99, 0xAA, 0xBB, 0xCC, 0xDD, 0xEE, 0xFF
    };
    test_hex_case<C>(all_nibbles, 16, LIT("00112233445566778899aabbccddeeff"), LIT("00112233445566778899AABBCCDDEEFF"));

    constexpr auto none = strconv::from_string_error::none;
    constexpr auto invalid = strconv::from_string_error::invalid_argument;

    check_hex_decode<C>(LIT("zz"), 8, invalid, {});
    check_hex_decode<C>(LIT("1z"), 8, invalid, {});
    check_hex_decode<C>(LIT("z"), 8, invalid, {});                   // trailing half byte
    check_hex_decode<C>(LIT("123"), 8, none, { 0x12, 0x03 });        // trailing half byte is not shifted
    check_hex_decode<C>(LIT("AbCd"), 8, none, { 0xAB, 0xCD });
    check_hex_decode<C>(LIT(""), 0, none, {});
    check_hex_decode<C>(LIT("aabb"), 1, strconv::from_string_error::buffer_too_small, {});
}

VX_TEST_CASE(hex_bytes)
{
    const report_scope scope;

#define RUN(C) test_hex_type<C>()
    FOR_EACH_CHAR(RUN);
#undef RUN
}

//==============================================================================
// float from string
//==============================================================================

template <typename F, typename C>
void test_float_syntax(const strconv::float_format format)
{
    strconv::float_from_string_format_options<C> fmt;
    fmt.format = format;

    using string_t = std::basic_string<C>;

    test_from_string<F, C>(LIT(""), fmt, 0, fse_inv_arg);   // no characters
    test_from_string<F, C>(LIT("@1"), fmt, 0, fse_inv_arg); // '@' is bogus
    test_from_string<F, C>(LIT("z1"), fmt, 0, fse_inv_arg); // 'z' is bogus
    test_from_string<F, C>(LIT("."), fmt, 0, fse_inv_arg);  // '.' without digits is bogus
    test_from_string<F, C>(LIT(" 1"), fmt, 0, fse_inv_arg); // ' ' is bogus
    test_from_string<F, C>(LIT("p5"), fmt, 0, fse_inv_arg); // binary-exponent-part without digits is bogus
    test_from_string<F, C>(LIT("in"), fmt, 0, fse_inv_arg); // incomplete inf is bogus
    test_from_string<F, C>(LIT("na"), fmt, 0, fse_inv_arg); // incomplete nan is bogus

    test_from_string<F, C>(LIT("-"), fmt, 0, fse_inv_arg);   // '-' followed by no characters
    test_from_string<F, C>(LIT("-@1"), fmt, 0, fse_inv_arg); // '-' followed by bogus '@'
    test_from_string<F, C>(LIT("-z1"), fmt, 0, fse_inv_arg); // '-' followed by bogus 'z'
    test_from_string<F, C>(LIT("-."), fmt, 0, fse_inv_arg);  // '-' followed by bogus '.'
    test_from_string<F, C>(LIT("-+1"), fmt, 0, fse_inv_arg); // '-' followed by bogus '+'
    test_from_string<F, C>(LIT("- 1"), fmt, 0, fse_inv_arg); // '-' followed by bogus ' '
    test_from_string<F, C>(LIT("-p5"), fmt, 0, fse_inv_arg); // '-' followed by bogus binary-exponent-part
    test_from_string<F, C>(LIT("-in"), fmt, 0, fse_inv_arg); // '-' followed by bogus incomplete inf
    test_from_string<F, C>(LIT("-na"), fmt, 0, fse_inv_arg); // '-' followed by bogus incomplete nan
    test_from_string<F, C>(LIT("--1"), fmt, 0, fse_inv_arg); // '-' can't be repeated

    // Leading '+' is valid in this implementation (unlike std::from_chars), so the same
    // "no digits following the sign" / "sign can't repeat or combine" rules apply to it.
    test_from_string<F, C>(LIT("+"), fmt, 0, fse_inv_arg);   // '+' followed by no characters
    test_from_string<F, C>(LIT("+@1"), fmt, 0, fse_inv_arg); // '+' followed by bogus '@'
    test_from_string<F, C>(LIT("+z1"), fmt, 0, fse_inv_arg); // '+' followed by bogus 'z'
    test_from_string<F, C>(LIT("+."), fmt, 0, fse_inv_arg);  // '+' followed by bogus '.'
    test_from_string<F, C>(LIT("+-1"), fmt, 0, fse_inv_arg); // '+' followed by bogus '-'
    test_from_string<F, C>(LIT("+ 1"), fmt, 0, fse_inv_arg); // '+' followed by bogus ' '
    test_from_string<F, C>(LIT("+p5"), fmt, 0, fse_inv_arg); // '+' followed by bogus binary-exponent-part
    test_from_string<F, C>(LIT("+in"), fmt, 0, fse_inv_arg); // '+' followed by bogus incomplete inf
    test_from_string<F, C>(LIT("+na"), fmt, 0, fse_inv_arg); // '+' followed by bogus incomplete nan
    test_from_string<F, C>(LIT("++1"), fmt, 0, fse_inv_arg); // '+' can't be repeated

    if (fmt.format != strconv::float_format::hex)
    {                                                            // "e5" are valid hexits
        test_from_string<F, C>(LIT("e5"), fmt, 0, fse_inv_arg);  // exponent-part without digits is bogus
        test_from_string<F, C>(LIT("-e5"), fmt, 0, fse_inv_arg); // '-' followed by bogus exponent-part
        test_from_string<F, C>(LIT("+e5"), fmt, 0, fse_inv_arg); // '+' followed by bogus exponent-part
    }

    constexpr F inf = std::numeric_limits<F>::infinity();
    constexpr F qnan = std::numeric_limits<F>::quiet_NaN();

    test_from_string<F, C>(LIT("InF"), fmt, 3, fse_none, inf);
    test_from_string<F, C>(LIT("infinite"), fmt, 3, fse_none, inf);
    test_from_string<F, C>(LIT("iNfInItY"), fmt, 8, fse_none, inf);
    test_from_string<F, C>(LIT("InfinityMeow"), fmt, 8, fse_none, inf);

    test_from_string<F, C>(LIT("-InF"), fmt, 4, fse_none, -inf);
    test_from_string<F, C>(LIT("-infinite"), fmt, 4, fse_none, -inf);
    test_from_string<F, C>(LIT("-iNfInItY"), fmt, 9, fse_none, -inf);
    test_from_string<F, C>(LIT("-InfinityMeow"), fmt, 9, fse_none, -inf);

    test_from_string<F, C>(LIT("+InF"), fmt, 4, fse_none, inf);
    test_from_string<F, C>(LIT("+infinite"), fmt, 4, fse_none, inf);
    test_from_string<F, C>(LIT("+iNfInItY"), fmt, 9, fse_none, inf);
    test_from_string<F, C>(LIT("+InfinityMeow"), fmt, 9, fse_none, inf);

    test_from_string<F, C>(LIT("NaN"), fmt, 3, fse_none, qnan);
    test_from_string<F, C>(LIT("nanotech"), fmt, 3, fse_none, qnan);
    test_from_string<F, C>(LIT("nan("), fmt, 3, fse_none, qnan);
    test_from_string<F, C>(LIT("nan(@)"), fmt, 3, fse_none, qnan);
    test_from_string<F, C>(LIT("nan(()"), fmt, 3, fse_none, qnan);
    test_from_string<F, C>(LIT("nan(abc"), fmt, 3, fse_none, qnan);
    test_from_string<F, C>(LIT("nan()"), fmt, 5, fse_none, qnan);
    test_from_string<F, C>(LIT("nan(abc)def"), fmt, 8, fse_none, qnan);
    test_from_string<F, C>(LIT("nan(_09AZaz)"), fmt, 12, fse_none, qnan);
    test_from_string<F, C>(LIT("nan(int)"), fmt, 8, fse_none, qnan);
    test_from_string<F, C>(LIT("nan(snap)"), fmt, 9, fse_none, qnan);

    test_from_string<F, C>(LIT("-NaN"), fmt, 4, fse_none, -qnan);
    test_from_string<F, C>(LIT("-nanotech"), fmt, 4, fse_none, -qnan);
    test_from_string<F, C>(LIT("-nan("), fmt, 4, fse_none, -qnan);
    test_from_string<F, C>(LIT("-nan(@)"), fmt, 4, fse_none, -qnan);
    test_from_string<F, C>(LIT("-nan(()"), fmt, 4, fse_none, -qnan);
    test_from_string<F, C>(LIT("-nan(abc"), fmt, 4, fse_none, -qnan);
    test_from_string<F, C>(LIT("-nan()"), fmt, 6, fse_none, -qnan);
    test_from_string<F, C>(LIT("-nan(abc)def"), fmt, 9, fse_none, -qnan);
    test_from_string<F, C>(LIT("-nan(_09AZaz)"), fmt, 13, fse_none, -qnan);
    test_from_string<F, C>(LIT("-nan(int)"), fmt, 9, fse_none, -qnan);
    test_from_string<F, C>(LIT("-nan(snap)"), fmt, 10, fse_none, -qnan);

    test_from_string<F, C>(LIT("+NaN"), fmt, 4, fse_none, qnan);
    test_from_string<F, C>(LIT("+nanotech"), fmt, 4, fse_none, qnan);
    test_from_string<F, C>(LIT("+nan("), fmt, 4, fse_none, qnan);
    test_from_string<F, C>(LIT("+nan(@)"), fmt, 4, fse_none, qnan);
    test_from_string<F, C>(LIT("+nan(()"), fmt, 4, fse_none, qnan);
    test_from_string<F, C>(LIT("+nan(abc"), fmt, 4, fse_none, qnan);
    test_from_string<F, C>(LIT("+nan()"), fmt, 6, fse_none, qnan);
    test_from_string<F, C>(LIT("+nan(abc)def"), fmt, 9, fse_none, qnan);
    test_from_string<F, C>(LIT("+nan(_09AZaz)"), fmt, 13, fse_none, qnan);
    test_from_string<F, C>(LIT("+nan(int)"), fmt, 9, fse_none, qnan);
    test_from_string<F, C>(LIT("+nan(snap)"), fmt, 10, fse_none, qnan);

    // The UCRT considers indeterminate NaN to be negative quiet NaN with no payload bits set.
    // It parses "nan(ind)", "-nan(ind)", and "+nan(ind)" identically.
    test_from_string<F, C>(LIT("nan(InD)"), fmt, 8, fse_none, -qnan);
    test_from_string<F, C>(LIT("-nan(InD)"), fmt, 9, fse_none, -qnan);
    test_from_string<F, C>(LIT("+nan(InD)"), fmt, 9, fse_none, -qnan);

    test_from_string<F, C>(LIT("nan(SnAn)"), fmt, 9, fse_none, optional<F>{}, test_from_string_mode::signaling_nan);
    test_from_string<F, C>(LIT("-nan(SnAn)"), fmt, 10, fse_none, optional<F>{}, test_from_string_mode::signaling_nan);
    test_from_string<F, C>(LIT("+nan(SnAn)"), fmt, 10, fse_none, optional<F>{}, test_from_string_mode::signaling_nan);

    switch (fmt.format)
    {
        case strconv::float_format::general:
        {
            test_from_string<F, C>(LIT("1729"), fmt, 4, fse_none, F{ 1729 });
            test_from_string<F, C>(LIT("1729e3"), fmt, 6, fse_none, F{ 1729000 });
            test_from_string<F, C>(LIT("10"), fmt, 2, fse_none, F{ 10 });
            test_from_string<F, C>(LIT("11."), fmt, 3, fse_none, F{ 11 });
            test_from_string<F, C>(LIT("12.13"), fmt, 5, fse_none, static_cast<F>(12.13)); // avoid truncation warning
            test_from_string<F, C>(LIT(".14"), fmt, 3, fse_none, static_cast<F>(.14));     // avoid truncation warning
            test_from_string<F, C>(LIT("20e5"), fmt, 4, fse_none, F{ 2000000 });
            test_from_string<F, C>(LIT("21.e5"), fmt, 5, fse_none, F{ 2100000 });
            test_from_string<F, C>(LIT("22.23e5"), fmt, 7, fse_none, F{ 2223000 });
            test_from_string<F, C>(LIT(".24e5"), fmt, 5, fse_none, F{ 24000 });
            test_from_string<F, C>(LIT("33e+5"), fmt, 5, fse_none, F{ 3300000 });
            test_from_string<F, C>(LIT("33e-5"), fmt, 5, fse_none, static_cast<F>(.00033)); // avoid truncation warning
            test_from_string<F, C>(LIT("4E7"), fmt, 3, fse_none, F{ 40000000 });
            test_from_string<F, C>(LIT("-00123abc"), fmt, 6, fse_none, F{ -123 });
            test_from_string<F, C>(LIT("+00123abc"), fmt, 6, fse_none, F{ 123 });
            test_from_string<F, C>(LIT(".0045000"), fmt, 8, fse_none, static_cast<F>(.0045)); // avoid truncation warning
            test_from_string<F, C>(LIT("000"), fmt, 3, fse_none, F{ 0 });
            test_from_string<F, C>(LIT("0e9999"), fmt, 6, fse_none, F{ 0 });
            test_from_string<F, C>(LIT("0e-9999"), fmt, 7, fse_none, F{ 0 });
            test_from_string<F, C>(LIT("-000"), fmt, 4, fse_none, F{ -0.0 });
            test_from_string<F, C>(LIT("-0e9999"), fmt, 7, fse_none, F{ -0.0 });
            test_from_string<F, C>(LIT("-0e-9999"), fmt, 8, fse_none, F{ -0.0 });
            test_from_string<F, C>(LIT("+000"), fmt, 4, fse_none, F{ 0 });
            test_from_string<F, C>(LIT("+0e9999"), fmt, 7, fse_none, F{ 0 });
            test_from_string<F, C>(LIT("+0e-9999"), fmt, 8, fse_none, F{ 0 });
            test_from_string<F, C>(string_t(LIT("1")) + string_t(10000, '0') + LIT("e-10000"), fmt, 10008, fse_none, F{ 1.0 });
            test_from_string<F, C>(string_t(LIT("0.")) + string_t(9999, '0') + LIT("1e10000"), fmt, 10008, fse_none, F{ 1.0 });
            test_from_string<F, C>(string_t(LIT("1")) + string_t(1280000, '0') + LIT("e-1280000"), fmt, 1280010, fse_none, F{ 1.0 });
            test_from_string<F, C>(string_t(LIT("0.")) + string_t(1279999, '0') + LIT("1e1280000"), fmt, 1280010, fse_none, F{ 1.0 });
            test_from_string<F, C>(LIT("1e9999"), fmt, 6, fse_out_ran, inf);
            test_from_string<F, C>(LIT("-1e9999"), fmt, 7, fse_out_ran, -inf);
            test_from_string<F, C>(LIT("+1e9999"), fmt, 7, fse_out_ran, inf);
            test_from_string<F, C>(LIT("1e-9999"), fmt, 7, fse_out_ran, F{ 0 });
            test_from_string<F, C>(LIT("-1e-9999"), fmt, 8, fse_out_ran, F{ -0.0 });
            test_from_string<F, C>(LIT("+1e-9999"), fmt, 8, fse_out_ran, F{ 0 });
            test_from_string<F, C>(string_t(LIT("1")) + string_t(6000, '0'), fmt, 6001, fse_out_ran, inf);
            test_from_string<F, C>(string_t(LIT("-1")) + string_t(6000, '0'), fmt, 6002, fse_out_ran, -inf);
            test_from_string<F, C>(string_t(LIT("+1")) + string_t(6000, '0'), fmt, 6002, fse_out_ran, inf);
            test_from_string<F, C>(string_t(LIT(".")) + string_t(6000, '0') + LIT("1"), fmt, 6002, fse_out_ran, F{ 0 });
            test_from_string<F, C>(string_t(LIT("-.")) + string_t(6000, '0') + LIT("1"), fmt, 6003, fse_out_ran, F{ -0.0 });
            test_from_string<F, C>(string_t(LIT("+.")) + string_t(6000, '0') + LIT("1"), fmt, 6003, fse_out_ran, F{ 0 });
            test_from_string<F, C>(string_t(LIT("1")) + string_t(500, '0'), fmt, 501, fse_out_ran, inf);
            test_from_string<F, C>(string_t(LIT("-1")) + string_t(500, '0'), fmt, 502, fse_out_ran, -inf);
            test_from_string<F, C>(string_t(LIT("+1")) + string_t(500, '0'), fmt, 502, fse_out_ran, inf);
            test_from_string<F, C>(string_t(LIT(".")) + string_t(500, '0') + LIT("1"), fmt, 502, fse_out_ran, F{ 0 });
            test_from_string<F, C>(string_t(LIT("-.")) + string_t(500, '0') + LIT("1"), fmt, 503, fse_out_ran, F{ -0.0 });
            test_from_string<F, C>(string_t(LIT("+.")) + string_t(500, '0') + LIT("1"), fmt, 503, fse_out_ran, F{ 0 });
            break;
        }
        case strconv::float_format::scientific:
        {
            test_from_string<F, C>(LIT("1729"), fmt, 0, fse_inv_arg);
            test_from_string<F, C>(LIT("1729e"), fmt, 0, fse_inv_arg);
            test_from_string<F, C>(LIT("1729e+"), fmt, 0, fse_inv_arg);
            test_from_string<F, C>(LIT("1729e-x"), fmt, 0, fse_inv_arg);
            test_from_string<F, C>(LIT("1729e3"), fmt, 6, fse_none, F{ 1729000 });
            test_from_string<F, C>(LIT("1729e3!"), fmt, 6, fse_none, F{ 1729000 });
            break;
        }
        case strconv::float_format::fixed:
        {
            test_from_string<F, C>(LIT("1729"), fmt, 4, fse_none, F{ 1729 });
            test_from_string<F, C>(LIT("1729e3"), fmt, 4, fse_none, F{ 1729 });
            break;
        }
        case strconv::float_format::hex:
        {
            test_from_string<F, C>(LIT("0x123"), fmt, 1, fse_none, F{ 0 });
            test_from_string<F, C>(LIT("a0"), fmt, 2, fse_none, F{ 160 });
            test_from_string<F, C>(LIT("a1."), fmt, 3, fse_none, F{ 161 });
            test_from_string<F, C>(LIT("a2.a3"), fmt, 5, fse_none, F{ 162.63671875 });
            test_from_string<F, C>(LIT(".a4"), fmt, 3, fse_none, F{ 0.640625 });
            test_from_string<F, C>(LIT("a0p5"), fmt, 4, fse_none, F{ 5120 });
            test_from_string<F, C>(LIT("a1.p5"), fmt, 5, fse_none, F{ 5152 });
            test_from_string<F, C>(LIT("a2.a3p5"), fmt, 7, fse_none, F{ 5204.375 });
            test_from_string<F, C>(LIT(".a4p5"), fmt, 5, fse_none, F{ 20.5 });
            test_from_string<F, C>(LIT("a0p+5"), fmt, 5, fse_none, F{ 5120 });
            test_from_string<F, C>(LIT("a0p-5"), fmt, 5, fse_none, F{ 5 });
            test_from_string<F, C>(LIT("ABCDEFP3"), fmt, 8, fse_none, F{ 90075000 });
            test_from_string<F, C>(LIT("-00cdrom"), fmt, 5, fse_none, F{ -205 });
            test_from_string<F, C>(LIT("+00cdrom"), fmt, 5, fse_none, F{ 205 });
            test_from_string<F, C>(LIT(".00ef000"), fmt, 8, fse_none, F{ 0.0036468505859375 });
            test_from_string<F, C>(LIT("000"), fmt, 3, fse_none, F{ 0 });
            test_from_string<F, C>(LIT("0p9999"), fmt, 6, fse_none, F{ 0 });
            test_from_string<F, C>(LIT("0p-9999"), fmt, 7, fse_none, F{ 0 });
            test_from_string<F, C>(LIT("-000"), fmt, 4, fse_none, F{ -0.0 });
            test_from_string<F, C>(LIT("-0p9999"), fmt, 7, fse_none, F{ -0.0 });
            test_from_string<F, C>(LIT("-0p-9999"), fmt, 8, fse_none, F{ -0.0 });
            test_from_string<F, C>(LIT("+000"), fmt, 4, fse_none, F{ 0 });
            test_from_string<F, C>(LIT("+0p9999"), fmt, 7, fse_none, F{ 0 });
            test_from_string<F, C>(LIT("+0p-9999"), fmt, 8, fse_none, F{ 0 });
            test_from_string<F, C>(string_t(LIT("1")) + string_t(2500, '0') + LIT("p-10000"), fmt, 2508, fse_none, F{ 1.0 });
            test_from_string<F, C>(string_t(LIT("0.")) + string_t(2499, '0') + LIT("1p10000"), fmt, 2508, fse_none, F{ 1.0 });
            test_from_string<F, C>(string_t(LIT("1")) + string_t(320000, '0') + LIT("p-1280000"), fmt, 320010, fse_none, F{ 1.0 });
            test_from_string<F, C>(string_t(LIT("0.")) + string_t(319999, '0') + LIT("1p1280000"), fmt, 320010, fse_none, F{ 1.0 });
            test_from_string<F, C>(string_t(LIT("1p9999")), fmt, 6, fse_out_ran, inf);
            test_from_string<F, C>(string_t(LIT("-1p9999")), fmt, 7, fse_out_ran, -inf);
            test_from_string<F, C>(string_t(LIT("+1p9999")), fmt, 7, fse_out_ran, inf);
            test_from_string<F, C>(string_t(LIT("1p-9999")), fmt, 7, fse_out_ran, F{ 0 });
            test_from_string<F, C>(string_t(LIT("-1p-9999")), fmt, 8, fse_out_ran, F{ -0.0 });
            test_from_string<F, C>(string_t(LIT("+1p-9999")), fmt, 8, fse_out_ran, F{ 0 });
            test_from_string<F, C>(string_t(LIT("1")) + string_t(2000, '0'), fmt, 2001, fse_out_ran, inf);
            test_from_string<F, C>(string_t(LIT("-1")) + string_t(2000, '0'), fmt, 2002, fse_out_ran, -inf);
            test_from_string<F, C>(string_t(LIT("+1")) + string_t(2000, '0'), fmt, 2002, fse_out_ran, inf);
            test_from_string<F, C>(string_t(LIT(".")) + string_t(2000, '0') + LIT("1"), fmt, 2002, fse_out_ran, F{ 0 });
            test_from_string<F, C>(string_t(LIT("-.")) + string_t(2000, '0') + LIT("1"), fmt, 2003, fse_out_ran, F{ -0.0 });
            test_from_string<F, C>(string_t(LIT("+.")) + string_t(2000, '0') + LIT("1"), fmt, 2003, fse_out_ran, F{ 0 });
            test_from_string<F, C>(string_t(LIT("1")) + string_t(300, '0'), fmt, 301, fse_out_ran, inf);
            test_from_string<F, C>(string_t(LIT("-1")) + string_t(300, '0'), fmt, 302, fse_out_ran, -inf);
            test_from_string<F, C>(string_t(LIT("+1")) + string_t(300, '0'), fmt, 302, fse_out_ran, inf);
            test_from_string<F, C>(string_t(LIT(".")) + string_t(300, '0') + LIT("1"), fmt, 302, fse_out_ran, F{ 0 });
            test_from_string<F, C>(string_t(LIT("-.")) + string_t(300, '0') + LIT("1"), fmt, 303, fse_out_ran, F{ -0.0 });
            test_from_string<F, C>(string_t(LIT("+.")) + string_t(300, '0') + LIT("1"), fmt, 303, fse_out_ran, F{ 0 });
            break;
        }
    }
}

// ascii::to_lower is just c | 0x20. That is enough to look for a letter, because
// only the letter itself and its uppercase form can produce it.
template <typename C>
void test_ascii_lower_has_no_false_matches(const uint32_t last)
{
    size_t mismatches = 0;
    for (uint32_t i = 0; i <= last; ++i)
    {
        const C c = static_cast<C>(i);
        for (uint32_t letter = 'a'; letter <= 'z'; ++letter)
        {
            const bool matched = str::ascii::to_lower(c) == static_cast<C>(letter);
            const bool expected = i == letter || i == letter - ('a' - 'A');
            mismatches += (matched != expected);
        }
    }
    EXPECT(mismatches == 0, std::string("ascii::to_lower(") + type_name<C>() + ")");
}

// the input is exactly sized with no terminator, so a sanitizer catches over-reads
template <bool Prefix = false>
void check_exact_input(const std::string_view text, const strconv::from_string_error err, const size_t count, int line = CASE_LINE)
{
    const std::vector<char> input(text.begin(), text.end());
    float f = 0.0f;
    const auto res = strconv::parse_float<float, Prefix>(input.data(), input.size(), f);
    if (res.err != err || res.count != count)
    {
        report(line, std::string("parse_float") + (Prefix ? "<prefix>" : "") + " input=" + show(text.data(), text.size()),
            std::string("count=") + std::to_string(count) + " err=" + name_of(err),
            "count=" + std::to_string(res.count) + " err=" + name_of(res.err));
    }
}

// non-digits in the exponent whose low byte looks like a digit
template <typename F, typename C>
void test_float_wide_characters()
{
    const C input[] = { static_cast<C>('1'), static_cast<C>('e'), static_cast<C>(0x131) };
    const C digit[] = { static_cast<C>(0x131) };
    const strconv::float_from_string_format_options<C> fmt;

    test_from_string<F, C>({ input, 3 }, fmt, 1, fse_none, F{ 1 }); // stops before the 'e'
    test_from_string<F, C>({ digit, 1 }, fmt, 0, fse_inv_arg);
}

VX_TEST_CASE(float_from_string_syntax)
{
    const report_scope scope;
    const strconv::float_format formats[] = {
        strconv::float_format::general,
        strconv::float_format::scientific,
        strconv::float_format::fixed,
        strconv::float_format::hex
    };

    for (const auto format : formats)
    {
        VX_SECTION(name_of(format));
#define RUN(C) \
    test_float_syntax<float, C>(format); \
    test_float_syntax<double, C>(format)
        FOR_EACH_CHAR(RUN);
#undef RUN
    }

    constexpr auto invalid = strconv::from_string_error::invalid_argument;
    constexpr auto none = strconv::from_string_error::none;

    VX_SECTION("truncated keywords");
    check_exact_input("i", invalid, 0);
    check_exact_input("in", invalid, 0);
    check_exact_input("n", invalid, 0);
    check_exact_input("na", invalid, 0);
    check_exact_input("-i", invalid, 0);
    check_exact_input("infin", none, 3);
    check_exact_input("nan(", none, 3);

    VX_SECTION("non-ascii keywords");
    test_ascii_lower_has_no_false_matches<char>(0xFF);
    test_ascii_lower_has_no_false_matches<char16_t>(0xFFFF);
    check_exact_input("i\xC3\xA9", invalid, 0);
    check_exact_input("n\xC3\xA9", invalid, 0);
    check_exact_input("in\xC3", invalid, 0);
    check_exact_input("inf\xC3\xA9", none, 3);
    check_exact_input("nan\xC3\xA9", none, 3);
    check_exact_input("nan(\xC3\xA9)", none, 3);
    check_exact_input("nan(ab\x80", none, 3);

    VX_SECTION("prefix");
    check_exact_input<true>("0x", invalid, 0);
    check_exact_input<true>("-0X", invalid, 0);
    check_exact_input<true>("+0x", invalid, 0);
    check_exact_input<true>("0x1", none, 3);
    check_exact_input<true>("-0x8", none, 4);
    check_exact_input<true>("0", none, 1);
    check_exact_input<true>("12", none, 2);

    VX_SECTION("wide characters");
    test_float_wide_characters<float, char16_t>();
    test_float_wide_characters<double, char32_t>();
    test_float_wide_characters<double, wchar_t>();
}

template <typename F, typename C>
void test_float_values()
{
    // the double tables are built from the same data for every character type
    constexpr bool is_float = std::is_same<F, float>::value;
    const strconv::float_from_string_format_options<C> general;

    const auto run_rounding = [](const char* name, const auto& table) {
        g_context.table = name;
        g_context.index = 0;
        for (const auto& t : table)
        {
            const auto input = widen<C>(t.input);
            const strconv::float_from_string_format_options<C> fmt{ t.fmt.format, static_cast<C>(t.fmt.decimal_point) };
            test_from_string<F, C>(input, fmt, t.correct_count, t.correct_err, t.correct_value);
            ++g_context.index;
        }
        g_context.table = nullptr;
    };

    const auto run_bits = [&general](const char* name, const auto& table) {
        g_context.table = name;
        g_context.index = 0;
        for (const auto& p : table)
        {
            const auto input = widen<C>(p.first);
            test_from_string<F, C>(input, general, input.size(), fse_none, bit::bit_cast<F>(p.second));
            ++g_context.index;
        }
        g_context.table = nullptr;
    };

    if constexpr (is_float)
    {
        run_rounding("float_from_string_test_cases", float_from_string_test_cases);
        run_bits("floating_point_test_cases_float", floating_point_test_cases_float);
    }
    else
    {
        run_rounding("double_from_string_test_cases", double_from_string_test_cases);
        run_bits("floating_point_test_cases_double", floating_point_test_cases_double);
    }

    // LWG-2403: this number (exactly 0x1.fffffd00000004 in infinite precision) behaves differently
    // when parsed as double and converted to float, versus being parsed as float directly.
    {
        const C* const lwg_2403 = LIT("1.999999821186065729339276231257827021181583404541015625");
        constexpr F correct = static_cast<F>(is_float ? 0x1.fffffep0 : 0x1.fffffdp0);
        test_from_string<F, C>(lwg_2403, general, 56, fse_none, correct);
    }

    // ties go to even, even with trailing fraction zeros
    test_from_string<F, C>(LIT("16777217.0"), general, 10, fse_none, static_cast<F>(is_float ? 16777216.0 : 16777217.0));
    test_from_string<F, C>(LIT("718876200e-1"), general, 12, fse_none, static_cast<F>(is_float ? 71887616.0 : 71887620.0));
    test_from_string<F, C>(LIT("141121175200182650e-1"), general, 21, fse_none, static_cast<F>(14112117520018264.0));

    // long inputs and the ends of the range
    constexpr F inf = std::numeric_limits<F>::infinity();
    const std::basic_string<C> nines(900, static_cast<C>('9'));
    const std::basic_string<C> ones = std::basic_string<C>(900, static_cast<C>('1')) + LIT("e-900");

    test_from_string<F, C>(nines, general, 900, fse_out_ran, inf);
    test_from_string<F, C>(ones, general, 905, fse_none, static_cast<F>(1) / static_cast<F>(9));
    test_from_string<F, C>(LIT("1e-825"), general, 6, fse_out_ran, F{ 0 });
    test_from_string<F, C>(LIT("-1e400"), general, 6, fse_out_ran, -inf);

    if constexpr (is_float)
    {
        test_from_string<F, C>(LIT("1e39"), general, 4, fse_out_ran, inf);
        test_from_string<F, C>(LIT("340282346638528859811704183484516925440"), general, 39, fse_none, std::numeric_limits<float>::max());
    }
}

VX_TEST_CASE(float_from_string_values)
{
    const report_scope scope;

    VX_SECTION("float");
#define RUN(C) test_float_values<float, C>()
    FOR_EACH_CHAR(RUN);
#undef RUN

    VX_SECTION("double");
#define RUN(C) test_float_values<double, C>()
    FOR_EACH_CHAR(RUN);
#undef RUN
}

//==============================================================================
// float to string
//
// The option tests deliberately avoid hand-computing new numeric output. They
// take the already verified strings from the tables (default options) and derive
// what the same value must look like with one option flipped, with a plain text
// transform.
//==============================================================================

// Runs every row. change(options, expected) may adjust both before the check.
template <typename F, typename C, size_t N, typename Change>
void run_table(const char* name, const float_to_string_test_case<F, char> (&cases)[N], const Change& change)
{
    g_context.table = name;
    g_context.index = 0;

    for (const auto& t : cases)
    {
        std::basic_string<C> expected = widen<C>(t.correct);
        strconv::float_to_string_format_options<C> fmt{ t.fmt.format, t.fmt.precision };
        change(fmt, expected);
        check_to_string<F, C>(t.value, fmt, expected);
        ++g_context.index;
    }

    g_context.table = nullptr;
}

#define RUN_TABLE(F, C, table) run_table<F, C>(#table, table, change)

template <typename C>
void add_uppercase(strconv::float_to_string_format_options<C>& fmt, std::basic_string<C>& s)
{
    fmt.uppercase = true;
    for (C& c : s)
    {
        if (c >= static_cast<C>('a') && c <= static_cast<C>('z'))
        {
            c = static_cast<C>(c - static_cast<C>('a') + static_cast<C>('A'));
        }
    }
}

// force_sign only adds a '+' to a value that would otherwise have no sign
template <typename C>
void add_force_sign(strconv::float_to_string_format_options<C>& fmt, std::basic_string<C>& s)
{
    fmt.force_sign = true;
    if (s.empty() || s[0] != static_cast<C>('-'))
    {
        s.insert(s.begin(), static_cast<C>('+'));
    }
}

// there is at most one '.' in a formatted value
template <typename C>
void add_decimal_point(strconv::float_to_string_format_options<C>& fmt, std::basic_string<C>& s)
{
    fmt.decimal_point = static_cast<C>(',');
    const size_t i = s.find(static_cast<C>('.'));
    if (i != std::basic_string<C>::npos)
    {
        s[i] = static_cast<C>(',');
    }
}

// force_exp_sign inserts a '+' after the exponent marker when the exponent has no
// sign. The marker is passed in because hex digits include 'e'.
template <typename C>
void add_force_exp_sign(strconv::float_to_string_format_options<C>& fmt, std::basic_string<C>& s, char marker)
{
    fmt.force_exp_sign = true;
    for (size_t i = 0; i + 1 < s.size(); ++i)
    {
        if (s[i] == static_cast<C>(marker) || s[i] == static_cast<C>(marker - 'a' + 'A'))
        {
            if (s[i + 1] >= static_cast<C>('0') && s[i + 1] <= static_cast<C>('9'))
            {
                s.insert(s.begin() + static_cast<std::ptrdiff_t>(i) + 1, static_cast<C>('+'));
            }
            return;
        }
    }
}

template <typename C>
void test_float_tables_general()
{
    const auto change = [](auto&, auto&) {};
    RUN_TABLE(float, C, float_to_string_test_cases);
    RUN_TABLE(double, C, double_to_string_test_cases);
}

template <typename C>
void test_float_tables_hex()
{
    const auto change = [](auto&, auto&) {};
    RUN_TABLE(float, C, float_hex_to_string_test_cases);
    RUN_TABLE(double, C, double_hex_to_string_test_cases);
}

template <typename C>
void test_float_tables_fixed()
{
    const auto change = [](auto&, auto&) {};
    RUN_TABLE(float, C, float_fixed_to_string_test_cases);
    RUN_TABLE(double, C, double_fixed_to_string_test_cases_1);
    RUN_TABLE(double, C, double_fixed_to_string_test_cases_2);
    RUN_TABLE(double, C, double_fixed_to_string_test_cases_3);
    RUN_TABLE(double, C, double_fixed_to_string_test_cases_4);
}

template <typename C>
void test_float_tables_scientific()
{
    const auto change = [](auto&, auto&) {};
    RUN_TABLE(float, C, float_scientific_to_string_test_cases);
    RUN_TABLE(double, C, double_scientific_to_string_test_cases_1);
    RUN_TABLE(double, C, double_scientific_to_string_test_cases_2);
    RUN_TABLE(double, C, double_scientific_to_string_test_cases_3);
    RUN_TABLE(double, C, double_scientific_to_string_test_cases_4);
}

template <typename F, typename C, typename General, typename Hex, typename Scientific>
void test_float_options(const General& general, const Hex& hex_table, const Scientific& scientific)
{
    const auto upper = [](auto& fmt, auto& s) { add_uppercase<C>(fmt, s); };
    const auto sign = [](auto& fmt, auto& s) { add_force_sign<C>(fmt, s); };
    const auto point = [](auto& fmt, auto& s) { add_decimal_point<C>(fmt, s); };
    const auto exp_e = [](auto& fmt, auto& s) { add_force_exp_sign<C>(fmt, s, 'e'); };
    const auto exp_p = [](auto& fmt, auto& s) { add_force_exp_sign<C>(fmt, s, 'p'); };

    // the general table contains inf/nan and scientific output, the hex table
    // always contains letter digits and an exponent marker
    run_table<F, C>("general table, uppercase", general, upper);
    run_table<F, C>("hex table, uppercase", hex_table, upper);
    run_table<F, C>("general table, force_sign", general, sign);
    run_table<F, C>("hex table, force_sign", hex_table, sign);
    run_table<F, C>("general table, decimal_point", general, point);
    run_table<F, C>("scientific table, force_exp_sign", scientific, exp_e);
    run_table<F, C>("hex table, force_exp_sign", hex_table, exp_p);

    // 0.1875 is exact in binary: the first dropped digit of precision 2 is 7
    strconv::float_to_string_format_options<C> fmt{ strconv::float_format::fixed, 2 };
    check_to_string<F, C>(static_cast<F>(0.1875), fmt, LIT("0.19"));
    fmt.round = false;
    check_to_string<F, C>(static_cast<F>(0.1875), fmt, LIT("0.18"));

    // a non-zero fraction counts when rounding inside the integer part
    fmt = { strconv::float_format::scientific, 1 };
    check_to_string<F, C>(static_cast<F>(125), fmt, LIT("1.2e2")); // exact tie, rounds to even
    check_to_string<F, C>(static_cast<F>(125.51447554698963), fmt, LIT("1.3e2"));
    fmt.precision = 4;
    check_to_string<F, C>(static_cast<F>(144345.20118605247), fmt, LIT("1.4435e5"));
    fmt.precision = 0;
    check_to_string<F, C>(static_cast<F>(-25.155742645263672), fmt, LIT("-3e1"));
}

VX_TEST_CASE(float_to_string)
{
    const report_scope scope;

    VX_SECTION("general");
#define RUN(C) test_float_tables_general<C>()
    FOR_EACH_CHAR(RUN);
#undef RUN

    VX_SECTION("hex");
#define RUN(C) test_float_tables_hex<C>()
    FOR_EACH_CHAR(RUN);
#undef RUN

    VX_SECTION("fixed");
#define RUN(C) test_float_tables_fixed<C>()
    FOR_EACH_CHAR(RUN);
#undef RUN

    VX_SECTION("scientific");
#define RUN(C) test_float_tables_scientific<C>()
    FOR_EACH_CHAR(RUN);
#undef RUN

    VX_SECTION("format options");
#define RUN(C) \
    test_float_options<float, C>(float_to_string_test_cases, float_hex_to_string_test_cases, float_scientific_to_string_test_cases); \
    test_float_options<double, C>(double_to_string_test_cases, double_hex_to_string_test_cases, double_scientific_to_string_test_cases_1)
    FOR_EACH_CHAR(RUN);
#undef RUN
}

//==============================================================================
// string objects and overload resolution
//==============================================================================

VX_TEST_CASE(to_string_into_strings)
{
    const report_scope scope;

    VX_SECTION("signed values");
    {
        std::string s;
        strconv::to_string(-5, s);
        EXPECT(s == "-5", "to_string(int, string)");

        strconv::integer_to_string_format_options fmt;
        fmt.force_sign = true;
        strconv::to_string(5, s, fmt);
        EXPECT(s == "+5", "to_string(int, string) force_sign");
    }

    VX_SECTION("integer limits");
    {
        std::string s;
        strconv::to_string(std::numeric_limits<long long>::min(), s);
        EXPECT(s == "-9223372036854775808", "to_string(long long min, string)");
        strconv::to_string(std::numeric_limits<unsigned long long>::max(), s);
        EXPECT(s == "18446744073709551615", "to_string(unsigned long long max, string)");
    }

    VX_SECTION("float longer than the first guess");
    {
        std::string s;
        strconv::float_to_string_format_options<char> fmt{ strconv::float_format::fixed, 100 };
        const auto res = strconv::to_string(0.5, s, fmt);
        EXPECT(res.err == strconv::to_string_error::none, "to_string(double, string) precision 100");
        EXPECT(s == "0.5" + std::string(99, '0'), "to_string(double, string) precision 100");

        fmt.precision = strconv::detail::max_float_precision + 1;
        EXPECT(strconv::to_string(0.5, s, fmt).err == strconv::to_string_error::precision_too_large, "precision limit");
    }

    VX_SECTION("allocation failure");
    {
        vx::test::small_string out;
        EXPECT(strconv::to_string(123456, out).err == strconv::to_string_error::allocation_failed, "integer");
        EXPECT(strconv::to_string(1.5, out).err == strconv::to_string_error::allocation_failed, "float");
        EXPECT(strconv::to_hex_string("abc", 3, out).err == strconv::to_string_error::allocation_failed, "hex");
        EXPECT(out.size() == 0, "string untouched");
    }
}

// A float has to fit whenever the string is large enough for the result.
VX_TEST_CASE(to_string_static_string)
{
    const report_scope scope;

    str::basic_static_string<char, 8> exact;
    EXPECT(strconv::to_string(1.5, exact).err == tse_none, "8 characters into 8");
    EXPECT(exact == "1.500000", "8 characters into 8");

    str::basic_static_string<char, 7> small;
    EXPECT(strconv::to_string(1.5, small).err == strconv::to_string_error::allocation_failed, "8 characters into 7");

    str::basic_static_string<wchar_t, 64> wide;
    EXPECT(strconv::to_string(-2.5f, wide).count == 9, "larger than needed");
    EXPECT(wide == L"-2.500000", "larger than needed");
}

// Detects whether from_string(ptr, size_variable, int_out) resolves to one overload
template <typename T, typename = void>
struct can_parse_with_size : std::false_type
{};

template <typename T>
struct can_parse_with_size<T, std::void_t<decltype(strconv::from_string(
    std::declval<const char*&>(), std::declval<size_t&>(), std::declval<T&>()))>> : std::true_type
{};

VX_TEST_CASE(from_string_overloads)
{
    const report_scope scope;

    // must not be ambiguous with from_string(ptr, out, base)
    VX_STATIC_CHECK(can_parse_with_size<int>::value);
    VX_STATIC_CHECK(can_parse_with_size<unsigned>::value);
    VX_STATIC_CHECK(can_parse_with_size<long long>::value);
    VX_STATIC_CHECK(can_parse_with_size<size_t>::value);
    VX_STATIC_CHECK(can_parse_with_size<double>::value);

    const char* s = "1234";
    int out = 0;

    // only the first `size` characters are read, and size is left alone
    size_t size = 2;
    EXPECT(strconv::from_string(s, size, out).err == fse_none, "(ptr, size, out)");
    EXPECT(out == 12 && size == 2, "(ptr, size, out)");

    const size_t const_size = 3;
    EXPECT(strconv::from_string(s, const_size, out).err == fse_none, "(ptr, const size, out)");
    EXPECT(out == 123, "(ptr, const size, out)");

    EXPECT(strconv::from_string(s, size, out, 16).err == fse_none, "(ptr, size, out, base)");
    EXPECT(out == 0x12, "(ptr, size, out, base)");

    // null terminated forms
    int base = 16;
    EXPECT(strconv::from_string(s, out).err == fse_none, "(ptr, out)");
    EXPECT(out == 1234, "(ptr, out)");
    EXPECT(strconv::from_string(s, out, base).err == fse_none, "(ptr, out, base)");
    EXPECT(out == 0x1234 && base == 16, "(ptr, out, base)");

    // a constant base after a size_t output is still a base
    const int const_base = 16;
    size_t big = 0;
    EXPECT(strconv::from_string(s, big, 16).err == fse_none, "(ptr, size_t out, base)");
    EXPECT(big == 0x1234, "(ptr, size_t out, base)");
    big = 0;
    EXPECT(strconv::from_string(s, big, const_base).err == fse_none, "(ptr, size_t out, const base)");
    EXPECT(big == 0x1234, "(ptr, size_t out, const base)");

    // string objects
    double d = 0.0;
    EXPECT(strconv::from_string(std::string("2.5"), d).err == fse_none && d == 2.5, "(string, double)");
    EXPECT(strconv::from_string(std::string_view("-77"), out).err == fse_none && out == -77, "(string_view, int)");
}

//==============================================================================

int main(int argc, char** argv)
{
    return VX_RUN_TESTS(argc, argv);
}
