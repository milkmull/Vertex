#include <string>
#include <vector>

#include "vertex/core/string/cstring_view.hpp"
#include "vertex/core/string/search.hpp"
#include "vertex/core/string/string_compare.hpp"
#include "vertex/core/string/string_modify.hpp"
#include "vertex/core/string/string_utils.hpp"

#include "vertex_test/core/string_algorithms/compare_test_cases.hpp"
#include "vertex_test/core/string_algorithms/replace_test_cases.hpp"
#include "vertex_test/core/string_algorithms/search_test_cases.hpp"
#include "vertex_test/core/string_algorithms/trim_test_cases.hpp"

// Table driven tests for the string algorithms. Every case runs for every
// character type, through each overload that can express it. The pointer and
// size forms are given unterminated buffers; the null-terminated forms are only
// used for arguments without embedded nulls.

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

// Runs one search function in each of its forms.
#define VX_CHECK_SEARCH(fn, expected) \
    do \
    { \
        VX_CHECK_CASE(str::fn(ea.data(), ea.size(), eb.data(), eb.size(), t.off) == (expected), i); \
        VX_CHECK_CASE(str::fn(va, vb, t.off) == (expected), i); \
        VX_CHECK_CASE(str::fn(a, b, t.off) == (expected), i); \
        VX_CHECK_CASE(va.fn(vb, t.off) == (expected), i); \
        VX_CHECK_CASE(va.fn(eb.data(), t.off, eb.size()) == (expected), i); \
        if (!t.value_arg.has_null()) \
        { \
            VX_CHECK_CASE(str::fn(va, b.c_str(), t.off) == (expected), i); \
            VX_CHECK_CASE(va.fn(b.c_str(), t.off) == (expected), i); \
            if (!t.text.has_null()) \
            { \
                VX_CHECK_CASE(str::fn(a.c_str(), b.c_str(), t.off) == (expected), i); \
            } \
        } \
        if (!t.text.has_null()) \
        { \
            VX_CHECK_CASE(str::fn(a.c_str(), vb, t.off) == (expected), i); \
        } \
        if (b.size() == 1) \
        { \
            if (!t.text.has_null()) \
            { \
                VX_CHECK_CASE(str::fn(a.c_str(), b[0], t.off) == (expected), i); \
            } \
            VX_CHECK_CASE(str::fn(a, b[0], t.off) == (expected), i); \
            VX_CHECK_CASE(str::fn(ea.data(), ea.size(), b[0], t.off) == (expected), i); \
            VX_CHECK_CASE(str::fn(va, b[0], t.off) == (expected), i); \
            VX_CHECK_CASE(va.fn(b[0], t.off) == (expected), i); \
        } \
    } while (0)

template <typename C>
static void test_find_cases()
{
    size_t i = 0;
    for (const find_case& row : find_cases)
    {
        const struct { lit text; lit value_arg; size_t off; } t{ row.text, row.value, row.off };
        VX_CASE_SETUP(C, row.text, row.value);
        VX_CHECK_SEARCH(find, row.find);
        VX_CHECK_SEARCH(rfind, row.rfind);
        ++i;
    }
}

template <typename C>
static void test_set_cases()
{
    size_t i = 0;
    for (const set_case& row : set_cases)
    {
        const struct { lit text; lit value_arg; size_t off; } t{ row.text, row.set, row.off };
        VX_CASE_SETUP(C, row.text, row.set);
        VX_CHECK_SEARCH(find_first_of, row.first_of);
        VX_CHECK_SEARCH(find_last_of, row.last_of);
        VX_CHECK_SEARCH(find_first_not_of, row.first_not_of);
        VX_CHECK_SEARCH(find_last_not_of, row.last_not_of);
        ++i;
    }
}

template <typename C>
static void test_count_cases()
{
    size_t i = 0;
    for (const count_case& t : count_cases)
    {
        VX_CASE_SETUP(C, t.text, t.value);

        VX_CHECK_CASE(str::count(ea.data(), ea.size(), eb.data(), eb.size()) == t.count, i);
        VX_CHECK_CASE(str::count(va, vb) == t.count, i);
        VX_CHECK_CASE(str::starts_with(ea.data(), ea.size(), eb.data(), eb.size()) == t.starts, i);
        VX_CHECK_CASE(str::starts_with(va, vb) == t.starts, i);
        VX_CHECK_CASE(str::ends_with(ea.data(), ea.size(), eb.data(), eb.size()) == t.ends, i);
        VX_CHECK_CASE(str::ends_with(va, vb) == t.ends, i);
        VX_CHECK_CASE(str::count(a, b) == t.count, i);
        VX_CHECK_CASE(str::starts_with(a, b) == t.starts, i);
        VX_CHECK_CASE(str::ends_with(a, b) == t.ends, i);

        if (!t.value.has_null())
        {
            VX_CHECK_CASE(str::count(va, b.c_str()) == t.count, i);
            VX_CHECK_CASE(str::starts_with(va, b.c_str()) == t.starts, i);
            VX_CHECK_CASE(str::ends_with(va, b.c_str()) == t.ends, i);
        }
        if (!t.text.has_null())
        {
            VX_CHECK_CASE(str::count(a.c_str(), vb) == t.count, i);
            VX_CHECK_CASE(str::starts_with(a.c_str(), vb) == t.starts, i);
            VX_CHECK_CASE(str::ends_with(a.c_str(), vb) == t.ends, i);
        }

        if (!t.text.has_null() && !t.value.has_null())
        {
            VX_CHECK_CASE(str::count(a.c_str(), b.c_str()) == t.count, i);
            VX_CHECK_CASE(str::starts_with(a.c_str(), b.c_str()) == t.starts, i);
            VX_CHECK_CASE(str::ends_with(a.c_str(), b.c_str()) == t.ends, i);
        }
        ++i;
    }
}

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

//=============================================================================
// long inputs: every match position across several lengths
//=============================================================================

template <typename C>
static void test_long_search()
{
    for (size_t size = 1; size <= 130; ++size)
    {
        for (size_t at = 0; at < size; ++at)
        {
            std::vector<C> text(size, C('a'));
            text[at] = C('b');
            const str::basic_string_view<C> v(text.data(), text.size());
            const C b = C('b');
            const C a = C('a');

            VX_CHECK(v.find(b) == at && v.rfind(b) == at);
            VX_CHECK(v.find_first_of(str::basic_string_view<C>(&b, 1)) == at);
            VX_CHECK(v.find_first_not_of(a) == at && v.find_last_not_of(a) == at);
            VX_CHECK(str::find(text.data(), size, &b, size_t(1)) == at);
            VX_CHECK(str::count(text.data(), size, &a, size_t(1)) == size - 1);

            std::vector<C> other(size, C('a'));
            VX_CHECK(str::compare(text.data(), size, other.data(), size) == 1);
            VX_CHECK(!str::equal(text.data(), size, other.data(), size));
        }
    }
}

#define VX_ALGORITHM_TEST(name) \
    VX_TEST_CASE(algorithm_##name) { VX_TEST_FOR_ALL_CHARS(test_##name); }

VX_ALGORITHM_TEST(compare_cases)
VX_ALGORITHM_TEST(find_cases)
VX_ALGORITHM_TEST(set_cases)
VX_ALGORITHM_TEST(count_cases)
VX_ALGORITHM_TEST(space_cases)
VX_ALGORITHM_TEST(strip_cases)
VX_ALGORITHM_TEST(affix_cases)
VX_ALGORITHM_TEST(replace_cases)
VX_ALGORITHM_TEST(long_search)

} // namespace test
} // namespace vx

int main()
{
    return VX_RUN_TESTS();
}
