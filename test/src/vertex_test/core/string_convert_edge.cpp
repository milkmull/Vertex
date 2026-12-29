#include <cstdint>
#include <string>
#include <type_traits>
#include <utility>

#include "vertex/core/string_convert/from_string.hpp"
#include "vertex/core/string_convert/to_string.hpp"
#include "vertex_test/test.hpp"

using namespace vx;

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

// Known bug, not fixed: ambiguous with from_string(ptr, out, base)
VX_TEST_CASE(test_from_string_with_size_variable_is_callable)
{
    VX_CHECK(can_parse_with_size<int>::value);
}

int main()
{
    VX_RUN_TESTS();
    return 0;
}
