#include <string>
#include <type_traits>

#include "vertex/core/string/cstring_view.hpp"
#include "vertex_test/core/string_test_common.hpp"

namespace vx {
namespace test {

template <typename C>
static void test_construct_and_access()
{
    using view = str::basic_cstring_view<C>;
    const auto abc = widen<C>("abc");

    const view empty;
    VX_CHECK(empty.empty() && empty.size() == 0);
    VX_CHECK(empty.c_str() == str::detail::empty_string<C>() && *empty.c_str() == C());

    const view v(abc.c_str());
    VX_CHECK(v.c_str() == abc.c_str() && v.data() == abc.data());
    VX_CHECK(v.size() == 3 && v.length() == 3 && v.data_size() == 3 * sizeof(C));
    VX_CHECK(v.front() == C('a') && v.back() == C('c') && v[1] == C('b'));
    VX_CHECK(v.c_str()[v.size()] == C());

    const view u(abc.data(), 3);
    VX_CHECK(u == v);

    VX_CHECK(v.at(2).value() == C('c'));
    VX_CHECK(v.at(3).error() == err::out_of_range);
    VX_CHECK(empty.at(0).error() == err::out_of_range);

    std::basic_string<C> forward, backward;
    for (const C c : v)
    {
        forward.push_back(c);
    }
    for (auto it = v.crbegin(); it != v.crend(); ++it)
    {
        backward.push_back(*it);
    }
    VX_CHECK(forward == abc && backward == widen<C>("cba"));
    VX_CHECK(v.cend() - v.cbegin() == 3);
    VX_CHECK(v.rbegin() != v.rend() && *v.rbegin() == C('c'));
}

template <typename C>
static void test_substr_and_modifiers()
{
    using view = str::basic_cstring_view<C>;
    using sview = str::basic_string_view<C>;
    const auto text = widen<C>("abcde");
    const auto other = widen<C>("xy");
    view v(text.c_str());

    // suffixes stay null terminated
    VX_CHECK(v.substr().data() == text.data());
    VX_CHECK(v.substr(2).data() == text.data() + 2 && v.substr(2).size() == 3);
    VX_CHECK(v.substr(5).empty() && *v.substr(5).c_str() == C());

    // view() may cut the end off, so it returns a plain string_view
    static_assert(std::is_same<decltype(v.view()), sview>::value, "");
    VX_CHECK(v.view(1, 2) == sview(text.data() + 1, 2));
    VX_CHECK(v.view(99).empty());

    C buf[8]{};
    VX_CHECK(v.copy(buf, 8) == 5 && std::basic_string<C>(buf) == text);
    VX_CHECK(v.copy(buf, 2, 3) == 2 && std::basic_string<C>(buf, 2) == widen<C>("de"));
    VX_CHECK(v.copy(buf, 2, 99) == 0);

    view w(other.c_str());
    v.swap(w);
    VX_CHECK(v.data() == other.data() && w.data() == text.data() && w.size() == 5);

    w.remove_prefix(3);
    VX_CHECK(w.data() == text.data() + 3 && w.size() == 2);
    w.remove_prefix(2);
    VX_CHECK(w.empty() && *w.c_str() == C());
}

template <typename C>
static void test_compare_and_find()
{
    using view = str::basic_cstring_view<C>;
    using sview = str::basic_string_view<C>;
    const auto text = widen<C>("abcabc");
    const auto abc = widen<C>("abc");
    const auto cb = widen<C>("cb");
    const view v(text.c_str());
    const view a(abc.c_str());
    const sview set(cb.data(), cb.size());

    VX_CHECK(v.compare(sview(text.data(), 6)) == 0);
    VX_CHECK(v.compare(abc.c_str()) > 0);
    VX_CHECK(a == abc.c_str() && abc.c_str() == a && a != v && abc.c_str() != v);
    VX_CHECK(v.compare(a) > 0 && a.compare(v) < 0 && v.compare(v) == 0);
    VX_CHECK(v.compare(a) > 0 && a.compare(v) < 0 && v.compare(v) == 0);
    VX_CHECK(a < v && a < text.c_str() && abc.c_str() < v);
    VX_CHECK(v > a && v > abc.c_str() && text.c_str() > a);
    VX_CHECK(a <= v && a <= abc.c_str() && abc.c_str() <= v);
    VX_CHECK(v >= a && v >= abc.c_str() && text.c_str() >= a);

    VX_CHECK(v.find(sview(abc.data(), 3), 1) == 3);
    VX_CHECK(v.find(C('c')) == 2 && v.find(C('z')) == view::npos);
    VX_CHECK(v.rfind(sview(abc.data(), 3)) == 3);
    VX_CHECK(v.rfind(C('a'), 2) == 0);
    VX_CHECK(v.find_first_of(set) == 1);
    VX_CHECK(v.find_last_of(set) == 5);
    VX_CHECK(v.find_first_not_of(set) == 0);
    VX_CHECK(v.find_last_not_of(set) == 3);
}

static constexpr str::basic_cstring_view<char> k_view("hello");
static_assert(k_view.size() == 5 && k_view[1] == 'e', "");
static_assert(k_view.substr(2) == "llo", "");
static_assert(k_view.find('l') == 2, "");
static_assert(!std::is_constructible<str::basic_cstring_view<char>, std::nullptr_t>::value, "");
// an arbitrary string_view is not null terminated, so it must not convert
static_assert(!std::is_constructible<str::basic_cstring_view<char>, str::basic_string_view<char>>::value, "");

VX_TEST_CASE(cstring_view_construct_and_access) { VX_TEST_FOR_ALL_CHARS(test_construct_and_access); }
VX_TEST_CASE(cstring_view_substr_and_modifiers) { VX_TEST_FOR_ALL_CHARS(test_substr_and_modifiers); }
VX_TEST_CASE(cstring_view_compare_and_find) { VX_TEST_FOR_ALL_CHARS(test_compare_and_find); }

} // namespace test
} // namespace vx

int main()
{
    return VX_RUN_TESTS();
}
