#include <string>
#include <string_view>

#include "vertex/core/string/cstring_view.hpp"
#include "vertex/core/string/string_cast.hpp"
#include "vertex/core/string/string_modify.hpp"
#include "vertex/core/string_convert/to_string.hpp"
#include "vertex_test/test.hpp"

namespace vx {
namespace test {

struct nocase_traits : str::char_traits<char>
{
    static constexpr bool eq(char a, char b) noexcept { return str::to_lower(a) == str::to_lower(b); }
    static constexpr bool lt(char a, char b) noexcept { return str::to_lower(a) < str::to_lower(b); }

    static constexpr int compare(const char* a, const char* b, size_t n) noexcept
    {
        for (size_t i = 0; i < n; ++i)
        {
            if (!eq(a[i], b[i]))
            {
                return lt(a[i], b[i]) ? -1 : 1;
            }
        }
        return 0;
    }
};

// resize() returns an error code and only fits 4 characters
struct small_string
{
    using value_type = char;
    using traits_type = str::char_traits<char>;

    char buf[5]{};
    size_t len = 0;

    const char* data() const noexcept { return buf; }
    char* data() noexcept { return buf; }
    size_t size() const noexcept { return len; }
    char& operator[](size_t i) noexcept { return buf[i]; }

    err::code resize(size_t n) noexcept
    {
        if (n > 4)
        {
            return err::out_of_memory;
        }
        len = n;
        return err::none;
    }
};

template <typename S, typename V, typename = void>
struct can_remove : traits::false_type
{};

template <typename S, typename V>
struct can_remove<S, V, traits::void_t<decltype(str::remove(traits::declval<S&>(), traits::declval<V>()))>> : traits::true_type
{};

static_assert(can_remove<std::string, char>::value, "");
static_assert(can_remove<std::string, const char*>::value, "");
static_assert(can_remove<std::string, std::string>::value, "");
static_assert(!can_remove<std::string, int>::value, "");
static_assert(!can_remove<std::string, char16_t>::value, "");
static_assert(!can_remove<std::string, const char16_t*>::value, "");
static_assert(!can_remove<std::string, std::nullptr_t>::value, "");
static_assert(!can_remove<int, char>::value, "");

static_assert(str::find("abc", "z") == str::npos, "");
static_assert(str::find("hello", "ll") == 2, "");
static_assert(str::strip("  a b  ").size() == 3, "");
static_assert(str::basic_cstring_view<char>().size() == 0, "");
static_assert(!traits::is_string_compatible<std::string, str::basic_string_view<char>>::value, "");

VX_TEST_CASE(string_compare_nulls_and_high_bytes)
{
    VX_CHECK(str::compare("a\0b", 3, "a\0c", 3) < 0);
    VX_CHECK(str::compare("\x80", 1, "\x7f", 1) > 0);
    VX_CHECK(str::char_traits<char>::lt('\x7f', '\x80'));
    VX_CHECK(str::char_traits<char>::to_int_type('\xff') != str::char_traits<char>::eof());
}

VX_TEST_CASE(string_search)
{
    const std::string s = "abcabc";
    VX_CHECK(str::find(s, "bc") == 1);
    VX_CHECK(str::find(s, "bc", 2) == 4);
    VX_CHECK(str::find(s, 'c') == 2);
    VX_CHECK(str::rfind(s, "abc") == 3);
    VX_CHECK(str::rfind(s, 'a') == 3);
    VX_CHECK(str::find(s, "") == 0);
    VX_CHECK(str::find(s, "abcabcd") == static_cast<size_t>(-1));
    VX_CHECK(str::find_first_of(s, "cb") == 1);
    VX_CHECK(str::find_last_not_of(s, "cb") == 3);
    VX_CHECK(str::count(s, "bc") == 2);
    VX_CHECK(str::starts_with(s, "abc") && str::ends_with(s, "abc"));
    VX_CHECK(str::case_compare(s, "ABCABC") == 0);

    const str::basic_string_view<char, nocase_traits> v("HeLLo");
    VX_CHECK(v.find("ll") == 2);
    VX_CHECK(str::find(v, "LO") == 3);
    VX_CHECK(str::equal(v, str::basic_string_view<char, nocase_traits>("hello")));
}

VX_TEST_CASE(string_mixed_type_operators)
{
    const str::basic_string_view<char> v = "abc";
    const str::basic_cstring_view<char> c = "abd";

    VX_CHECK(v != c && c != v);
    VX_CHECK(!(v == c));
    VX_CHECK(v < c && c > v);
    VX_CHECK(v <= c && c >= v);
    VX_CHECK(str::basic_cstring_view<char>().data() == str::empty_string<char>());
}

VX_TEST_CASE(string_concatenation)
{
    small_string a;
    VX_CHECK(str::repeat('a', 2, a) == err::none);

    const small_string b = str::operator+(a, str::basic_string_view<char>("bc"));
    VX_CHECK(str::equal(str::basic_string_view<char>(b.data(), b.size()), "aabc"));
}

VX_TEST_CASE(string_utils)
{
    VX_CHECK(str::is_alpha("abc") && !str::is_alpha("") && !str::is_alpha("a1"));
    VX_CHECK(str::is_hex("0x1F", true) && !str::is_hex("0x1F", false));

    std::string s = "hELLO wORLD";
    str::to_title(s);
    VX_CHECK(s == "Hello World");

    VX_CHECK(str::equal(str::strip(std::string("  x  ")), "x"));
    VX_CHECK(str::equal(str::strip("xxayx", "xy"), "a"));
    VX_CHECK(str::equal(str::trim_prefix("foobar", "foo"), "bar"));
    VX_CHECK(str::equal(str::trim_suffix("foobar", "bar"), "foo"));
}

VX_TEST_CASE(string_modify)
{
    std::string out;

    std::string s = "aXXXXb";
    VX_CHECK(str::remove(s, "XX") == err::none && s == "ab");
    VX_CHECK(str::remove(s, 'a') == err::none && s == "b");

    VX_CHECK(str::replace_copy("aaa", "a", "bb", out) == err::none && out == "bbbbbb");
    VX_CHECK(str::replace_copy("ab", "", "-", out) == err::none && out == "-a-b-");
    VX_CHECK(str::replace(out, "-", "") == err::none && out == "ab");
    VX_CHECK(str::repeat("ab", 3, out) == err::none && out == "ababab");
    VX_CHECK(str::repeat('z', 2, out) == err::none && out == "zz");
    VX_CHECK(str::repeat("ab", static_cast<size_t>(-1), out) == err::size_error);
    VX_CHECK(str::to_title_copy("ab cd", out) == err::none && out == "Ab Cd");
    VX_CHECK(str::remove_copy("banana", 'a', out) == err::none && out == "bnn");
}

VX_TEST_CASE(string_allocation_failures)
{
    small_string out;
    VX_CHECK(str::repeat('a', 5, out) == err::out_of_memory);
    VX_CHECK(str::replace_copy("aaa", "a", "bb", out) == err::out_of_memory);
    VX_CHECK(str::string_cast<small_string>(u"hello").error() == err::out_of_memory);
    VX_CHECK(strconv::to_string(123456, out).err == strconv::to_string_error::allocation_failed);
    VX_CHECK(strconv::to_string(1.5, out).err == strconv::to_string_error::allocation_failed);
    VX_CHECK(strconv::to_hex_string("abc", 3, out).err == strconv::to_string_error::allocation_failed);
    VX_CHECK(out.size() == 0);
}

} // namespace test
} // namespace vx

int main()
{
    VX_RUN_TESTS();
    return 0;
}
