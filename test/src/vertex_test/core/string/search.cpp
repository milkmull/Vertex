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

VX_TEST_CASE(search_std_types)
{
    const std::string s = "abcabc";
    const std::string_view sv = "bc";
    VX_CHECK(str::find(s, sv) == 1);
    VX_CHECK(str::count(s, sv) == 2);
}

#define VX_ALGORITHM_TEST(name) \
    VX_TEST_CASE(algorithm_##name) { VX_TEST_FOR_ALL_CHARS(test_##name); }

VX_ALGORITHM_TEST(find_cases)
VX_ALGORITHM_TEST(set_cases)
VX_ALGORITHM_TEST(count_cases)
VX_ALGORITHM_TEST(long_search)

} // namespace test
} // namespace vx

// Random texts and sets, compared with std. The characters are close to 0, 128, 256 and
// 0x6100, where a lookup that only uses the low byte would find the wrong ones.
template <typename C>
bool sets_match_std()
{
    using view = std::basic_string_view<C>;
    const unsigned bases[] = { 0, 126, 254, 0x60FE };
    unsigned r = 12345;
    const auto next = [&](unsigned range)
    {
        r = r * 1103515245u + 12345u;
        return (r >> 16) % range;
    };

    for (int round = 0; round < 4000; ++round)
    {
        C text[40] = {};
        C set[6] = {};
        const size_t n = next(41);
        const size_t m = next(7);
        for (C& c : text)
        {
            c = static_cast<C>(bases[next(4)] + next(4));
        }
        for (C& c : set)
        {
            c = static_cast<C>(bases[next(4)] + next(4));
        }

        const view t(text, n);
        const view s(set, m);
        const size_t off = next(4) == 0 ? vx::str::npos : next(45);

        if (vx::str::find_first_of(text, n, set, m, off) != t.find_first_of(s, off) ||
            vx::str::find_last_of(text, n, set, m, off) != t.find_last_of(s, off) ||
            vx::str::find_first_not_of(text, n, set, m, off) != t.find_first_not_of(s, off) ||
            vx::str::find_last_not_of(text, n, set, m, off) != t.find_last_not_of(s, off))
        {
            return false;
        }
    }

    return true;
}

VX_TEST_CASE(search_sets_match_std)
{
    VX_CHECK(sets_match_std<char>());
    VX_CHECK(sets_match_std<wchar_t>());
    VX_CHECK(sets_match_std<char16_t>());
    VX_CHECK(sets_match_std<char32_t>());
}

int main()
{
    return VX_RUN_TESTS();
}
