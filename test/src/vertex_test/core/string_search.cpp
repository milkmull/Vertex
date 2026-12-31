#include <string>
#include <string_view>

#include "vertex/core/string/cstring_view.hpp"
#include "vertex/core/string/search.hpp"
#include "vertex_test/core/string_test_common.hpp"

// search.hpp: constant evaluation and special cases. The full case tables are in
// string_algorithms.cpp.

namespace vx {
namespace test {

static_assert(str::find("hello", "ll") == 2 && str::rfind("hello", 'l') == 3, "");
static_assert(str::find("abc", "z") == str::npos, "");
static_assert(str::count("aaaaaa", "aaa") == 2, "");
static_assert(str::count("hello", "") == 0, "");
static_assert(str::starts_with("hello", "he") && str::ends_with("hello", "lo"), "");


VX_TEST_CASE(search_embedded_nulls_and_high_bytes)
{
    VX_CHECK(str::find("a\0bc", 4, "bc", 2) == 2);
    VX_CHECK(str::find("a\0bc", 4, '\0') == 1);
    VX_CHECK(str::count("\0a\0", 3, "\0", 1) == 2);
}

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

} // namespace test
} // namespace vx

int main()
{
    return VX_RUN_TESTS();
}
