#include <string>
#include <string_view>

#include "vertex/core/string/cstring_view.hpp"
#include "vertex/core/string/string_modify.hpp"
#include "vertex_test/core/string_test_common.hpp"

namespace vx {
namespace test {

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
    str::char_traits<char>::assign(s.data(), 4, 'a');

    VX_CHECK(str::replace(s, "a", "bb") == err::out_of_memory);
    VX_CHECK(str::equal(str::basic_string_view<char>(s.data(), s.size()), "aaaa"));
    VX_CHECK(str::replace(s, "a", "b") == err::none);
    VX_CHECK(str::equal(str::basic_string_view<char>(s.data(), s.size()), "bbbb"));
}

} // namespace test
} // namespace vx

int main()
{
    return VX_RUN_TESTS();
}
