#include <string>
#include <string_view>
#include <vector>

#include "vertex/core/string/cstring_view.hpp"
#include "vertex/core/string/search.hpp"
#include "vertex_test/core/string/cases/search.hpp"

// search.hpp. The table driven cases run for every character type, through each
// overload that can express them.

namespace vx {
namespace test {

static_assert(str::find("hello", "ll") == 2 && str::rfind("hello", 'l') == 3, "");
static_assert(str::find("abc", "z") == str::npos, "");
static_assert(str::count("aaaaaa", "aaa") == 2, "");
static_assert(str::count("hello", "") == 0, "");
static_assert(str::starts_with("hello", "he") && str::ends_with("hello", "lo"), "");

#define VX_CASE_SETUP(C, first, second) \
    const auto a = (first).template as<C>(); \
    const auto b = (second).template as<C>(); \
    const auto ea = exact(a); \
    const auto eb = exact(b); \
    const str::basic_string_view<C> va(ea.data(), ea.size()); \
    const str::basic_string_view<C> vb(eb.data(), eb.size())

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


//=============================================================================
// tests
//=============================================================================

VX_TEST_CASE(search_std_types_and_custom_traits)
{
    const std::string s = "abcabc";
    const std::string_view sv = "bc";
    VX_CHECK(str::find(s, sv) == 1);
    VX_CHECK(str::count(s, sv) == 2);

    const str::basic_string_view<char, nocase_traits> v("HeLLo");
    VX_CHECK(str::find(v, "LO") == 3 && str::rfind(v, 'l') == 3);
    VX_CHECK(str::starts_with(v, "hE") && str::ends_with(v, "LO"));
    VX_CHECK(str::count(v, "l") == 2);
}

#define VX_ALGORITHM_TEST(name) \
    VX_TEST_CASE(algorithm_##name) { VX_TEST_FOR_ALL_CHARS(test_##name); }

VX_ALGORITHM_TEST(find_cases)
VX_ALGORITHM_TEST(set_cases)
VX_ALGORITHM_TEST(count_cases)
VX_ALGORITHM_TEST(long_search)

} // namespace test
} // namespace vx

int main()
{
    return VX_RUN_TESTS();
}
