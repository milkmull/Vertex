#include "vertex_test/test.hpp"

#include "vertex/std/string/cstring_view.hpp"
#include "vertex/std/string/static_string.hpp"
#include "vertex/std/string/string.hpp"
#include "vertex/std/string/string_view.hpp"
#include "vertex/std/string/string_arg.hpp"

#include <array>
#include <filesystem>
#include <string>
#include <type_traits>
#include <vector>

using namespace vx;

// Used the way that it is meant to be: in a function that is a template on the string
template <typename C, typename S>
static std::basic_string<C> get(const S& s)
{
    const str::cstring_arg<C, S> arg(s);
    VX_SOFT_CHECK(arg && arg.get_error() == err::none);
    return arg ? std::basic_string<C>(arg.c_str()) : std::basic_string<C>();
}

template <typename C, typename S>
static err::code get_error(const S& s)
{
    const str::cstring_arg<C, S> arg(s);
    VX_SOFT_CHECK(!arg && arg.c_str() == nullptr);
    return arg.get_error();
}

template <typename C, typename S>
static bool points_to(const S& s, const C* expected)
{
    return str::cstring_arg<C, S>(s).c_str() == expected;
}

// What needs no conversion is only a pointer
template <typename C, typename S>
constexpr bool is_direct = sizeof(str::cstring_arg<C, S>) == sizeof(const C*) &&
    std::is_trivially_destructible<str::cstring_arg<C, S>>::value;

static_assert(is_direct<char, const char*>, "");
static_assert(is_direct<char, char*>, "");
static_assert(is_direct<char, char[5]>, "");
static_assert(is_direct<char, string>, "");
static_assert(is_direct<char, cstring_view>, "");
static_assert(is_direct<char, static_string<8>>, "");
static_assert(is_direct<char, std::string>, "");
static_assert(is_direct<wchar_t, const wchar_t*>, "");
static_assert(is_direct<wchar_t, std::wstring>, "");
static_assert(is_direct<os::native_char, os::native_cstring>, "");

static_assert(!is_direct<char, string_view>, "");
static_assert(!is_direct<wchar_t, const char*>, "");
static_assert(!is_direct<wchar_t, std::string>, "");

// and can be used at compile time
static constexpr char literal_text[] = "text";
static_assert(str::cstring_arg<char, char[5]>(literal_text).c_str() == literal_text, "");
static_assert(bool(str::cstring_arg<char, char[5]>(literal_text)), "");

// What they take
struct only_c_str
{
    const char* c_str() const
    {
        return "text";
    }
};

static_assert(traits::is_string_arg<const char*>::value, "");
static_assert(traits::is_string_arg<char*>::value, "");
static_assert(traits::is_string_arg<char[5]>::value, "");
static_assert(traits::is_string_arg<const char16_t*>::value, "");
static_assert(traits::is_string_arg<string>::value, "");
static_assert(traits::is_string_arg<string_view>::value, "");
static_assert(traits::is_string_arg<cstring_view>::value, "");
static_assert(traits::is_string_arg<static_string<8>>::value, "");
static_assert(traits::is_string_arg<std::wstring>::value, "");
static_assert(traits::is_string_arg<std::filesystem::path>::value, "");

static_assert(!traits::is_string_arg<int>::value, "");
static_assert(!traits::is_string_arg<int*>::value, "");
static_assert(!traits::is_string_arg<void*>::value, "");
static_assert(!traits::is_string_arg<decltype(nullptr)>::value, "");
static_assert(!traits::is_string_arg<std::vector<char>>::value, "");
static_assert(!traits::is_string_arg<std::array<char, 4>>::value, "");

static_assert(!traits::is_string_arg<only_c_str>::value, "");
static_assert(traits::is_cstring_arg<only_c_str, char>::value, "");
static_assert(!traits::is_cstring_arg<only_c_str, wchar_t>::value, "");

VX_TEST_CASE(test_no_copy)
{
    const char* const literal = "text";
    char buffer[] = "buffer";
    const string s("string");
    const std::string standard("standard");
    const static_string<16> fixed("static");

    VX_CHECK(points_to<char>(literal, literal));
    VX_CHECK(points_to<char>(buffer, buffer));
    VX_CHECK(points_to<char>(s, s.c_str()));
    VX_CHECK(points_to<char>(standard, standard.c_str()));
    VX_CHECK(points_to<char>(fixed, fixed.c_str()));
    VX_CHECK(points_to<char>(cstring_view(literal), literal));

    const u16string wide(u"wide");
    VX_CHECK(points_to<char16_t>(wide, wide.c_str()));
}

VX_TEST_CASE(test_views_are_copied)
{
    const char* const text = "one two";
    const string_view one(text, 3); // not null-terminated

    VX_CHECK(!points_to<char>(one, text));
    VX_CHECK(get<char>(one) == "one");
    VX_CHECK(get<char>(string_view()) == "");
    VX_CHECK(get<char16_t>(u16string_view(u"abc", 2)) == u"ab");
}

VX_TEST_CASE(test_conversion)
{
    // 1, 2, 3 and 4 bytes in UTF-8, and a surrogate pair in UTF-16
    const char* const utf8 = "a\xC3\xA9\xE4\xB8\xAD\xF0\x9F\x98\x80";
    const std::u16string utf16 = u"a\u00E9\u4E2D\U0001F600";
    const std::u32string utf32 = U"a\u00E9\u4E2D\U0001F600";
    const std::wstring wide = L"a\u00E9\u4E2D\U0001F600";

    VX_CHECK(get<char16_t>(utf8) == utf16);
    VX_CHECK(get<char16_t>(string(utf8)) == utf16);
    VX_CHECK(get<char16_t>(string_view(utf8)) == utf16);
    VX_CHECK(get<char16_t>(cstring_view(utf8)) == utf16);
    VX_CHECK(get<char16_t>(std::string(utf8)) == utf16);
    VX_CHECK(get<char32_t>(utf8) == utf32);
    VX_CHECK(get<wchar_t>(utf8) == wide);

    VX_CHECK(get<char>(utf16) == utf8);
    VX_CHECK(get<char>(utf32) == utf8);
    VX_CHECK(get<char>(wide) == utf8);
    VX_CHECK(get<char>(L"") == "");

#if defined(__cpp_char8_t)
    VX_CHECK(get<char>(u8"a\u00E9") == "a\xC3\xA9");
#endif
}

// The sizes around the end of the stack buffer
VX_TEST_CASE(test_sizes)
{
    constexpr size_t capacity = str::cstring_arg<char, string_view>::stack_capacity;

    for (size_t n = 0; n < 2 * capacity + 2; ++n)
    {
        const std::string text(n, 'x');
        VX_CHECK(get<char>(string_view(text.data(), n)) == text);
        VX_CHECK(get<char16_t>(text) == std::u16string(n, u'x'));

        // each character needs more in the result
        const std::u16string e(n, u'\u4E2D');
        std::string expected;
        for (size_t i = 0; i < n; ++i)
        {
            expected += "\xE4\xB8\xAD";
        }
        VX_CHECK(get<char>(e) == expected);
        VX_CHECK(get<char16_t>(expected) == e);
    }
}

VX_TEST_CASE(test_errors)
{
    // would be the name of something else if the rest was cut off
    VX_CHECK(get_error<char>(string_view("a\0b", 3)) == err::invalid_argument);
    VX_CHECK(get_error<char16_t>(std::string("a\0b", 3)) == err::invalid_argument);
    VX_CHECK(get_error<char16_t>(string_view("a\0b", 3)) == err::invalid_argument);

    // or if it was replaced
    VX_CHECK(get_error<char16_t>("a\xFF") == err::invalid_data);
    VX_CHECK(get_error<char16_t>("a\xC3") == err::invalid_data); // cut off
    VX_CHECK(get_error<char>(std::u16string(1, static_cast<char16_t>(0xD800))) == err::invalid_data);
    VX_CHECK(get_error<char16_t>(std::string(1000, 'x') + '\xFF') == err::invalid_data); // on the heap

    // without a conversion the system decides, because it can have such names
    VX_CHECK(get<char>("a\xFF") == "a\xFF");
}

// A view does not need a null at the end, so native ones are not copied either
template <typename C, typename S>
constexpr bool is_direct_view = sizeof(str::string_view_arg<C, S>) == sizeof(const C*) + sizeof(size_t) &&
    std::is_trivially_destructible<str::string_view_arg<C, S>>::value;

static_assert(is_direct_view<char, string_view>, "");
static_assert(is_direct_view<char, string>, "");
static_assert(is_direct_view<char, const char*>, "");
static_assert(is_direct_view<char, char[5]>, "");
static_assert(!is_direct_view<wchar_t, string_view>, "");

template <typename C, typename S>
static bool view_is(const S& s, const C* data, size_t size)
{
    const str::string_view_arg<C, S> arg(s);
    return arg && arg.get_error() == err::none && arg.data() == data && arg.size() == size;
}

template <typename C, typename S>
static std::basic_string<C> get_view(const S& s)
{
    const str::string_view_arg<C, S> arg(s);
    VX_SOFT_CHECK(arg);
    return arg ? std::basic_string<C>(arg.data(), arg.size()) : std::basic_string<C>();
}

VX_TEST_CASE(test_view)
{
    const char* const text = "one two";
    const string s(text);
    char buffer[16] = "abc"; // the size is that of the text

    VX_CHECK(view_is<char>(string_view(text, 3), text, 3));
    VX_CHECK(view_is<char>(text, text, 7));
    VX_CHECK(view_is<char>(s, s.data(), 7));
    VX_CHECK(view_is<char>(buffer, buffer, 3));

    VX_CHECK(get_view<char16_t>(string_view(text, 3)) == u"one");
    VX_CHECK(get_view<char16_t>(text) == u"one two");
    VX_CHECK(get_view<char>(std::u16string(1000, u'x')) == std::string(1000, 'x')); // on the heap

    // has a size, so a null does not cut it off
    VX_CHECK(get_view<char>(string_view("a\0b", 3)) == std::string("a\0b", 3));
    VX_CHECK(get_view<char16_t>(string_view("a\0b", 3)) == std::u16string(u"a\0b", 3));

    const str::string_view_arg<char16_t, string_view> bad(string_view("a\xFF"));
    VX_CHECK(!bad && bad.get_error() == err::invalid_data && bad.data() == nullptr && bad.size() == 0);
}

// has a c_str(), but is not a string
VX_TEST_CASE(test_standard_path)
{
    const std::filesystem::path p("some/file");
    using C = std::filesystem::path::value_type;
    VX_CHECK(points_to<C>(p, p.c_str()));
    VX_CHECK(view_is<C>(p, p.c_str(), 9));
}

int main()
{
    return VX_RUN_TESTS();
}
