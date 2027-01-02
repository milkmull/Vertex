#include "vertex/base/hex.hpp"
#include "vertex_test/test.hpp"
#include <initializer_list>

namespace hex = vx::hex;

//=============================================================================

// independent reference for the value of any code unit
static int expected_value(const unsigned long long c)
{
    const char* const lower = "0123456789abcdef";
    const char* const upper = "0123456789ABCDEF";
    for (int i = 0; i < 16; ++i)
    {
        if (c == static_cast<unsigned long long>(lower[i]) || c == static_cast<unsigned long long>(upper[i]))
        {
            return i;
        }
    }
    return hex::invalid_value;
}

template <typename C>
static bool agrees(const C c, const unsigned long long code)
{
    const int want = expected_value(code);
    const bool valid = want != hex::invalid_value;
    return hex::value(c) == want
        && hex::is_hex(c) == valid
        && (!valid || hex::value_unchecked(c) == want);
}

// every code unit in the basic multilingual plane (or all 256 for bytes)
template <typename C>
static bool check_all_values()
{
    const unsigned long long count = sizeof(C) == 1 ? 0x100 : 0x10000;
    for (unsigned long long i = 0; i < count; ++i)
    {
        const C c = static_cast<C>(i);
        if (!agrees(c, i))
        {
            return false;
        }
    }
    return true;
}

// digit() and value() must be inverses of each other
template <typename C>
static bool check_round_trip()
{
    const char* const lower = "0123456789abcdef";
    for (size_t i = 0; i < 16; ++i)
    {
        const C d = hex::digit<C>(i);
        if (d != static_cast<C>(lower[i]) || hex::value(d) != static_cast<int>(i))
        {
            return false;
        }
    }
    return true;
}

//=============================================================================

VX_TEST_CASE(test_digit)
{
    VX_CHECK(hex::digit(0) == '0' && hex::digit(9) == '9');
    VX_CHECK(hex::digit(10) == 'a' && hex::digit(15) == 'f');
    VX_STATIC_CHECK(vx::traits::is_same<decltype(hex::digit(0)), char>::value);
    VX_STATIC_CHECK(vx::traits::is_same<decltype(hex::digit<wchar_t>(0)), wchar_t>::value);

    VX_CHECK(check_round_trip<char>());
    VX_CHECK(check_round_trip<wchar_t>());
    VX_CHECK(check_round_trip<char16_t>());
    VX_CHECK(check_round_trip<char32_t>());
#if VX_HAVE_STD_CHAR8_T
    VX_CHECK(check_round_trip<char8_t>());
#endif
}

VX_TEST_CASE(test_value_is_hex_and_unchecked)
{
    VX_CHECK(check_all_values<char>());
    VX_CHECK(check_all_values<wchar_t>());
    VX_CHECK(check_all_values<char16_t>());
    VX_CHECK(check_all_values<char32_t>());
#if VX_HAVE_STD_CHAR8_T
    VX_CHECK(check_all_values<char8_t>());
#endif
}

VX_TEST_CASE(test_boundaries)
{
    // neighbors of each valid range, including ones that case folding could hit
    for (const char c : { '/', ':', '@', 'G', '`', 'g', ' ', '\0', '\x10', '\x19' })
    {
        VX_CHECK(!hex::is_hex(c));
        VX_CHECK(hex::value(c) == hex::invalid_value);
    }
}

VX_TEST_CASE(test_wide_values_do_not_truncate)
{
    // the low byte looks like a hex digit, but the code unit is not one
    VX_CHECK(!hex::is_hex(static_cast<char16_t>(0x0130)));
    VX_CHECK(!hex::is_hex(static_cast<char16_t>(0xFF21))); // fullwidth 'A'
    VX_CHECK(!hex::is_hex(static_cast<char32_t>(0x10041)));
    VX_CHECK(!hex::is_hex(static_cast<char32_t>(0x80000030u)));
    VX_CHECK(!hex::is_hex(static_cast<char32_t>(0xFFFFFFFFu)));
}

VX_TEST_CASE(test_constexpr)
{
    VX_STATIC_CHECK(hex::digit(11) == 'b');
    VX_STATIC_CHECK(hex::value('F') == 15);
    VX_STATIC_CHECK(hex::value(u'7') == 7);
    VX_STATIC_CHECK(hex::value('x') == hex::invalid_value);
    VX_STATIC_CHECK(hex::value_unchecked('c') == 12);
    VX_STATIC_CHECK(hex::is_hex(U'a') && !hex::is_hex(L'g'));
}

int main()
{
    VX_RUN_TESTS();
    return 0;
}
