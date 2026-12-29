#include <cstdint>
#include <string>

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

int main()
{
    VX_RUN_TESTS();
    return 0;
}
