#include <type_traits>

#include "vertex/core/string/cstring.hpp"
#include "vertex_test/core/string/test_common.hpp"

namespace vx {
namespace test {

template <typename C>
static void test_ranges()
{
    const auto src = widen<C>("ab\0cd");

    VX_CHECK(str::length(src.c_str()) == 2);

    C buf[8]{};
    VX_CHECK(str::detail::copy_chars(buf, src.data(), 5) == buf);
    VX_CHECK(std::basic_string<C>(buf, 5) == src);
    VX_CHECK(buf[5] == C());

    VX_CHECK(str::detail::fill_chars(buf, 3, C('q')) == buf);
    VX_CHECK(std::basic_string<C>(buf, 5) == widen<C>("qqqcd"));
    VX_CHECK(str::detail::fill_chars(buf, 0, C('!')) == buf);
    VX_CHECK(buf[0] == C('q'));

    VX_CHECK(str::detail::compare_chars(src.data(), 5, src.data(), 5) == 0);
    VX_CHECK(str::detail::compare_chars(src.data(), 5, widen<C>("ab\0ce").data(), 5) < 0);
    VX_CHECK(str::detail::compare_chars(widen<C>("ab\0ce").data(), 5, src.data(), 5) > 0);
    VX_CHECK(str::detail::compare_chars(src.data(), 0, widen<C>("zz").data(), 0) == 0);

    VX_CHECK(str::detail::find_char_in(src.data(), 5, C('c')) == src.data() + 3);
    VX_CHECK(str::detail::find_char_in(src.data(), 5, C()) == src.data() + 2);
    VX_CHECK(str::detail::find_char_in(src.data(), 3, C('c')) == nullptr);
    VX_CHECK(str::detail::find_char_in(src.data(), 0, C('a')) == nullptr);
}

struct move_case
{
    size_t from;
    size_t to;
    size_t count;
    const char* expected;
};

// moves within "0123456789"
static constexpr move_case move_cases[] = {
    { 0, 0, 0, "0123456789" },
    { 3, 7, 0, "0123456789" },
    { 0, 0, 10, "0123456789" },
    { 4, 4, 3, "0123456789" },
    // no overlap
    { 0, 5, 3, "0123401289" },
    { 7, 0, 3, "7893456789" },
    // touching
    { 0, 3, 3, "0120126789" },
    { 3, 0, 3, "3453456789" },
    // destination overlaps the end of the source
    { 0, 1, 9, "0012345678" },
    { 0, 2, 5, "0101234789" },
    { 2, 3, 4, "0122345789" },
    // destination overlaps the start of the source
    { 1, 0, 9, "1234567899" },
    { 2, 0, 5, "2345656789" },
    { 3, 2, 4, "0134566789" },
    // ends of the buffer
    { 0, 9, 1, "0123456780" },
    { 9, 0, 1, "9123456789" },
};

template <typename C>
static void test_move()
{

    for (const move_case& t : move_cases)
    {
        auto s = widen<C>("0123456789");
        std::basic_string<C> expected;
        for (const char* p = t.expected; *p; ++p)
        {
            expected.push_back(static_cast<C>(*p));
        }

        VX_CHECK(str::detail::move_chars(&s[0] + t.to, s.data() + t.from, t.count) == &s[0] + t.to);
        VX_CHECK(s == expected);
    }
}

constexpr bool constexpr_move()
{
    char right[6] = "abcde";
    str::detail::move_chars(right + 1, right, 4);
    char left[6] = "abcde";
    str::detail::move_chars(left, left + 1, 4);
    return right[0] == 'a' && right[1] == 'a' && right[4] == 'd' && left[0] == 'b' && left[3] == 'e';
}

static_assert(constexpr_move(), "");
static_assert(str::detail::compare_chars("abc", 3, "abd", 3) < 0, "");

VX_TEST_CASE(char_ranges_ranges)
{
    VX_TEST_FOR_ALL_CHARS(test_ranges);
}

VX_TEST_CASE(char_ranges_move)
{
    VX_TEST_FOR_ALL_CHARS(test_move);
}

// Empty ranges may be null (run under UBSan to catch a mem call getting one).
template <typename C>
static void test_empty_null_ranges()
{
    C buf[1] = { C('a') };
    C* const null = nullptr;

    VX_CHECK(str::detail::copy_chars(buf, static_cast<const C*>(nullptr), 0) == buf);
    VX_CHECK(str::detail::copy_chars(null, buf, 0) == nullptr);
    VX_CHECK(str::detail::move_chars(buf, static_cast<const C*>(nullptr), 0) == buf);
    VX_CHECK(str::detail::move_chars(null, buf, 0) == nullptr);
    VX_CHECK(str::detail::fill_chars(null, 0, C('x')) == nullptr);
    VX_CHECK(str::detail::compare_chars<C>(nullptr, 0, nullptr, 0) == 0);
    VX_CHECK(str::detail::find_char_in(static_cast<const C*>(nullptr), 0, C('a')) == nullptr);
    VX_CHECK(buf[0] == C('a'));
}

VX_TEST_CASE(char_ranges_empty_null_ranges)
{
    VX_TEST_FOR_ALL_CHARS(test_empty_null_ranges);
}

VX_TEST_CASE(char_ranges_high_bytes_are_unsigned)
{
    VX_CHECK(str::detail::compare_chars("\x80", 1, "\x7f", 1) > 0);
}

} // namespace test
} // namespace vx

int main()
{
    return VX_RUN_TESTS();
}
