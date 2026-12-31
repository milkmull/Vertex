#include <array>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

#include "vertex/core/string/cstring_view.hpp"
#include "vertex_test/core/string/test_common.hpp"

// string_view, cstring_view, the string traits and the helpers in string/_common.

namespace vx {
namespace test {

//=============================================================================
// string_view
//=============================================================================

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
//=============================================================================
// cstring_view
//=============================================================================

template <typename C>
static void test_cstring_construct_and_access()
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
static void test_cstring_substr_and_modifiers()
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
static void test_cstring_compare_and_find()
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

static constexpr str::basic_cstring_view<char> k_cview("hello");
static_assert(k_cview.size() == 5 && k_cview[1] == 'e', "");
static_assert(k_cview.substr(2) == "llo", "");
static_assert(k_cview.find('l') == 2, "");
static_assert(!std::is_constructible<str::basic_cstring_view<char>, std::nullptr_t>::value, "");
// an arbitrary string_view is not null terminated, so it must not convert
static_assert(!std::is_constructible<str::basic_cstring_view<char>, str::basic_string_view<char>>::value, "");

VX_TEST_CASE(cstring_view_construct_and_access) { VX_TEST_FOR_ALL_CHARS(test_cstring_construct_and_access); }
VX_TEST_CASE(cstring_view_substr_and_modifiers) { VX_TEST_FOR_ALL_CHARS(test_cstring_substr_and_modifiers); }
VX_TEST_CASE(cstring_view_compare_and_find) { VX_TEST_FOR_ALL_CHARS(test_cstring_compare_and_find); }
//=============================================================================
// string traits
//=============================================================================

// A growable string that uses str::char_traits, so it mixes with the views.
struct owned_string
{
    using value_type = char;
    using traits_type = str::char_traits<char>;

    std::string s;

    const char* data() const noexcept { return s.data(); }
    size_t size() const noexcept { return s.size(); }
    char& operator[](size_t i) noexcept { return s[i]; }
    void resize(size_t n) { s.resize(n); } // only operator[] gives writable access
};

// resize() may also report with vx::error
struct error_resize
{
    using value_type = char;
    char c = 0;
    error result;
    char& operator[](size_t) noexcept { return c; }
    error resize(size_t) noexcept { return result; }
};

struct bool_resize
{
    using value_type = char;
    char c = 0;
    bool ok = true;
    char& operator[](size_t) noexcept { return c; }
    bool resize(size_t) noexcept { return ok; }
};

using view = str::basic_string_view<char>;
using cview = str::basic_cstring_view<char>;
using nview = str::basic_string_view<char, nocase_traits>;

static_assert(traits::is_char_sequence<std::vector<char>>::value, "");
static_assert(traits::is_char_sequence<std::array<char, 3>>::value, "");
static_assert(!traits::is_char_sequence<std::vector<int>>::value, "");
static_assert(!traits::is_char_sequence<const char*>::value, "");

static_assert(traits::is_string_like<std::string>::value, "");
static_assert(traits::is_string_like<const std::u16string&>::value, "");
static_assert(traits::is_string_like<view>::value && traits::is_string_like<cview>::value, "");
static_assert(traits::is_string_like<owned_string>::value, "");
static_assert(!traits::is_string_like<std::vector<char>>::value, "");
static_assert(!traits::is_string_like<char[4]>::value, "");

static_assert(traits::is_string_view<view>::value && traits::is_string_view<cview>::value, "");
static_assert(!traits::is_string_view<std::string>::value, "");

static_assert(traits::is_null_terminated_string_like<cview>::value, "");
static_assert(!traits::is_null_terminated_string_like<view>::value, "");

static_assert(traits::is_mutable_string_like<std::string>::value, "");
static_assert(traits::is_mutable_string_like<owned_string>::value, "");
static_assert(traits::is_mutable_string_like<small_string>::value, "");
static_assert(!traits::is_mutable_string_like<view>::value, "");
static_assert(!traits::is_mutable_string_like<cview>::value, "");

static_assert(traits::is_string_of<std::string, char>::value, "");
static_assert(!traits::is_string_of<std::string, wchar_t>::value, "");
static_assert(!traits::is_string_of<int, char>::value, "");

static_assert(traits::is_string_compatible<view, cview>::value, "");
static_assert(traits::is_string_compatible<std::string, std::string_view>::value, "");
static_assert(!traits::is_string_compatible<std::string, view>::value, ""); // traits differ
static_assert(!traits::is_string_compatible<view, nview>::value, "");
static_assert(traits::is_string_compatible_operator<view, cview>::value, "");
static_assert(!traits::is_string_compatible_operator<view, view>::value, "");

static_assert(view("abc") == cview("abc") && view("abc") != cview("abd"), "");

VX_TEST_CASE(traits_mixed_type_operators)
{
    const view v = "abc";
    const cview c = "abd";
    const owned_string o{ "abc" };

    VX_CHECK(v != c && c != v && !(v == c) && !(c == v));
    VX_CHECK(v < c && c > v && v <= c && c >= v);
    VX_CHECK(!(v > c) && !(c < v) && !(v >= c) && !(c <= v));
    VX_CHECK(o == v && v == o && o < c && c > o && o <= v && o >= v);
    VX_CHECK(view("ab") < o && o > view("ab")); // a prefix sorts first
}

VX_TEST_CASE(traits_concatenation)
{
    // str::operator+ is found through ADL only for str types, so name it here
    const owned_string a{ "ab" };
    VX_CHECK(str::operator+(a, view("cd")).s == "abcd");
    VX_CHECK(str::operator+(a, cview("c")).s == "abc");
    VX_CHECK(str::operator+(a, view()).s == "ab");
    VX_CHECK(str::operator+(owned_string{}, view("x")).s == "x");
    VX_CHECK(a.s == "ab");

    small_string s;
    VX_CHECK(str::try_resize(s, 0) == err::none);
    const small_string t = str::operator+(s, view("abcd"));
    VX_CHECK(str::equal(view(t.data(), t.size()), "abcd"));
}

VX_TEST_CASE(traits_access_helpers)
{
    std::string s = "abc";
    VX_CHECK(str::mutable_data(s) == &s[0]);

    owned_string o{ "abc" };
    VX_CHECK(str::mutable_data(o) == &o.s[0]);

    VX_CHECK(str::try_resize(s, 5) == err::none && s.size() == 5);

    small_string small;
    VX_CHECK(str::try_resize(small, 4) == err::none && small.size() == 4);
    VX_CHECK(str::try_resize(small, 5) == err::out_of_memory && small.size() == 4);

    error_resize er;
    VX_CHECK(str::try_resize(er, 1) == err::none);
    er.result = err::size_error;
    VX_CHECK(str::try_resize(er, 1) == err::size_error);
    static_assert(traits::is_same<decltype(str::try_resize(er, 1)), error>::value, "");

    bool_resize b;
    VX_CHECK(str::try_resize(b, 1) == err::none);
    b.ok = false;
    VX_CHECK(str::try_resize(b, 1) == err::out_of_memory);
}

static_assert(str::detail::check_offset(3, 3) && !str::detail::check_offset(3, 4), "");
static_assert(str::detail::clamp_suffix_size(5, 1, 2) == 2, "");
static_assert(str::detail::clamp_suffix_size(5, 3, 99) == 2, "");
static_assert(str::detail::clamp_suffix_size(5, 5, str::npos) == 0, "");

VX_TEST_CASE(traits_empty_string)
{
    VX_CHECK(*str::detail::empty_string<char>() == '\0');
    VX_CHECK(*str::detail::empty_string<wchar_t>() == L'\0');
    VX_CHECK(*str::detail::empty_string<char16_t>() == u'\0');
    VX_CHECK(*str::detail::empty_string<char32_t>() == U'\0');
}

} // namespace test
} // namespace vx

int main()
{
    return VX_RUN_TESTS();
}
