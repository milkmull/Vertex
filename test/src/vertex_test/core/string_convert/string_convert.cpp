#include <array>
#include <cstdint>
#include <iostream>
#include <string>
#include <utility>
#include <type_traits>
#include <string_view>
#include <vector>

#define VX_STRING_CONVERT_BASE_36_SUPPORT
#define VX_STRING_CONVERT_IND_NAN_SUPPORT
#define VX_STRING_CONVERT_SNAN_SUPPORT

#include "vertex/core/float/float_bits.hpp"
#include "vertex/core/string_convert/from_string.hpp"
#include "vertex/core/string_convert/to_string.hpp"
#include "vertex_test/core/string/test_common.hpp"
#include "vertex_test/test.hpp"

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

#define LIT(x)          VX_LIT(C, x)
#define NUM(x)          static_cast<I>(x)
#define CHECK_STR(a, b) VX_CHECK(test_equal(a, b))

#define PRINT_CASE 1

// https://github.com/microsoft/STL/blob/020513e211529e7be30cb3e0ca310869701286da/tests/std/tests/P0067R5_charconv/test.cpp#L1012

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

template <typename A, typename B>
bool test_equal(const A& a, const B& b)
{
    const std::basic_string_view<typename std::decay<decltype(a[0])>::type> va(a), vb(b);
    return va == vb;
}

template <typename C>
bool test_equal(const C* a, size_t a_size, const C* b, size_t b_size)
{
    return std::basic_string_view<C>(a, a_size) == std::basic_string_view<C>(b, b_size);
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

template <typename T, typename C, typename Options>
void test_common_to_string(const T value, const Options& fmt, const std::basic_string_view<C> correct)
{
    // Important: Test every effective buffer size from 0 through correct.size() and slightly beyond. For the sizes
    // less than correct.size(), this verifies that the too-small buffer is correctly detected, and that we don't
    // attempt to write outside of it, even by a single char. (This exhaustive validation is necessary because the
    // implementation must check whenever it attempts to write. Sometimes we can calculate the total size and perform
    // a single check, but sometimes we need to check when writing each part of the res.) Testing correct.size()
    // verifies that we can succeed without overrunning, and testing slightly larger sizes verifies that we can succeed
    // without attempting to write to extra chars even when they're available. Finally, we also verify that we aren't
    // underrunning the buffer. This is a concern because sometimes we walk backwards when rounding.

    // detect buffer underruns (specific value isn't important)
    constexpr size_t buf_prefix = 20;
    // detect buffer overruns (specific value isn't important)
    constexpr size_t buf_suffix = 30;

    constexpr size_t space = std::is_integral<T>::value
        ? 1 + 64 // worst case: -2^63 in binary
        : std::is_same<T, float>::value
        ? 1 + 151   // worst case: negative min subnormal float, fixed notation
        : 1 + 1076; // worst case: negative min subnormal double, fixed notation

#if PRINT_CASE

    if constexpr (std::is_same<C, char>::value)
    {
        std::cout << "to string: " << value << std::endl;
    }

#endif

    constexpr size_t buf_size = buf_prefix + space + buf_suffix;
    std::array<C, buf_size> buf;

    C* const buf_begin = buf.data();
    C* const buf_end = buf_begin + buf_size;
    C* const first = buf_begin + buf_prefix;

    constexpr size_t extra_chars = 3;
    static_assert(extra_chars + 10 < buf_suffix, "The specific values aren't important, but there should be plenty of room to detect buffer overruns.");

    constexpr C fill_char = '@';

    for (size_t n = 0; n <= correct.size() + extra_chars; ++n)
    {
        VX_CHECK(n <= static_cast<size_t>(buf_end - first));
        buf.fill(fill_char);

        strconv::to_string_result res = strconv::to_string(value, first, n, fmt);
        C* const last = first + n;

        if (n < correct.size())
        {
            VX_CHECK(res.count == 0);
            VX_CHECK(res.err == strconv::to_string_error::buffer_too_small);
            VX_CHECK(all_of(buf_begin, buf_prefix, fill_char));
            // [first, last) is unspecified
            VX_CHECK(all_of(last, buf_suffix, fill_char));
        }
        else
        {
            VX_CHECK(res.count == correct.size());
            VX_CHECK(res.err == strconv::to_string_error::none);
            VX_CHECK(all_of(buf_begin, buf_prefix, fill_char));
            VX_CHECK(test_equal(first, res.count, correct.data(), correct.size()));
            VX_CHECK(all_of(first + res.count, buf_suffix, fill_char));
        }
    }
}

//==============================================================================

template <typename I, typename C>
void test_integer_to_string(const I value, const strconv::integer_to_string_format_options& fmt, const std::basic_string_view<C> correct)
{
    test_common_to_string(value, fmt, correct);

    // Also test successful from_string() scenarios.
    {
        I out = 0;
        const strconv::from_string_result res = strconv::from_string(correct.data(), correct.size(), out, fmt.base);

        VX_CHECK(res.count == correct.size());
        VX_CHECK(res.err == fse_none);
        VX_CHECK(out == value);
    }
}

template <typename I, typename C>
bool test_integer_to_string()
{
    strconv::integer_to_string_format_options fmt;

    for (int base = 2; base <= 36; ++base)
    {
        fmt.base = base;

        test_integer_to_string<I, C>(static_cast<I>(0), fmt, LIT("0"));
        test_integer_to_string<I, C>(static_cast<I>(1), fmt, LIT("1"));

        // tests [3, 71]
        {
            const auto tmp = widen<C>(output_max_digit[base]);
            test_integer_to_string<I, C>(static_cast<I>(base * 2 - 1), fmt, tmp);
        }

        for (const auto& p : output_positive)
        {
            if (p.first <= static_cast<uint64_t>(std::numeric_limits<I>::max()))
            {
                const auto tmp = widen<C>(p.second[static_cast<size_t>(base)]);
                test_integer_to_string<I, C>(static_cast<I>(p.first), fmt, tmp);
            }
        }

        if constexpr (std::is_signed<I>::value)
        {
            test_integer_to_string<I, C>(static_cast<I>(-1), fmt, LIT("-1"));

            for (const auto& p : output_negative)
            {
                if (p.first >= static_cast<int64_t>(std::numeric_limits<I>::min()))
                {
                    const auto tmp = widen<C>(p.second[static_cast<size_t>(base)]);
                    test_integer_to_string<I, C>(static_cast<I>(p.first), fmt, tmp);
                }
            }
        }
    }

    fmt.base = 10;
    test_integer_to_string<I, C>(static_cast<I>(42), fmt, LIT("42"));
    return true;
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

template <typename T, typename C, typename Options>
void test_from_string(
    const std::basic_string_view<C> input,
    const Options& fmt,
    const size_t correct_count,
    const strconv::from_string_error correct_err,
    optional<T> correct_value = {},
    const test_from_string_mode mode = test_from_string_mode::normal)
{
    if constexpr (std::is_integral<T>::value)
    {
        VX_CHECK(mode == test_from_string_mode::normal);
    }

#if PRINT_CASE

    if constexpr (std::is_same<C, char>::value)
    {
        std::cout << "from string: " << input << std::endl;
    }

#endif

    constexpr T unmodified = 111;
    T out = unmodified;
    const strconv::from_string_result res = strconv::from_string(input.data(), input.size(), out, fmt);

    VX_CHECK(res.count == correct_count);
    VX_CHECK(res.err == correct_err);

    if (correct_err == fse_none || (std::is_floating_point<T>::value && correct_err == strconv::from_string_error::out_of_range))
    {
        if constexpr (std::is_floating_point<T>::value)
        {
            if (mode == test_from_string_mode::normal)
            {
                using uint_type = typename float_traits<T>::uint_type;
                VX_CHECK(correct_value.has_value);

#if PRINT_CASE

                if constexpr (std::is_same<C, char>::value)
                {
                    std::cout << "from string result: " << out << std::endl;
                }

#endif

                VX_CHECK(bit::bit_cast<uint_type>(out) == bit::bit_cast<uint_type>(correct_value.value));
            }
            else
            {
                VX_CHECK(mode == test_from_string_mode::signaling_nan);
                VX_CHECK(!correct_value.has_value);
                using bits_t = float_bits<T>;
                const bits_t bits{ out };
                VX_CHECK(bits.is_nan());
            }
        }
        else
        {
            VX_CHECK(correct_value.has_value);
            VX_CHECK(out == correct_value.value);
        }
    }
    else
    {
        VX_CHECK(!correct_value.has_value);
        VX_CHECK(out == unmodified);
    }
}

template <typename I, typename C>
bool test_integer_from_string()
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

    return true;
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

//==============================================================================

template <typename I, typename C>
void test_integer_format_options()
{
    VX_SECTION("format options");
    strconv::integer_to_string_format_options fmt;

    // uppercase: letter digits (bases > 10) use A-Z instead of a-z
    {
        fmt.base = 16;
        fmt.uppercase = false;
        test_integer_to_string<I, C>(static_cast<I>(0x6F), fmt, LIT("6f"));

        fmt.uppercase = true;
        test_integer_to_string<I, C>(static_cast<I>(0x6F), fmt, LIT("6F"));
    }
    {
        fmt.base = 36;
        fmt.uppercase = false;
        test_integer_to_string<I, C>(static_cast<I>(100), fmt, LIT("2s"));

        fmt.uppercase = true;
        test_integer_to_string<I, C>(static_cast<I>(100), fmt, LIT("2S"));
    }

    // uppercase has no effect on digits 0-9
    {
        fmt.base = 10;
        fmt.uppercase = true;
        test_integer_to_string<I, C>(static_cast<I>(42), fmt, LIT("42"));
        fmt.uppercase = false;
    }

    // force_sign adds a leading '+' to non-negative values (including zero), and
    // never overrides the '-' that a negative value already gets
    {
        fmt.base = 10;
        fmt.force_sign = true;
        test_integer_to_string<I, C>(static_cast<I>(0), fmt, LIT("+0"));
        test_integer_to_string<I, C>(static_cast<I>(42), fmt, LIT("+42"));

        if constexpr (std::is_signed<I>::value)
        {
            test_integer_to_string<I, C>(static_cast<I>(-42), fmt, LIT("-42"));
        }

        fmt.force_sign = false;
    }

    // uppercase and force_sign combine independently of one another
    {
        fmt.base = 16;
        fmt.uppercase = true;
        fmt.force_sign = true;
        test_integer_to_string<I, C>(static_cast<I>(0x6F), fmt, LIT("+6F"));

        fmt.uppercase = false;
        fmt.force_sign = false;
    }

    // uppercase at base 11: the smallest base where letter digits ('a'/'A') appear
    {
        fmt.base = 11;
        fmt.uppercase = false;
        test_integer_to_string<I, C>(static_cast<I>(10), fmt, LIT("a"));

        fmt.uppercase = true;
        test_integer_to_string<I, C>(static_cast<I>(10), fmt, LIT("A"));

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
            test_integer_to_string<I, C>(static_cast<I>(-0x6F), fmt, LIT("-6F"));
        }

        fmt.uppercase = false;
        fmt.force_sign = false;
    }

    // a default-constructed integer_to_string_format_options (base 10, no uppercase, no forced
    // sign) round-trips a plain value exactly as-is
    {
        const strconv::integer_to_string_format_options default_fmt;
        test_integer_to_string<I, C>(static_cast<I>(123), default_fmt, LIT("123"));
    }
}

//==============================================================================

template <typename I, typename C>
void test_integer_type()
{
    test_integer_to_string<I, C>();
    test_integer_from_string<I, C>();
    test_integer_overflow_scenarios<C>();
    test_integer_format_options<I, C>();
}

template <typename I>
void test_integer()
{
    test_integer_type<I, char>();
    test_integer_type<I, wchar_t>();
#if defined(__cpp_lib_char8_t)
    test_integer_type<I, char8_t>();
#endif
    test_integer_type<I, char16_t>();
    test_integer_type<I, char32_t>();
}

//VX_TEST_CASE(test_all_integer)
//{
//    test_integer<char>();
//    test_integer<signed char>();
//    test_integer<unsigned char>();
//    test_integer<short>();
//    test_integer<unsigned short>();
//    test_integer<int>();
//    test_integer<unsigned int>();
//    test_integer<long>();
//    test_integer<unsigned long>();
//    test_integer<long long>();
//    test_integer<unsigned long long>();
//}

//==============================================================================
// hex
//==============================================================================

// element-wise compare, as opposed to all_of() above, which checks every element
// against a single constant value
bool bytes_equal(const uint8_t* a, const uint8_t* b, size_t n)
{
    for (size_t i = 0; i < n; ++i)
    {
        if (a[i] != b[i])
        {
            return false;
        }
    }

    return true;
}

// Same rationale as test_common_to_string(): walk every buffer size from 0 through
// correct.size() (and a bit beyond) to make sure buffer_too_small is reported
// exactly, and that we never read or write outside the given bounds.
template <typename C>
void test_hex_encode_buffer_sizes(const uint8_t* data, size_t data_size, const std::basic_string_view<C> correct, bool uppercase)
{
    constexpr size_t buf_prefix = 20;
    constexpr size_t buf_suffix = 30;
    constexpr size_t extra_chars = 3;
    constexpr size_t max_hex_chars = 256; // generous bound for all of our test payloads
    constexpr size_t buf_size = buf_prefix + max_hex_chars + buf_suffix;
    constexpr C fill_char = '@';

    VX_CHECK(correct.size() + extra_chars <= max_hex_chars);

    std::array<C, buf_size> buf;
    C* const buf_begin = buf.data();
    C* const buf_end = buf_begin + buf_size;
    C* const first = buf_begin + buf_prefix;

    for (size_t n = 0; n <= correct.size() + extra_chars; ++n)
    {
        VX_CHECK(n <= static_cast<size_t>(buf_end - first));
        buf.fill(fill_char);

        const strconv::to_string_result res = strconv::to_hex_string<C>(data, data_size, first, n, uppercase);
        C* const last = first + n;

        if (n < correct.size())
        {
            VX_CHECK(res.count == 0);
            VX_CHECK(res.err == strconv::to_string_error::buffer_too_small);
            VX_CHECK(all_of(buf_begin, buf_prefix, fill_char));
            // [first, last) is unspecified
            VX_CHECK(all_of(last, buf_suffix, fill_char));
        }
        else
        {
            VX_CHECK(res.count == correct.size());
            VX_CHECK(res.err == strconv::to_string_error::none);
            VX_CHECK(all_of(buf_begin, buf_prefix, fill_char));
            VX_CHECK(test_equal(first, res.count, correct.data(), correct.size()));
            VX_CHECK(all_of(first + res.count, buf_suffix, fill_char));
        }
    }
}

// Same as test_hex_encode_buffer_sizes(), but for from_hex_string() decoding into a byte buffer.
template <typename C>
void test_hex_decode_buffer_sizes(const std::basic_string_view<C> hex, const uint8_t* correct, size_t correct_size)
{
    constexpr size_t buf_prefix = 20;
    constexpr size_t buf_suffix = 30;
    constexpr size_t extra_bytes = 3;
    constexpr size_t max_bytes = 128; // generous bound for all of our test payloads
    constexpr size_t buf_size = buf_prefix + max_bytes + buf_suffix;
    constexpr uint8_t fill_byte = 0xCC;

    VX_CHECK(correct_size + extra_bytes <= max_bytes);

    std::array<uint8_t, buf_size> buf;
    uint8_t* const buf_begin = buf.data();
    uint8_t* const buf_end = buf_begin + buf_size;
    uint8_t* const first = buf_begin + buf_prefix;

    for (size_t n = 0; n <= correct_size + extra_bytes; ++n)
    {
        VX_CHECK(n <= static_cast<size_t>(buf_end - first));
        buf.fill(fill_byte);

        const strconv::from_string_result res = strconv::from_hex_string(hex.data(), hex.size(), first, n);
        uint8_t* const last = first + n;

        if (n < correct_size)
        {
            VX_CHECK(res.count == 0);
            VX_CHECK(res.err == strconv::from_string_error::buffer_too_small);
            VX_CHECK(all_of(buf_begin, buf_prefix, fill_byte));
            // [first, last) is unspecified
            VX_CHECK(all_of(last, buf_suffix, fill_byte));
        }
        else
        {
            VX_CHECK(res.count == correct_size);
            VX_CHECK(res.err == strconv::from_string_error::none);
            VX_CHECK(all_of(buf_begin, buf_prefix, fill_byte));
            VX_CHECK(correct_size == 0 || bytes_equal(first, correct, correct_size));
            VX_CHECK(all_of(first + res.count, buf_suffix, fill_byte));
        }
    }
}

// Encodes data both ways (lower/upper), checks the string-returning overload, and
// round-trips both encodings back through from_hex_string() to recover the original bytes.
template <typename C>
void test_hex_case(const uint8_t* data, size_t data_size, const std::basic_string_view<C> lower, const std::basic_string_view<C> upper)
{
    test_hex_encode_buffer_sizes<C>(data, data_size, lower, false);
    test_hex_encode_buffer_sizes<C>(data, data_size, upper, true);

    test_hex_decode_buffer_sizes<C>(lower, data, data_size);
    test_hex_decode_buffer_sizes<C>(upper, data, data_size);

    // the string-returning overload always produces lowercase output
    {
        std::basic_string<C> out;
        const strconv::to_string_result res = strconv::to_hex_string(data, data_size, out);

        VX_CHECK(res.count == lower.size());
        VX_CHECK(res.err == strconv::to_string_error::none);
        VX_CHECK(test_equal(out.data(), out.size(), lower.data(), lower.size()));
    }
}

template <typename C>
void test_hex_decode_errors()
{
    // an invalid character anywhere in a pair is rejected
    {
        uint8_t out[4];
        const strconv::from_string_result res = strconv::from_hex_string(LIT("zz"), str_length(LIT("zz")), out, sizeof(out));
        VX_CHECK(res.count == 0);
        VX_CHECK(res.err == strconv::from_string_error::invalid_argument);
    }
    {
        uint8_t out[4];
        const strconv::from_string_result res = strconv::from_hex_string(LIT("1z"), str_length(LIT("1z")), out, sizeof(out));
        VX_CHECK(res.count == 0);
        VX_CHECK(res.err == strconv::from_string_error::invalid_argument);
    }

    // an invalid trailing half-byte is also rejected
    {
        uint8_t out[4];
        const strconv::from_string_result res = strconv::from_hex_string(LIT("z"), str_length(LIT("z")), out, sizeof(out));
        VX_CHECK(res.count == 0);
        VX_CHECK(res.err == strconv::from_string_error::invalid_argument);
    }

    // odd-length input: the trailing nibble becomes its own byte, unshifted
    {
        uint8_t out[4] = {};
        const strconv::from_string_result res = strconv::from_hex_string(LIT("123"), str_length(LIT("123")), out, sizeof(out));
        VX_CHECK(res.count == 2);
        VX_CHECK(res.err == strconv::from_string_error::none);
        VX_CHECK(out[0] == 0x12);
        VX_CHECK(out[1] == 0x03);
    }

    // mixed-case digits decode identically to same-case digits
    {
        uint8_t out[4] = {};
        const strconv::from_string_result res = strconv::from_hex_string(LIT("AbCd"), str_length(LIT("AbCd")), out, sizeof(out));
        VX_CHECK(res.count == 2);
        VX_CHECK(res.err == strconv::from_string_error::none);
        VX_CHECK(out[0] == 0xAB);
        VX_CHECK(out[1] == 0xCD);
    }

    // empty input needs no buffer space and succeeds trivially
    {
        uint8_t out[4] = {};
        const strconv::from_string_result res = strconv::from_hex_string(LIT(""), str_length(LIT("")), out, 0);
        VX_CHECK(res.count == 0);
        VX_CHECK(res.err == strconv::from_string_error::none);
    }

    // buffer_too_small is reported even for otherwise well-formed input
    {
        uint8_t out[1];
        const strconv::from_string_result res = strconv::from_hex_string(LIT("aabb"), str_length(LIT("aabb")), out, sizeof(out));
        VX_CHECK(res.count == 0);
        VX_CHECK(res.err == strconv::from_string_error::buffer_too_small);
    }
}

template <typename C>
void test_hex_uppercase_option()
{
    // uppercase defaults to false when the parameter is omitted
    {
        static const uint8_t data[] = { 0xAB, 0xCD, 0xEF };
        C buf_default[6];
        C buf_explicit[6];

        const strconv::to_string_result res_default = strconv::to_hex_string<C>(data, sizeof(data), buf_default, 6);
        const strconv::to_string_result res_explicit = strconv::to_hex_string<C>(data, sizeof(data), buf_explicit, 6, false);

        VX_CHECK(res_default.count == res_explicit.count);
        VX_CHECK(res_default.err == res_explicit.err);
        VX_CHECK(test_equal(buf_default, res_default.count, buf_explicit, res_explicit.count));
        VX_CHECK(test_equal(buf_default, res_default.count, LIT("abcdef"), str_length(LIT("abcdef"))));
    }

    // digits 0-9 have no letter case, so the uppercase flag should leave them untouched
    {
        static const uint8_t data[] = { 0x01, 0x23, 0x45, 0x67, 0x89 };
        test_hex_case<C>(data, sizeof(data), LIT("0123456789"), LIT("0123456789"));
    }

    // a payload made entirely of letter nibbles: only the case of the letters should differ
    {
        static const uint8_t data[] = { 0xAB, 0xCD, 0xEF };
        test_hex_case<C>(data, sizeof(data), LIT("abcdef"), LIT("ABCDEF"));
    }

    // a digit nibble and a letter nibble packed into the same byte
    {
        static const uint8_t data[] = { 0xA9, 0x1F };
        test_hex_case<C>(data, sizeof(data), LIT("a91f"), LIT("A91F"));
    }

    // uppercase must not affect how many chars are needed, or whether buffer_too_small fires
    {
        static const uint8_t data[] = { 0xAB, 0xCD };
        C buf[3];

        const strconv::to_string_result lo = strconv::to_hex_string<C>(data, sizeof(data), buf, 3, false);
        const strconv::to_string_result hi = strconv::to_hex_string<C>(data, sizeof(data), buf, 3, true);

        VX_CHECK(lo.count == 0);
        VX_CHECK(lo.err == strconv::to_string_error::buffer_too_small);
        VX_CHECK(hi.count == 0);
        VX_CHECK(hi.err == strconv::to_string_error::buffer_too_small);
    }
}

template <typename C>
void test_hex_type()
{
    test_hex_uppercase_option<C>();

    test_hex_case<C>(nullptr, 0, LIT(""), LIT(""));

    static const uint8_t single_00[] = { 0x00 };
    test_hex_case<C>(single_00, 1, LIT("00"), LIT("00"));

    static const uint8_t single_ff[] = { 0xFF };
    test_hex_case<C>(single_ff, 1, LIT("ff"), LIT("FF"));

    static const uint8_t word_deadbeef[] = { 0xDE, 0xAD, 0xBE, 0xEF };
    test_hex_case<C>(word_deadbeef, 4, LIT("deadbeef"), LIT("DEADBEEF"));

    static const uint8_t mixed[] = { 0xAB, 0xCD, 0xEF, 0x01, 0x23, 0x45, 0x67, 0x89 };
    test_hex_case<C>(mixed, 8, LIT("abcdef0123456789"), LIT("ABCDEF0123456789"));

    static const uint8_t all_nibbles[] = {
        0x00, 0x11, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77,
        0x88, 0x99, 0xAA, 0xBB, 0xCC, 0xDD, 0xEE, 0xFF
    };
    test_hex_case<C>(all_nibbles, 16, LIT("00112233445566778899aabbccddeeff"), LIT("00112233445566778899AABBCCDDEEFF"));

    test_hex_decode_errors<C>();
}

void test_hex()
{
    test_hex_type<char>();
    test_hex_type<wchar_t>();
#if defined(__cpp_lib_char8_t)
    test_hex_type<char8_t>();
#endif
    test_hex_type<char16_t>();
    test_hex_type<char32_t>();
}

//VX_TEST_CASE(test_all_hex)
//{
//    test_hex();
//}

//==============================================================================

template <typename F, typename C>
void test_float_from_string(const strconv::float_format format)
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

    // Fhe UCRF considers indeterminate NaN to be negative quiet NaN with no payload bits set.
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

//==============================================================================

template <typename F, typename C, size_t N>
void run_float_test_cases(const float_to_string_test_case<F, char> (&cases)[N])
{
    for (const auto& t : cases)
    {
        const auto tmp = widen<C>(t.correct);
        const strconv::float_to_string_format_options<C> fmt{ t.fmt.format, t.fmt.precision };
        test_common_to_string<F, C>(t.value, fmt, tmp);
    }
}

template <typename F>
struct float_tester_data;

template <>
struct float_tester_data<float>
{
    static constexpr float lwg_2403_correct = 0x1.fffffep0f;

    static inline constexpr auto& from_string_test_cases_1 = float_from_string_test_cases;
    static inline constexpr auto& from_string_test_cases_2 = floating_point_test_cases_float;

    static inline constexpr auto& to_string_test_cases_base = float_to_string_test_cases;

    static inline constexpr auto& to_string_test_cases_hex = float_hex_to_string_test_cases;
    static inline constexpr auto& to_string_test_cases_fixed = float_fixed_to_string_test_cases;
    static inline constexpr auto& to_string_test_cases_scientific = float_scientific_to_string_test_cases;

    template <typename C>
    static void test_to_string_fixed_cases()
    {
        run_float_test_cases<float, C>(to_string_test_cases_fixed);
    }

    template <typename C>
    static void test_to_string_scientific_cases()
    {
        run_float_test_cases<float, C>(to_string_test_cases_scientific);
    }
};

template <>
struct float_tester_data<double>
{
    static constexpr double lwg_2403_correct = 0x1.fffffdp0;

    static inline constexpr auto& from_string_test_cases_1 = double_from_string_test_cases;
    static inline constexpr auto& from_string_test_cases_2 = floating_point_test_cases_double;

    static inline constexpr auto& to_string_test_cases_base = double_to_string_test_cases;

    static inline constexpr auto& to_string_test_cases_hex = double_hex_to_string_test_cases;

    static inline constexpr auto& to_string_test_cases_fixed = double_fixed_to_string_test_cases_1;
    static inline constexpr auto& to_string_test_cases_fixed_2 = double_fixed_to_string_test_cases_2;
    static inline constexpr auto& to_string_test_cases_fixed_3 = double_fixed_to_string_test_cases_3;
    static inline constexpr auto& to_string_test_cases_fixed_4 = double_fixed_to_string_test_cases_4;

    static inline constexpr auto& to_string_test_cases_scientific = double_scientific_to_string_test_cases_1;
    static inline constexpr auto& to_string_test_cases_scientific_2 = double_scientific_to_string_test_cases_2;
    static inline constexpr auto& to_string_test_cases_scientific_3 = double_scientific_to_string_test_cases_3;
    static inline constexpr auto& to_string_test_cases_scientific_4 = double_scientific_to_string_test_cases_4;

    template <typename C>
    static void test_to_string_fixed_cases()
    {
        run_float_test_cases<double, C>(to_string_test_cases_fixed);
        run_float_test_cases<double, C>(to_string_test_cases_fixed_2);
        run_float_test_cases<double, C>(to_string_test_cases_fixed_3);
        run_float_test_cases<double, C>(to_string_test_cases_fixed_4);
    }

    template <typename C>
    static void test_to_string_scientific_cases()
    {
        run_float_test_cases<double, C>(to_string_test_cases_scientific);
        run_float_test_cases<double, C>(to_string_test_cases_scientific_2);
        run_float_test_cases<double, C>(to_string_test_cases_scientific_3);
        run_float_test_cases<double, C>(to_string_test_cases_scientific_4);
    }
};

//==============================================================================
// format option tests (uppercase / force_sign / decimal_point / force_exp_sign / round)
//==============================================================================

// The following tests deliberately avoid hand-computing any new numeric output.
// Instead they take the already-verified baseline strings from the test-case
// tables (formatted with default options) and derive what the same value must
// look like with one extra option flipped, via a plain text transform. That way
// we're only testing "does the option apply correctly", not re-deriving the
// underlying float-to-decimal math ourselves.

template <typename C>
void apply_uppercase_transform(std::basic_string<C>& s)
{
    for (size_t i = 0; i < s.size(); ++i)
    {
        C& c = s.data()[i];
        if (c >= static_cast<C>('a') && c <= static_cast<C>('z'))
        {
            c = static_cast<C>(c - static_cast<C>('a') + static_cast<C>('A'));
        }
    }
}

// force_sign only ever adds a leading '+' to a value that would otherwise have no
// sign; it never changes or removes the '-' that a negative value already has.
template <typename C>
std::basic_string<C> apply_force_sign_transform(const std::basic_string<C>& s)
{
    std::basic_string<C> out;

    if (s.size() > 0 && s.data()[0] == static_cast<C>('-'))
    {
        out = s;
    }
    else
    {
        out.resize(s.size() + 1);
        out.data()[0] = static_cast<C>('+');
        for (size_t i = 0; i < s.size(); ++i)
        {
            out.data()[i + 1] = s.data()[i];
        }
    }

    return out;
}

// there is at most one '.' in any formatted value, so a single substitution suffices
template <typename C>
std::basic_string<C> apply_decimal_point_transform(const std::basic_string<C>& s, C dp)
{
    std::basic_string<C> out = s;

    for (size_t i = 0; i < out.size(); ++i)
    {
        if (out.data()[i] == static_cast<C>('.'))
        {
            out.data()[i] = dp;
            break;
        }
    }

    return out;
}

// force_exp_sign only inserts a '+' right after the exponent marker when the exponent
// is non-negative and therefore has no sign of its own yet.
//
// The marker character must be passed in explicitly rather than guessed: scientific
// format only ever uses 'e'/'E', and hex format only ever uses 'p'/'P' -- but hex
// digits themselves include 'e' (0-9, a-f), so a hex mantissa like "1.e2p5" can
// legitimately contain an 'e' that is NOT the exponent marker. Searching generically
// for either letter would match that mantissa digit first and corrupt the result.
template <typename C>
std::basic_string<C> apply_force_exp_sign_transform(const std::basic_string<C>& s, C marker_lower, C marker_upper)
{
    for (size_t i = 0; i < s.size(); ++i)
    {
        const C c = s.data()[i];
        const bool is_exp_marker = (c == marker_lower) || (c == marker_upper);

        if (!is_exp_marker)
        {
            continue;
        }

        if ((i + 1) < s.size())
        {
            const C next = s.data()[i + 1];
            const bool has_unsigned_digit_next = (next >= static_cast<C>('0') && next <= static_cast<C>('9'));

            if (has_unsigned_digit_next)
            {
                std::basic_string<C> out;
                out.resize(s.size() + 1);

                for (size_t j = 0; j <= i; ++j)
                {
                    out.data()[j] = s.data()[j];
                }
                out.data()[i + 1] = static_cast<C>('+');
                for (size_t j = i + 1; j < s.size(); ++j)
                {
                    out.data()[j + 1] = s.data()[j];
                }

                return out;
            }
        }

        break; // marker already has an explicit sign, or nothing follows it
    }

    return s;
}

//==============================================================================

template <typename F, typename C, size_t N>
void run_float_test_cases_uppercase(const float_to_string_test_case<F, char> (&cases)[N])
{
    for (const auto& t : cases)
    {
        auto expected = widen<C>(t.correct);
        apply_uppercase_transform<C>(expected);

        strconv::float_to_string_format_options<C> fmt{ t.fmt.format, t.fmt.precision };
        fmt.uppercase = true;

        test_common_to_string<F, C>(t.value, fmt, std::basic_string_view<C>(expected.data(), expected.size()));
    }
}

template <typename F, typename C, size_t N>
void run_float_test_cases_force_sign(const float_to_string_test_case<F, char> (&cases)[N])
{
    for (const auto& t : cases)
    {
        const auto base = widen<C>(t.correct);
        const auto expected = apply_force_sign_transform<C>(base);

        strconv::float_to_string_format_options<C> fmt{ t.fmt.format, t.fmt.precision };
        fmt.force_sign = true;

        test_common_to_string<F, C>(t.value, fmt, std::basic_string_view<C>(expected.data(), expected.size()));
    }
}

template <typename F, typename C, size_t N>
void run_float_test_cases_decimal_point(const float_to_string_test_case<F, char> (&cases)[N], C dp)
{
    for (const auto& t : cases)
    {
        const auto base = widen<C>(t.correct);
        const auto expected = apply_decimal_point_transform<C>(base, dp);

        strconv::float_to_string_format_options<C> fmt{ t.fmt.format, t.fmt.precision };
        fmt.decimal_point = dp;

        test_common_to_string<F, C>(t.value, fmt, std::basic_string_view<C>(expected.data(), expected.size()));
    }
}

template <typename F, typename C, size_t N>
void run_float_test_cases_force_exp_sign(const float_to_string_test_case<F, char> (&cases)[N], C marker_lower, C marker_upper)
{
    for (const auto& t : cases)
    {
        const auto base = widen<C>(t.correct);
        const auto expected = apply_force_exp_sign_transform<C>(base, marker_lower, marker_upper);

        strconv::float_to_string_format_options<C> fmt{ t.fmt.format, t.fmt.precision };
        fmt.force_exp_sign = true;

        test_common_to_string<F, C>(t.value, fmt, std::basic_string_view<C>(expected.data(), expected.size()));
    }
}

template <typename F, typename C>
void test_float_format_options()
{
    using tester_data = float_tester_data<F>;

    // uppercase and force_sign are exercised against both the general table (which
    // contains inf/nan and, depending on magnitude, scientific-resolved output) and
    // the hex table (which always contains letter digits and an exponent marker)
    run_float_test_cases_uppercase<F, C>(tester_data::to_string_test_cases_base);
    run_float_test_cases_uppercase<F, C>(tester_data::to_string_test_cases_hex);

    run_float_test_cases_force_sign<F, C>(tester_data::to_string_test_cases_base);
    run_float_test_cases_force_sign<F, C>(tester_data::to_string_test_cases_hex);

    // decimal_point: swap '.' for a non-default separator
    run_float_test_cases_decimal_point<F, C>(tester_data::to_string_test_cases_base, static_cast<C>(','));

    // force_exp_sign
    run_float_test_cases_force_exp_sign<F, C>(tester_data::to_string_test_cases_scientific, static_cast<C>('e'), static_cast<C>('E'));
    run_float_test_cases_force_exp_sign<F, C>(tester_data::to_string_test_cases_hex, static_cast<C>('p'), static_cast<C>('P'));

    // round: 0.1875 (== 3/16, exact in binary) formatted fixed with precision 2 has
    // digits "18|75...". The first dropped digit is 7 (unambiguously > 5, no tie to
    // worry about), so round=true must round up to "0.19" while round=false must
    // truncate to "0.18".
    {
        strconv::float_to_string_format_options<C> fmt{ strconv::float_format::fixed, 2 };

        fmt.round = true;
        test_common_to_string<F, C>(static_cast<F>(0.1875), fmt, LIT("0.19"));

        fmt.round = false;
        test_common_to_string<F, C>(static_cast<F>(0.1875), fmt, LIT("0.18"));
    }
}

template <typename F, typename C>
void test_float_type()
{
    VX_SECTION("general");
    {
        const strconv::float_format formats[] = {
            strconv::float_format::general,
            strconv::float_format::scientific,
            strconv::float_format::fixed,
            strconv::float_format::hex
        };

        for (const auto& fmt : formats)
        {
            test_float_from_string<F, C>(fmt);
        }
    }

    using tester_data = float_tester_data<F>;
    const strconv::float_from_string_format_options<C> general_fmt{ strconv::float_format::general };

    VX_SECTION("from string rounding");
    {
        // See float_from_chars_test_cases.hpp in this directory.
        for (const auto& t : tester_data::from_string_test_cases_1)
        {
            const auto tmp = widen<C>(t.input);
            const strconv::float_from_string_format_options<C> fmt{ t.fmt.format, static_cast<C>(t.fmt.decimal_point) };
            test_from_string<F, C>(tmp, fmt, t.correct_count, t.correct_err, t.correct_value);
        }

        {
            // See LWG-2403. This number (exactly 0x1.fffffd00000004 in infinite precision) behaves differently
            // when parsed as double and converted to float, versus being parsed as float directly.
            const C* const lwg_2403 = LIT("1.999999821186065729339276231257827021181583404541015625");
            constexpr F correct_value = tester_data::lwg_2403_correct;
            constexpr float twice_rounded_float = 0x1.fffffcp0f;
            test_from_string<F, C>(lwg_2403, general_fmt, 56, fse_none, correct_value);

            if constexpr (std::is_same<F, double>::value)
            {
                static_assert(static_cast<float>(correct_value) == twice_rounded_float);
            }
        }
    }

    VX_SECTION("from string");
    {
        for (const auto& p : tester_data::from_string_test_cases_2)
        {
            const auto tmp = widen<C>(p.first);
            test_from_string<F, C>(tmp, general_fmt, tmp.size(), fse_none, bit::bit_cast<F>(p.second));
        }
    }

    VX_SECTION("to string base");
    {
        run_float_test_cases<F, C>(tester_data::to_string_test_cases_base);
    }
    VX_SECTION("to string hex");
    {
        run_float_test_cases<F, C>(tester_data::to_string_test_cases_hex);
    }
    VX_SECTION("to string fixed");
    {
        tester_data::template test_to_string_fixed_cases<C>();
    }
    VX_SECTION("to string scientific");
    {
        tester_data::template test_to_string_scientific_cases<C>();
    }
    VX_SECTION("format options");
    {
        test_float_format_options<F, C>();
    }
}

template <typename F>
void test_float()
{
    test_float_type<F, char>();
    test_float_type<F, wchar_t>();
#if defined(__cpp_lib_char8_t)
    test_float_type<F, char8_t>();
#endif
    test_float_type<F, char16_t>();
    test_float_type<F, char32_t>();
}

VX_TEST_CASE(test_all_float)
{
    VX_MESSAGE("float");
    {
        test_float<float>();
    }
    VX_MESSAGE("double");
    {
        test_float<double>();
    }
}

VX_TEST_CASE(test_empty_and_sign_only_integers)
{
    int i = 0;
    unsigned u = 0;
    const char* null = nullptr;

    VX_CHECK(strconv::from_string(null, 0, i).err == strconv::from_string_error::invalid_argument);
    VX_CHECK(strconv::from_string(null, 0, u).err == strconv::from_string_error::invalid_argument);
    VX_CHECK(strconv::from_string("+", 1, i).err == strconv::from_string_error::invalid_argument);
    VX_CHECK(strconv::from_string("-", 1, i).err == strconv::from_string_error::invalid_argument);
}

VX_TEST_CASE(test_huge_float_input)
{
    const std::string inputs[] = { std::string(900, '9'), "1e39", "-1e100" };

    for (const std::string& s : inputs)
    {
        float f = 0.0f;
        const auto res = strconv::from_string(s.data(), s.size(), f);
        VX_CHECK(res.err == strconv::from_string_error::out_of_range);
    }

    const std::string max = "340282346638528859811704183484516925440";
    float f = 0.0f;
    VX_CHECK(strconv::from_string(max.data(), max.size(), f).err == strconv::from_string_error::none);
}

VX_TEST_CASE(test_integer_prefix)
{
    char buf[16];
    strconv::integer_to_string_format_options fmt;
    fmt.base = 16;

    auto res = strconv::write_integer<int, true>(255, buf, sizeof(buf), fmt);
    VX_CHECK(std::string(buf, res.count) == "0xff");

    res = strconv::write_integer<int, true>(-255, buf, sizeof(buf), fmt);
    VX_CHECK(std::string(buf, res.count) == "-0xff");
}

VX_TEST_CASE(test_long_and_tiny_float_input)
{
    float f = 0.0f;

    const std::string tiny = "1e-825";
    VX_CHECK(strconv::from_string(tiny.data(), tiny.size(), f).err == strconv::from_string_error::out_of_range);

    const std::string long_input = std::string(900, '1') + "e-900";
    VX_CHECK(strconv::from_string(long_input.data(), long_input.size(), f).err == strconv::from_string_error::none);
    VX_CHECK(f == 1.0f / 9.0f);
}

//==============================================================================
// float keywords (inf, nan) with unexpected input
//==============================================================================

// ascii::to_lower is just c | 0x20. That is enough to look for a letter, because
// only the letter itself and its uppercase form can produce it.
template <typename C>
static void test_ascii_lower_has_no_false_matches(const uint32_t last)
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
    VX_CHECK(mismatches == 0);
}

VX_TEST_CASE(test_ascii_lower_matches_only_letters)
{
    test_ascii_lower_has_no_false_matches<char>(0xFF);
    test_ascii_lower_has_no_false_matches<char16_t>(0xFFFF);
}

static void check_float_keyword(const std::string_view text, const strconv::from_string_error err, const size_t count)
{
    // exactly sized, with no terminator, so a sanitizer can catch over-reads
    const std::vector<char> input(text.begin(), text.end());
    float f = 0.0f;
    const auto res = strconv::from_string(input.data(), input.size(), f);
    VX_CHECK(res.err == err);
    VX_CHECK(res.count == count);
}

VX_TEST_CASE(test_float_keywords_with_non_ascii_input)
{
    constexpr auto invalid = strconv::from_string_error::invalid_argument;
    constexpr auto none = strconv::from_string_error::none;

    check_float_keyword("i\xC3\xA9", invalid, 0);
    check_float_keyword("n\xC3\xA9", invalid, 0);
    check_float_keyword("in\xC3", invalid, 0);
    check_float_keyword("inf\xC3\xA9", none, 3);
    check_float_keyword("nan\xC3\xA9", none, 3);
    check_float_keyword("nan(\xC3\xA9)", none, 3);
    check_float_keyword("nan(ab\x80", none, 3);
}

VX_TEST_CASE(test_truncated_float_keywords)
{
    constexpr auto invalid = strconv::from_string_error::invalid_argument;
    constexpr auto none = strconv::from_string_error::none;

    check_float_keyword("i", invalid, 0);
    check_float_keyword("in", invalid, 0);
    check_float_keyword("n", invalid, 0);
    check_float_keyword("na", invalid, 0);
    check_float_keyword("-i", invalid, 0);
    check_float_keyword("infin", none, 3);
    check_float_keyword("nan(", none, 3);
}

//==============================================================================
// edge cases
//==============================================================================

// Regression: the sign character's value (not 1) was added to the length
VX_TEST_CASE(test_signed_integer_to_std_string)
{
    std::string s;

    strconv::to_string(-5, s);
    VX_CHECK(s == "-5");

    strconv::integer_to_string_format_options fmt;
    fmt.force_sign = true;
    strconv::to_string(5, s, fmt);
    VX_CHECK(s == "+5");
}

template <typename F>
static bool scientific_equals(F value, uint32_t precision, const char* expected)
{
    strconv::float_to_string_format_options<char> fmt;
    fmt.format = strconv::float_format::scientific;
    fmt.precision = precision;

    char buf[64];
    const auto res = strconv::to_string(value, buf, sizeof(buf), fmt);
    return std::string(buf, res.count) == expected;
}

// Regression: a non-zero fraction was ignored when rounding inside the integer part
VX_TEST_CASE(test_scientific_rounding_uses_fraction)
{
    VX_CHECK(scientific_equals(125.0, 1, "1.2e2")); // exact tie, rounds to even
    VX_CHECK(scientific_equals(125.51447554698963, 1, "1.3e2"));
    VX_CHECK(scientific_equals(144345.20118605247, 4, "1.4435e5"));
    VX_CHECK(scientific_equals(-25.155742645263672f, 0, "-3e1"));
}

// Regression: trailing fraction zeros made an exact tie look like it was above half
VX_TEST_CASE(test_float_parse_ties_to_even)
{
    float f = 0.0f;
    VX_CHECK(strconv::from_string(std::string("16777217.0"), f).err == strconv::from_string_error::none);
    VX_CHECK(f == 16777216.0f);

    VX_CHECK(strconv::from_string(std::string("718876200e-1"), f).err == strconv::from_string_error::none);
    VX_CHECK(f == 71887616.0f);

    double d = 0.0;
    VX_CHECK(strconv::from_string(std::string("141121175200182650e-1"), d).err == strconv::from_string_error::none);
    VX_CHECK(d == 14112117520018264.0);
}

// Detects whether from_string(ptr, size_variable, int_out) resolves to one overload
template <typename T, typename = void>
struct can_parse_with_size : std::false_type
{};

template <typename T>
struct can_parse_with_size<T, std::void_t<decltype(strconv::from_string(
    std::declval<const char*&>(), std::declval<size_t&>(), std::declval<T&>()))>> : std::true_type
{};

// Must not be ambiguous with from_string(ptr, out, base)
VX_TEST_CASE(test_from_string_with_size_variable_is_callable)
{
    VX_CHECK(can_parse_with_size<int>::value);
    VX_CHECK(can_parse_with_size<unsigned>::value);
    VX_CHECK(can_parse_with_size<long long>::value);
    VX_CHECK(can_parse_with_size<size_t>::value);
    VX_CHECK(can_parse_with_size<double>::value);
}

VX_TEST_CASE(test_from_string_size_and_base_overloads)
{
    const char* s = "1234";
    int out = 0;

    // only the first `size` characters are read, and size is left alone
    size_t size = 2;
    VX_CHECK(strconv::from_string(s, size, out).err == strconv::from_string_error::none);
    VX_CHECK(out == 12 && size == 2);

    const size_t const_size = 3;
    VX_CHECK(strconv::from_string(s, const_size, out).err == strconv::from_string_error::none);
    VX_CHECK(out == 123);

    VX_CHECK(strconv::from_string(s, size, out, 16).err == strconv::from_string_error::none);
    VX_CHECK(out == 0x12);

    // null-terminated forms
    int base = 16;
    VX_CHECK(strconv::from_string(s, out).err == strconv::from_string_error::none);
    VX_CHECK(out == 1234);
    VX_CHECK(strconv::from_string(s, out, base).err == strconv::from_string_error::none);
    VX_CHECK(out == 0x1234 && base == 16);

    // a constant base after a size_t output is still a base
    const int const_base = 16;
    size_t big = 0;
    VX_CHECK(strconv::from_string(s, big, 16).err == strconv::from_string_error::none);
    VX_CHECK(big == 0x1234);
    big = 0;
    VX_CHECK(strconv::from_string(s, big, const_base).err == strconv::from_string_error::none);
    VX_CHECK(big == 0x1234);
}

VX_TEST_CASE(test_to_string_allocation_failure)
{
    vx::test::small_string out;
    VX_CHECK(strconv::to_string(123456, out).err == strconv::to_string_error::allocation_failed);
    VX_CHECK(strconv::to_string(1.5, out).err == strconv::to_string_error::allocation_failed);
    VX_CHECK(strconv::to_hex_string("abc", 3, out).err == strconv::to_string_error::allocation_failed);
    VX_CHECK(out.size() == 0);
}

//==============================================================================

int main()
{
    return VX_RUN_TESTS();
}
