#include <type_traits>

#include "vertex/core/string/char_traits.hpp"
#include "vertex_test/core/string_test_common.hpp"

namespace vx {
namespace test {

template <typename C>
static void test_types()
{
    using tr = str::char_traits<C>;
    static_assert(std::is_same<typename tr::char_type, C>::value, "");
    static_assert(tr::eq(C('a'), C('a')) && !tr::eq(C('a'), C('b')), "");
    static_assert(tr::lt(C('a'), C('b')) && !tr::lt(C('b'), C('a')) && !tr::lt(C('a'), C('a')), "");
    static_assert(tr::to_char_type(tr::to_int_type(C('x'))) == C('x'), "");
    static_assert(tr::eq_int_type(tr::to_int_type(C('x')), tr::to_int_type(C('x'))), "");
    static_assert(!tr::eq_int_type(tr::to_int_type(C('x')), tr::eof()), "");
    static_assert(!tr::eq_int_type(tr::not_eof(tr::eof()), tr::eof()), "");
    static_assert(tr::not_eof(tr::to_int_type(C('x'))) == tr::to_int_type(C('x')), "");

    C a = C('a');
    tr::assign(a, C('z'));
    VX_CHECK(a == C('z'));
}

template <typename C>
static void test_ranges()
{
    using tr = str::char_traits<C>;
    const auto src = widen<C>("ab\0cd");

    VX_CHECK(tr::length(src.c_str()) == 2);

    C buf[8]{};
    VX_CHECK(tr::copy(buf, src.data(), 5) == buf);
    VX_CHECK(std::basic_string<C>(buf, 5) == src);
    VX_CHECK(buf[5] == C());

    VX_CHECK(tr::assign(buf, 3, C('q')) == buf);
    VX_CHECK(std::basic_string<C>(buf, 5) == widen<C>("qqqcd"));
    VX_CHECK(tr::assign(buf, 0, C('!')) == buf);
    VX_CHECK(buf[0] == C('q'));

    VX_CHECK(tr::compare(src.data(), src.data(), 5) == 0);
    VX_CHECK(tr::compare(src.data(), widen<C>("ab\0ce").data(), 5) < 0);
    VX_CHECK(tr::compare(widen<C>("ab\0ce").data(), src.data(), 5) > 0);
    VX_CHECK(tr::compare(src.data(), widen<C>("zz").data(), 0) == 0);

    VX_CHECK(tr::find(src.data(), 5, C('c')) == src.data() + 3);
    VX_CHECK(tr::find(src.data(), 5, C()) == src.data() + 2);
    VX_CHECK(tr::find(src.data(), 3, C('c')) == nullptr);
    VX_CHECK(tr::find(src.data(), 0, C('a')) == nullptr);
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
    using tr = str::char_traits<C>;

    for (const move_case& t : move_cases)
    {
        auto s = widen<C>("0123456789");
        std::basic_string<C> expected;
        for (const char* p = t.expected; *p; ++p)
        {
            expected.push_back(static_cast<C>(*p));
        }

        VX_CHECK(tr::move(&s[0] + t.to, s.data() + t.from, t.count) == &s[0] + t.to);
        VX_CHECK(s == expected);
    }
}

constexpr bool constexpr_move()
{
    char right[6] = "abcde";
    str::char_traits<char>::move(right + 1, right, 4);
    char left[6] = "abcde";
    str::char_traits<char>::move(left, left + 1, 4);
    return right[0] == 'a' && right[1] == 'a' && right[4] == 'd' && left[0] == 'b' && left[3] == 'e';
}

static_assert(constexpr_move(), "");
static_assert(str::char_traits<char>::length("abc") == 3, "");
static_assert(str::char_traits<char>::compare("abc", "abd", 3) < 0, "");

VX_TEST_CASE(char_traits_types)
{
    VX_TEST_FOR_ALL_CHARS(test_types);
}

VX_TEST_CASE(char_traits_ranges)
{
    VX_TEST_FOR_ALL_CHARS(test_ranges);
}

VX_TEST_CASE(char_traits_move)
{
    VX_TEST_FOR_ALL_CHARS(test_move);
}

// Empty ranges may be null (run under UBSan to catch a mem call getting one).
template <typename C>
static void test_empty_null_ranges()
{
    using tr = str::char_traits<C>;
    C buf[1] = { C('a') };
    C* const null = nullptr;

    VX_CHECK(tr::copy(buf, nullptr, 0) == buf);
    VX_CHECK(tr::copy(null, buf, 0) == nullptr);
    VX_CHECK(tr::move(buf, nullptr, 0) == buf);
    VX_CHECK(tr::move(null, buf, 0) == nullptr);
    VX_CHECK(tr::assign(null, 0, C('x')) == nullptr);
    VX_CHECK(tr::compare(nullptr, nullptr, 0) == 0);
    VX_CHECK(tr::find(nullptr, 0, C('a')) == nullptr);
    VX_CHECK(buf[0] == C('a'));
}

VX_TEST_CASE(char_traits_empty_null_ranges)
{
    VX_TEST_FOR_ALL_CHARS(test_empty_null_ranges);
}

VX_TEST_CASE(char_traits_high_bytes_are_unsigned)
{
    using tr = str::char_traits<char>;
    VX_CHECK(tr::lt('\x7f', '\x80'));
    VX_CHECK(tr::to_int_type('\xff') == 255);
    VX_CHECK(tr::compare("\x80", "\x7f", 1) > 0);
}

} // namespace test
} // namespace vx

int main()
{
    return VX_RUN_TESTS();
}
