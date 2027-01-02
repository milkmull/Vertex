#include <string>
#include <string_view>
#include <vector>

#include "vertex/core/string/cstring_view.hpp"
#include "vertex/core/string/string_compare.hpp"
#include "vertex/core/string/string_modify.hpp"
#include "vertex/core/string/string_utils.hpp"
#include "vertex_test/core/string/cases/compare.hpp"
#include "vertex_test/core/string/cases/replace.hpp"
#include "vertex_test/core/string/cases/trim.hpp"

// string_compare.hpp, string_modify.hpp and string_utils.hpp. The table driven
// cases run for every character type, through each overload that can express
// them. The pointer and size forms are given unterminated buffers.

namespace vx {
namespace test {

#define VX_CASE_SETUP(C, first, second) \
    const auto a = (first).template as<C>(); \
    const auto b = (second).template as<C>(); \
    const auto ea = exact(a); \
    const auto eb = exact(b); \
    const str::basic_string_view<C> va(ea.data(), ea.size()); \
    const str::basic_string_view<C> vb(eb.data(), eb.size())

static int sign(const int v)
{
    return (v > 0) - (v < 0);
}


//=============================================================================
// compare
//=============================================================================

static_assert(str::equal("abc", "abc") && !str::equal("abc", "abd"), "");
static_assert(str::case_compare("aBc", "AbC") == 0, "");
static_assert(str::case_compare("abc", "abcd") == -1 && str::case_compare("ABCD123", "abc") == 1, "");

template <typename C>
static void test_compare_cases()
{
    size_t i = 0;
    for (const compare_case& t : compare_cases)
    {
        VX_CASE_SETUP(C, t.a, t.b);

        // both argument orders
        VX_CHECK_CASE(str::compare(ea.data(), ea.size(), eb.data(), eb.size()) == t.ordered, i);
        VX_CHECK_CASE(str::compare(eb.data(), eb.size(), ea.data(), ea.size()) == -t.ordered, i);
        VX_CHECK_CASE(str::compare(va, vb) == t.ordered, i);
        VX_CHECK_CASE(str::compare(a, b) == t.ordered, i);
        VX_CHECK_CASE(sign(va.compare(vb)) == t.ordered, i);

        VX_CHECK_CASE(str::equal(ea.data(), ea.size(), eb.data(), eb.size()) == (t.ordered == 0), i);
        VX_CHECK_CASE(str::equal(va, vb) == (t.ordered == 0), i);
        VX_CHECK_CASE((va == vb) == (t.ordered == 0), i);
        VX_CHECK_CASE((va < vb) == (t.ordered < 0), i);
        VX_CHECK_CASE((va > vb) == (t.ordered > 0), i);
        VX_CHECK_CASE((va != vb) == (t.ordered != 0), i);
        VX_CHECK_CASE((va <= vb) == (t.ordered <= 0), i);
        VX_CHECK_CASE((va >= vb) == (t.ordered >= 0), i);
        VX_CHECK_CASE(str::equal(a, b) == (t.ordered == 0), i);
        VX_CHECK_CASE(str::case_compare(a, b) == t.folded, i);

        // a string on one side and a null terminated pointer on the other
        if (!t.b.has_null())
        {
            VX_CHECK_CASE(str::compare(va, b.c_str()) == t.ordered, i);
            VX_CHECK_CASE(str::equal(va, b.c_str()) == (t.ordered == 0), i);
            VX_CHECK_CASE(str::case_compare(va, b.c_str()) == t.folded, i);
            VX_CHECK_CASE((va < b.c_str()) == (t.ordered < 0), i);
        }
        if (!t.a.has_null())
        {
            VX_CHECK_CASE(str::compare(a.c_str(), vb) == t.ordered, i);
            VX_CHECK_CASE(str::equal(a.c_str(), vb) == (t.ordered == 0), i);
            VX_CHECK_CASE(str::case_compare(a.c_str(), vb) == t.folded, i);
            VX_CHECK_CASE((a.c_str() < vb) == (t.ordered < 0), i);
        }

        VX_CHECK_CASE(str::case_compare(ea.data(), ea.size(), eb.data(), eb.size()) == t.folded, i);
        VX_CHECK_CASE(str::case_compare(eb.data(), eb.size(), ea.data(), ea.size()) == -t.folded, i);
        VX_CHECK_CASE(str::case_compare(va, vb) == t.folded, i);

        if (!t.a.has_null() && !t.b.has_null())
        {
            VX_CHECK_CASE(sign(str::compare(a.c_str(), b.c_str())) == t.ordered, i);
            VX_CHECK_CASE(str::equal(a.c_str(), b.c_str()) == (t.ordered == 0), i);
            VX_CHECK_CASE(str::case_compare(a.c_str(), b.c_str()) == t.folded, i);
        }
        ++i;
    }
}

// Pointers with sizes, where nulls are ordinary characters. Returns the number of the first
// check that fails, so that it can also run when compiling.
#define VX_COMPARE_CHECK(number, cond) \
    do \
    { \
        if (!(cond)) \
        { \
            return number; \
        } \
    } while (0)

template <typename C>
constexpr int ranged_compare()
{
    const C a[3] = { static_cast<C>('a'), C{}, static_cast<C>('b') };
    const C b[3] = { static_cast<C>('a'), C{}, static_cast<C>('c') };

    VX_COMPARE_CHECK(1, str::compare(a, 3, a, 3) == 0);
    VX_COMPARE_CHECK(2, str::compare(a, 3, b, 3) == -1); // differs after a null
    VX_COMPARE_CHECK(3, str::compare(b, 3, a, 3) == 1);
    VX_COMPARE_CHECK(4, str::compare(a, 2, b, 2) == 0);
    VX_COMPARE_CHECK(5, str::compare(a, 2, a, 3) == -1); // a prefix sorts first
    VX_COMPARE_CHECK(6, str::compare(a, 3, a, 2) == 1);
    VX_COMPARE_CHECK(7, str::compare(a, 0, b, 0) == 0);

    const C hi[1] = { static_cast<C>(0xE9) };
    VX_COMPARE_CHECK(8, str::compare(hi, 1, a, 1) == 1); // char orders as unsigned
    return 0;
}

template <typename C>
static void test_ranged_compare()
{
    static_assert(ranged_compare<C>() == 0, "");
    VX_CHECK(ranged_compare<C>() == 0);
}

VX_TEST_CASE(compare_ranged) { VX_TEST_FOR_ALL_CHARS(test_ranged_compare); }

//=============================================================================
// trim and replace tables
//=============================================================================

template <typename C>
static void test_space_cases()
{
    size_t i = 0;
    for (const space_case& t : space_cases)
    {
        const auto a = t.text.template as<C>();
        const auto ea = exact(a);
        const str::basic_string_view<C> va(ea.data(), ea.size());

        const auto check = [&](const auto& result, const lit& expected)
        {
            const auto e = expected.template as<C>();
            return result.size() == e.size() && std::basic_string<C>(result.data(), result.size()) == e;
        };

        VX_CHECK_CASE(check(str::strip(ea.data(), ea.size()), t.strip), i);
        VX_CHECK_CASE(check(str::lstrip(ea.data(), ea.size()), t.lstrip), i);
        VX_CHECK_CASE(check(str::rstrip(ea.data(), ea.size()), t.rstrip), i);
        VX_CHECK_CASE(check(str::strip(va), t.strip), i);
        VX_CHECK_CASE(check(str::strip(a), t.strip), i);
        VX_CHECK_CASE(check(str::lstrip(a), t.lstrip), i);
        VX_CHECK_CASE(check(str::rstrip(a), t.rstrip), i);
        VX_CHECK_CASE(check(str::lstrip(va), t.lstrip), i);
        VX_CHECK_CASE(check(str::rstrip(va), t.rstrip), i);

        if (!t.text.has_null())
        {
            VX_CHECK_CASE(check(str::strip(a.c_str()), t.strip), i);
            VX_CHECK_CASE(check(str::lstrip(a.c_str()), t.lstrip), i);
            VX_CHECK_CASE(check(str::rstrip(a.c_str()), t.rstrip), i);
        }
        ++i;
    }
}

// Checks a two argument trim function, returning text, in each of its forms.
#define VX_CHECK_TRIM_FORMS(fn, expected) \
    do \
    { \
        const auto e = (expected).template as<C>(); \
        const auto same = [&e](const auto& r) \
        { \
            return std::basic_string<C>(r.data(), r.size()) == e; \
        }; \
        VX_CHECK_CASE(same(str::fn(ea.data(), ea.size(), eb.data(), eb.size())), i); \
        VX_CHECK_CASE(same(str::fn(va, vb)), i); \
        VX_CHECK_CASE(same(str::fn(a, b)), i); \
        if (!t.text.has_null()) \
        { \
            VX_CHECK_CASE(same(str::fn(a.c_str(), vb)), i); \
        } \
        if (!value.has_null()) \
        { \
            VX_CHECK_CASE(same(str::fn(va, b.c_str())), i); \
            if (!t.text.has_null()) \
            { \
                VX_CHECK_CASE(same(str::fn(a.c_str(), b.c_str())), i); \
            } \
        } \
    } while (0)

template <typename C>
static void test_strip_cases()
{
    size_t i = 0;
    for (const strip_case& t : strip_cases)
    {
        const lit value = t.set;
        VX_CASE_SETUP(C, t.text, value);
        VX_CHECK_TRIM_FORMS(strip, t.strip);
        VX_CHECK_TRIM_FORMS(lstrip, t.lstrip);
        VX_CHECK_TRIM_FORMS(rstrip, t.rstrip);
        ++i;
    }
}

template <typename C>
static void test_affix_cases()
{
    size_t i = 0;
    for (const affix_case& t : affix_cases)
    {
        const lit value = t.affix;
        VX_CASE_SETUP(C, t.text, value);
        VX_CHECK_TRIM_FORMS(trim_prefix, t.without_prefix);
        VX_CHECK_TRIM_FORMS(trim_suffix, t.without_suffix);
        ++i;
    }
}

template <typename C>
static void test_replace_cases()
{
    size_t i = 0;
    for (const replace_case& t : replace_cases)
    {
        const auto text = t.text.template as<C>();
        const auto from = t.from.template as<C>();
        const auto to = t.to.template as<C>();
        const auto expected = t.expected.template as<C>();

        auto s = text;
        VX_CHECK_CASE(str::replace(s, from, to) == err::none && s == expected, i);

        if (!t.from.has_null() && !t.to.has_null())
        {
            s = text;
            VX_CHECK_CASE(str::replace(s, from.c_str(), to.c_str()) == err::none && s == expected, i);
        }

        // replacing with nothing is remove, except that an empty value is a no-op
        if (to.empty())
        {
            s = text;
            VX_CHECK_CASE(str::remove(s, from) == err::none && s == expected, i);
        }
        ++i;
    }
}

#define VX_ALGORITHM_TEST(name) \
    VX_TEST_CASE(algorithm_##name) { VX_TEST_FOR_ALL_CHARS(test_##name); }

VX_ALGORITHM_TEST(compare_cases)
VX_ALGORITHM_TEST(space_cases)
VX_ALGORITHM_TEST(strip_cases)
VX_ALGORITHM_TEST(affix_cases)
VX_ALGORITHM_TEST(replace_cases)

//=============================================================================
// modify
//=============================================================================

template <typename S, typename V, typename = void>
struct can_remove : traits::false_type
{};

template <typename S, typename V>
struct can_remove<S, V, traits::void_t<decltype(str::remove(traits::declval<S&>(), traits::declval<V>()))>> : traits::true_type
{};

static_assert(can_remove<std::string, char>::value, "");
static_assert(can_remove<std::string, const char*>::value, "");
static_assert(can_remove<std::string, std::string>::value, "");
static_assert(can_remove<std::string, std::string_view>::value, "");
static_assert(!can_remove<std::string, int>::value, "");
static_assert(!can_remove<std::string, char16_t>::value, "");
static_assert(!can_remove<std::string, const char16_t*>::value, "");
static_assert(!can_remove<std::string, std::nullptr_t>::value, "");
static_assert(!can_remove<int, char>::value, "");

template <typename C>
static void test_remove_char()
{
    using model = std::basic_string<C>;
    const auto source = widen<C>("banana");
    const auto expected = widen<C>("bnn");

    model s = source;
    VX_CHECK(str::remove(s, C('a')) == err::none && s == expected);
    VX_CHECK(str::remove(s, C('z')) == err::none && s == expected);


    s = widen<C>("aaaa");
    VX_CHECK(str::remove(s, C('a')) == err::none && s.empty());
    VX_CHECK(str::remove(s, C('a')) == err::none && s.empty());

    s = widen<C>("\0a\0");
    VX_CHECK(str::remove(s, C()) == err::none && s == widen<C>("a"));
}

VX_TEST_CASE(modify_remove_char) { VX_TEST_FOR_ALL_CHARS(test_remove_char); }

VX_TEST_CASE(modify_arguments_may_be_the_string_itself)
{
    std::string s = "abab";
    VX_CHECK(str::replace(s, "a", s) == err::none && s == "ababbababb");
    VX_CHECK(str::remove(s, s) == err::none && s.empty());
}

VX_TEST_CASE(modify_removing_nothing_changes_nothing)
{
    std::string s = "abc";
    const char* const data = s.data();
    VX_CHECK(str::remove(s, "") == err::none && s == "abc" && s.data() == data);

    std::string empty;
    VX_CHECK(str::remove(empty, 'a') == err::none && empty.empty());
    VX_CHECK(str::remove(empty, "a") == err::none && empty.empty());
}

VX_TEST_CASE(modify_string_view_arguments)
{
    std::string s = "hello";
    VX_CHECK(str::replace(s, std::string_view("l"), "L") == err::none && s == "heLLo");
    VX_CHECK(str::remove(s, std::string_view("L")) == err::none && s == "heo");
}

VX_TEST_CASE(modify_allocation_failures)
{
    // a failed replace must leave the string untouched
    small_string s;
    VX_CHECK(str::try_resize(s, 4) == err::none);
    str::fill_n(s.data(), 4, 'a');

    VX_CHECK(str::replace(s, "a", "bb") == err::out_of_memory);
    VX_CHECK(str::equal(str::basic_string_view<char>(s.data(), s.size()), "aaaa"));
    VX_CHECK(str::replace(s, "a", "b") == err::none);
    VX_CHECK(str::equal(str::basic_string_view<char>(s.data(), s.size()), "bbbb"));
}

//=============================================================================
// predicates and case conversion
//=============================================================================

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

VX_TEST_CASE(utils_views_point_into_the_source)
{
    const std::string s = "  abc  ";
    VX_CHECK(str::strip(s).data() == s.data() + 2);
    VX_CHECK(str::lstrip(s).data() == s.data() + 2);
    VX_CHECK(str::rstrip(s).data() == s.data());
    VX_CHECK(str::trim_prefix(s, "  ").data() == s.data() + 2);
    VX_CHECK(str::trim_suffix(s, "  ").data() == s.data());
}

} // namespace test
} // namespace vx

int main()
{
    return VX_RUN_TESTS();
}
