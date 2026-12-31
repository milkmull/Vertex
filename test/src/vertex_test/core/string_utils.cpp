#include <string>
#include <string_view>
#include <vector>

#include "vertex/core/string/cstring_view.hpp"
#include "vertex/core/string/string_utils.hpp"
#include "vertex_test/core/string_test_common.hpp"

// string_utils.hpp: whole-string predicates, case conversion and trimming.

namespace vx {
namespace test {

// Checks the (ptr), (ptr, size) and (string) forms of a predicate.
#define VX_CHECK_PRED(fn, text, expected) \
    do \
    { \
        const auto t = widen<C>(text); \
        VX_CHECK(str::fn(t.c_str()) == (expected)); \
        VX_CHECK(str::fn(t.data(), t.size()) == (expected)); \
        VX_CHECK(str::fn(t) == (expected)); \
    } while (0)

template <typename C>
static void test_predicates()
{
    VX_CHECK_PRED(is_alpha, "abcDEF", true);
    VX_CHECK_PRED(is_alpha, "abc123", false);
    VX_CHECK_PRED(is_alpha, "", false);

    VX_CHECK_PRED(is_numeric, "12345", true);
    VX_CHECK_PRED(is_numeric, "123a45", false);
    VX_CHECK_PRED(is_numeric, "12.45", false);
    VX_CHECK_PRED(is_numeric, "", false);

    VX_CHECK_PRED(is_alnum, "abc123", true);
    VX_CHECK_PRED(is_alnum, "abc 123", false);
    VX_CHECK_PRED(is_alnum, "@", false);
    VX_CHECK_PRED(is_alnum, "", false);

    VX_CHECK_PRED(is_space, " \t\n\v\f\r", true);
    VX_CHECK_PRED(is_space, " space", false);
    VX_CHECK_PRED(is_space, "", false);

    VX_CHECK_PRED(is_ascii, "abc123\x7f", true);
    VX_CHECK_PRED(is_ascii, "abc\x80", false);
    VX_CHECK_PRED(is_ascii, "", false);

    // sized forms look past nulls and stop at size
    const auto mixed = widen<C>("ab\0 1");
    VX_CHECK(!str::is_alpha(mixed.data(), mixed.size()));
    VX_CHECK(str::is_alpha(mixed.data(), 2));
}

// A string satisfies a predicate only if it is non-empty and every character does.
#define VX_CHECK_SAME_AS_CHAR(fn) \
    do \
    { \
        for (uint32_t i = 0; i < 256; ++i) \
        { \
            const C text[2] = { static_cast<C>(i), C() }; \
            VX_CHECK(str::fn(text, 1) == str::fn(text[0])); \
        } \
    } while (0)

template <typename C>
static void test_character_classes()
{
    VX_CHECK_PRED(is_blank, " \t \t", true);
    VX_CHECK_PRED(is_blank, " \n", false);
    VX_CHECK_PRED(is_blank, "", false);

    VX_CHECK_PRED(is_ctrl, "\t\n\x1f\x7f", true);
    VX_CHECK_PRED(is_ctrl, "\n ", false);
    VX_CHECK_PRED(is_ctrl, "", false);

    VX_CHECK_PRED(is_print, "a B~ 1!", true);
    VX_CHECK_PRED(is_print, "a\tb", false);
    VX_CHECK_PRED(is_print, "", false);

    VX_CHECK_PRED(is_graph, "aB1!~", true);
    VX_CHECK_PRED(is_graph, "a b", false);
    VX_CHECK_PRED(is_graph, "", false);

    VX_CHECK_PRED(is_punct, "!@#.,~_", true);
    VX_CHECK_PRED(is_punct, "!a", false);
    VX_CHECK_PRED(is_punct, "! ", false);
    VX_CHECK_PRED(is_punct, "", false);

    VX_CHECK_SAME_AS_CHAR(is_alpha);
    VX_CHECK_SAME_AS_CHAR(is_alnum);
    VX_CHECK_SAME_AS_CHAR(is_space);
    VX_CHECK_SAME_AS_CHAR(is_ascii);
    VX_CHECK_SAME_AS_CHAR(is_blank);
    VX_CHECK_SAME_AS_CHAR(is_ctrl);
    VX_CHECK_SAME_AS_CHAR(is_print);
    VX_CHECK_SAME_AS_CHAR(is_graph);
    VX_CHECK_SAME_AS_CHAR(is_punct);

    // the sized form keeps going past a null
    const auto text = widen<C>("!!\0a");
    VX_CHECK(str::is_punct(text.data(), 2) && !str::is_punct(text.data(), text.size()));
}

template <typename C>
static void test_is_hex()
{
    const auto check = [](const std::basic_string<C>& t, const bool prefix, const bool expected)
    {
        return str::is_hex(t.c_str(), prefix) == expected &&
               str::is_hex(t.data(), t.size(), prefix) == expected &&
               str::is_hex(t, prefix) == expected;
    };

    VX_CHECK(check(widen<C>("123abcDEF"), false, true));
    VX_CHECK(check(widen<C>("0x123abc"), true, true));
    VX_CHECK(check(widen<C>("0X1F"), true, true));
    VX_CHECK(check(widen<C>("0x123abc"), false, false));
    VX_CHECK(check(widen<C>("123xyz"), false, false));
    VX_CHECK(check(widen<C>("0x"), true, false));
    VX_CHECK(check(widen<C>("0"), true, true));
    VX_CHECK(check(widen<C>(""), true, false));
    VX_CHECK(check(widen<C>(""), false, false));
}

template <typename C>
static void test_case_conversion()
{
    const auto source = widen<C>("hELLO, wORLD 4you!");
    const auto lower = widen<C>("hello, world 4you!");
    const auto upper = widen<C>("HELLO, WORLD 4YOU!");
    const auto title = widen<C>("Hello, World 4You!");

    auto s = source;
    str::to_lower(s);
    VX_CHECK(s == lower);
    str::to_upper(s);
    VX_CHECK(s == upper);
    str::to_title(s);
    VX_CHECK(s == title);

    s = source;
    str::to_lower(&s[0]);
    VX_CHECK(s == lower);
    str::to_upper(&s[0]);
    VX_CHECK(s == upper);
    str::to_title(&s[0]);
    VX_CHECK(s == title);

    // sized forms leave the rest alone
    s = widen<C>("abCD");
    str::to_upper(&s[0], 1);
    VX_CHECK(s == widen<C>("AbCD"));
    str::to_lower(&s[0] + 2, 1);
    VX_CHECK(s == widen<C>("AbcD"));
    str::to_title(&s[0], 0);
    VX_CHECK(s == widen<C>("AbcD"));

    s = widen<C>("!!!!!hello&& &there!z");
    str::to_title(s);
    VX_CHECK(s == widen<C>("!!!!!Hello&& &There!Z"));

    s.clear();
    str::to_lower(s);
    str::to_upper(s);
    str::to_title(s);
    VX_CHECK(s.empty());
}

// Checks every argument form of a trim function against the expected text.
#define VX_CHECK_TRIM_SPACE(fn, text, expected) \
    do \
    { \
        const auto t = widen<C>(text); \
        const auto e = widen<C>(expected); \
        VX_CHECK(str::equal(str::fn(t.c_str()), e.c_str())); \
        VX_CHECK(str::equal(str::fn(t.data(), t.size()), e.c_str())); \
        VX_CHECK(str::equal(str::fn(t), e.c_str())); \
    } while (0)

#define VX_CHECK_TRIM(fn, text, value, expected) \
    do \
    { \
        const auto t = widen<C>(text); \
        const auto v = widen<C>(value); \
        const auto e = widen<C>(expected); \
        const str::basic_string_view<C> tv(t.data(), t.size()); \
        const str::basic_string_view<C> vv(v.data(), v.size()); \
        VX_CHECK(str::equal(str::fn(t.c_str(), v.c_str()), e.c_str())); \
        VX_CHECK(str::equal(str::fn(t.data(), t.size(), v.data(), v.size()), e.c_str())); \
        VX_CHECK(str::equal(str::fn(t, v), e.c_str())); \
        VX_CHECK(str::equal(str::fn(tv, vv), e.c_str())); \
        VX_CHECK(str::equal(str::fn(tv, v.c_str()), e.c_str())); \
        VX_CHECK(str::equal(str::fn(t.c_str(), vv), e.c_str())); \
    } while (0)

template <typename C>
static void test_strip_space()
{
    VX_CHECK_TRIM_SPACE(strip, "  \t \n hello \n ", "hello");
    VX_CHECK_TRIM_SPACE(lstrip, "  hello  ", "hello  ");
    VX_CHECK_TRIM_SPACE(rstrip, "  hello  ", "  hello");
    VX_CHECK_TRIM_SPACE(strip, "a b", "a b");
    VX_CHECK_TRIM_SPACE(strip, "\t\n\v\f\r", "");
    VX_CHECK_TRIM_SPACE(lstrip, "\t\n\v\f\r", "");
    VX_CHECK_TRIM_SPACE(rstrip, "\t\n\v\f\r", "");
    VX_CHECK_TRIM_SPACE(strip, "", "");
}

template <typename C>
static void test_strip_set()
{
    VX_CHECK_TRIM(strip, "xxhelloxx", "x", "hello");
    VX_CHECK_TRIM(lstrip, "xxhelloxx", "x", "helloxx");
    VX_CHECK_TRIM(rstrip, "xxhelloxx", "x", "xxhello");
    VX_CHECK_TRIM(strip, "aabbbbaa", "ab", "");
    VX_CHECK_TRIM(lstrip, "aabbbbaa", "ab", "");
    VX_CHECK_TRIM(rstrip, "aabbbbaa", "ab", "");
    VX_CHECK_TRIM(strip, "", "ab", "");
    VX_CHECK_TRIM(strip, "ab", "", "ab");
    VX_CHECK_TRIM(strip, "  x  ", "x", "  x  ");
}

template <typename C>
static void test_trim_prefix_suffix()
{
    VX_CHECK_TRIM(trim_prefix, "hello world", "hello", " world");
    VX_CHECK_TRIM(trim_prefix, "abc123abc", "abc", "123abc");
    VX_CHECK_TRIM(trim_prefix, "abcabc", "abc", "abc"); // only once
    VX_CHECK_TRIM(trim_prefix, "test", "hello", "test");
    VX_CHECK_TRIM(trim_prefix, "", "hello", "");
    VX_CHECK_TRIM(trim_prefix, "hello", "", "hello");
    VX_CHECK_TRIM(trim_prefix, "", "", "");

    VX_CHECK_TRIM(trim_suffix, "hello world", "world", "hello ");
    VX_CHECK_TRIM(trim_suffix, "abc123abc", "abc", "abc123");
    VX_CHECK_TRIM(trim_suffix, "abcabc", "abc", "abc"); // only once
    VX_CHECK_TRIM(trim_suffix, "test", "hello", "test");
    VX_CHECK_TRIM(trim_suffix, "", "hello", "");
    VX_CHECK_TRIM(trim_suffix, "hello", "", "hello");
    VX_CHECK_TRIM(trim_suffix, "", "", "");
}

// std::vector<char> is not string-like, so it must not be accepted as one.
template <typename S, typename = void>
struct can_strip : traits::false_type
{};

template <typename S>
struct can_strip<S, traits::void_t<decltype(str::strip(traits::declval<const S&>()))>> : traits::true_type
{};

static_assert(can_strip<std::string>::value, "");
static_assert(can_strip<std::string_view>::value, "");
static_assert(!can_strip<std::vector<char>>::value, "");
static_assert(!can_strip<int>::value, "");

static_assert(str::is_alpha("abc") && !str::is_alpha(""), "");
static_assert(str::is_hex("0x1F", true) && !str::is_hex("0x1F", false), "");
static_assert(str::strip("  a b  ") == "a b", "");
static_assert(str::trim_prefix("foobar", "foo") == "bar", "");
static_assert(str::trim_suffix("foobar", "bar") == "foo", "");

VX_TEST_CASE(utils_predicates) { VX_TEST_FOR_ALL_CHARS(test_predicates); }
VX_TEST_CASE(utils_character_classes) { VX_TEST_FOR_ALL_CHARS(test_character_classes); }
VX_TEST_CASE(utils_is_hex) { VX_TEST_FOR_ALL_CHARS(test_is_hex); }
VX_TEST_CASE(utils_case_conversion) { VX_TEST_FOR_ALL_CHARS(test_case_conversion); }
VX_TEST_CASE(utils_strip_space) { VX_TEST_FOR_ALL_CHARS(test_strip_space); }
VX_TEST_CASE(utils_strip_set) { VX_TEST_FOR_ALL_CHARS(test_strip_set); }
VX_TEST_CASE(utils_trim_prefix_suffix) { VX_TEST_FOR_ALL_CHARS(test_trim_prefix_suffix); }

VX_TEST_CASE(utils_views_point_into_the_source)
{
    const std::string s = "  abc  ";
    VX_CHECK(str::strip(s).data() == s.data() + 2);
    VX_CHECK(str::lstrip(s).data() == s.data() + 2);
    VX_CHECK(str::rstrip(s).data() == s.data());
    VX_CHECK(str::trim_prefix(s, "  ").data() == s.data() + 2);
    VX_CHECK(str::trim_suffix(s, "  ").data() == s.data());

    const str::basic_string_view<char, nocase_traits> v("XxAxX");
    VX_CHECK(str::equal(str::strip(v, "x"), "a"));
    VX_CHECK(str::equal(str::trim_prefix(v, "xx"), "axx"));
}

} // namespace test
} // namespace vx

int main()
{
    return VX_RUN_TESTS();
}
