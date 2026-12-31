#include <array>
#include <string>
#include <string_view>
#include <vector>

#include "vertex/core/string/cstring_view.hpp"
#include "vertex_test/core/string_test_common.hpp"

// traits/string_traits.hpp and the shared helpers in string/_common.

namespace vx {
namespace test {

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
