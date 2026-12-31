#include <string>
#include <utility>

#include "vertex/core/string/cstring_view.hpp"
#include "vertex_test/core/string_test_common.hpp"

namespace vx {
namespace test {

template <typename C>
static void test_construct_and_access()
{
    using view = str::basic_string_view<C>;
    const auto abc = widen<C>("abc");

    const view empty;
    VX_CHECK(empty.empty() && empty.size() == 0 && empty.data() == nullptr);
    VX_CHECK(empty.begin() == empty.end());

    const view v(abc.c_str());
    VX_CHECK(v.data() == abc.data() && v.size() == 3 && v.length() == 3);
    VX_CHECK(v.data_size() == 3 * sizeof(C));
    VX_CHECK(!v.empty() && !v.full());
    VX_CHECK(v.front() == C('a') && v.back() == C('c') && v[1] == C('b'));

    const auto nulls = widen<C>("a\0b");
    VX_CHECK(view(nulls.data(), 3).size() == 3);
    VX_CHECK(view(nulls.data()).size() == 1);
    VX_CHECK(view(nullptr, 0).empty());

    view copy(v);
    VX_CHECK(copy.data() == v.data() && copy.size() == 3);
    copy = empty;
    VX_CHECK(copy.empty());

    VX_CHECK(v.at(0).has_value() && v.at(0).value() == C('a'));
    VX_CHECK(v.at(3).error() == err::out_of_range);
    VX_CHECK(v.at(view::npos).error() == err::out_of_range);
    VX_CHECK(empty.at(0).error() == err::out_of_range);
}

template <typename C>
static void test_iterators()
{
    const auto abc = widen<C>("abc");
    str::basic_string_view<C> v(abc.c_str());
    const str::basic_string_view<C> cv = v;

    std::basic_string<C> forward, backward;
    for (const C c : cv)
    {
        forward.push_back(c);
    }
    for (auto it = cv.rbegin(); it != cv.rend(); ++it)
    {
        backward.push_back(*it);
    }
    VX_CHECK(forward == abc);
    VX_CHECK(backward == widen<C>("cba"));

    VX_CHECK(*v.begin() == C('a') && *--v.end() == C('c'));
    VX_CHECK(*cv.cbegin() == C('a') && *--cv.cend() == C('c'));
    VX_CHECK(*v.rbegin() == C('c') && *--v.rend() == C('a'));
    VX_CHECK(*cv.crbegin() == C('c') && *--cv.crend() == C('a'));
    VX_CHECK(v.end() - v.begin() == 3);
}

template <typename C>
static void test_modifiers()
{
    using view = str::basic_string_view<C>;
    const auto text = widen<C>("abcde");
    const auto other = widen<C>("xy");

    view v(text.c_str());
    v.remove_prefix(1);
    VX_CHECK(v == view(text.data() + 1, 4));
    v.remove_suffix(2);
    VX_CHECK(v == view(text.data() + 1, 2));
    v.remove_prefix(2);
    VX_CHECK(v.empty());

    view a(text.c_str()), b(other.c_str());
    a.swap(b);
    VX_CHECK(a.data() == other.data() && a.size() == 2);
    VX_CHECK(b.data() == text.data() && b.size() == 5);

    view s;
    s.assign(b);
    VX_CHECK(s == b);
    s.assign(b, 1, 2);
    VX_CHECK(s == view(text.data() + 1, 2));
    s.assign(other.c_str());
    VX_CHECK(s == a);
    s.assign(text.data(), 3);
    VX_CHECK(s == view(text.data(), 3));

    // compatible string types
    s.assign(text);
    VX_CHECK(s.data() == text.data() && s.size() == 5);
    s.assign(text, 3);
    VX_CHECK(s == view(text.data() + 3, 2));
    s.assign(text, 99);
    VX_CHECK(s.empty());
}

template <typename C>
static void test_substr_and_copy()
{
    using view = str::basic_string_view<C>;
    const auto text = widen<C>("ABCDE");
    const view s(text.c_str());

    VX_CHECK(s.substr() == s);
    VX_CHECK(s.substr(2) == view(text.data() + 2, 3));
    VX_CHECK(s.substr(1, 2) == view(text.data() + 1, 2));
    VX_CHECK(s.substr(3, 99).size() == 2);
    VX_CHECK(s.substr(5).empty());
    VX_CHECK(s.substr(6).empty()); // out of range is empty, not an error
    VX_CHECK(s.view(1, 2) == s.substr(1, 2));

    C buf[8]{};
    VX_CHECK(s.copy(buf, 8) == 5);
    VX_CHECK(std::basic_string<C>(buf) == text);
    VX_CHECK(s.copy(buf, 3, 2) == 3);
    VX_CHECK(std::basic_string<C>(buf, 3) == widen<C>("CDE"));
    VX_CHECK(s.copy(buf, 99, 4) == 1);
    VX_CHECK(s.copy(buf, 5, 5) == 0);
    VX_CHECK(s.copy(buf, 5, 99) == 0);
    VX_CHECK(s.copy(buf, 0) == 0);
}

template <typename C>
static void test_compare_overloads()
{
    using view = str::basic_string_view<C>;
    const auto text = widen<C>("s4s4");
    const auto s4 = widen<C>("s4");
    const auto s4xx = widen<C>("s4xx");
    const view v(text.c_str());
    const view w(s4.c_str());

    VX_CHECK(v.compare(0, 2, w) == 0);
    VX_CHECK(v.compare(2, 2, w, 0, 2) == 0);
    VX_CHECK(v.compare(text.c_str()) == 0);
    VX_CHECK(v.compare(0, 2, s4.c_str()) == 0);
    VX_CHECK(v.compare(2, 2, s4xx.c_str(), 2) == 0);
    VX_CHECK(v.compare(0, 4, w) > 0);
    VX_CHECK(w.compare(v) < 0);

    // operators with a pointer on either side
    VX_CHECK(w == s4.c_str() && s4.c_str() == w);
    VX_CHECK(v != s4.c_str() && s4.c_str() != v);
    VX_CHECK(w < text.c_str() && s4.c_str() < v);
    VX_CHECK(v > s4.c_str() && text.c_str() > w);
    VX_CHECK(w <= s4.c_str() && s4.c_str() <= v);
    VX_CHECK(v >= s4.c_str() && s4.c_str() >= w);
}

static constexpr str::basic_string_view<char> k_view("hello world");
static_assert(k_view.size() == 11, "");
static_assert(k_view[4] == 'o' && k_view.front() == 'h' && k_view.back() == 'd', "");
static_assert(k_view.substr(6) == "world", "");
static_assert(k_view.find("o") == 4 && k_view.rfind('o') == 7, "");
static_assert(k_view.find_first_of("ow") == 4 && k_view.find_last_not_of("dl") == 8, "");
static_assert(k_view.compare("hello") > 0, "");
static_assert(!std::is_constructible<str::basic_string_view<char>, std::nullptr_t>::value, "");

VX_TEST_CASE(string_view_construct_and_access) { VX_TEST_FOR_ALL_CHARS(test_construct_and_access); }
VX_TEST_CASE(string_view_iterators) { VX_TEST_FOR_ALL_CHARS(test_iterators); }
VX_TEST_CASE(string_view_modifiers) { VX_TEST_FOR_ALL_CHARS(test_modifiers); }
VX_TEST_CASE(string_view_substr_and_copy) { VX_TEST_FOR_ALL_CHARS(test_substr_and_copy); }
VX_TEST_CASE(string_view_compare_overloads) { VX_TEST_FOR_ALL_CHARS(test_compare_overloads); }

VX_TEST_CASE(string_view_custom_traits)
{
    const str::basic_string_view<char, nocase_traits> v("HeLLo");
    VX_CHECK(v == "hello");
    VX_CHECK(v.compare("HELLP") < 0);
    VX_CHECK(v.find("ll") == 2);
    VX_CHECK(v.rfind('L') == 3);
    VX_CHECK(v.find_first_of("E") == 1);
    VX_CHECK(v.find_first_not_of("h") == 1);
}

} // namespace test
} // namespace vx

int main()
{
    return VX_RUN_TESTS();
}
