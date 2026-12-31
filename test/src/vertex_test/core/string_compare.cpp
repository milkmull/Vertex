#include <string>
#include <string_view>

#include "vertex/core/string/cstring_view.hpp"
#include "vertex/core/string/string_compare.hpp"
#include "vertex_test/core/string_test_common.hpp"

// compare, equal and case_compare: constant evaluation and special cases. The
// full case tables are in string_algorithms.cpp.

namespace vx {
namespace test {

static_assert(str::equal("abc", "abc") && !str::equal("abc", "abd"), "");
static_assert(str::case_compare("aBc", "AbC") == 0, "");
static_assert(str::case_compare("abc", "abcd") == -1 && str::case_compare("ABCD123", "abc") == 1, "");

VX_TEST_CASE(compare_embedded_nulls_and_high_bytes)
{
    VX_CHECK(str::compare("a\0b", 3, "a\0c", 3) < 0);
    VX_CHECK(str::compare("\x80", 1, "\x7f", 1) > 0);
    VX_CHECK(!str::equal("a\0b", 3, "a\0c", 3));
    VX_CHECK(str::case_compare("A\0b", 3, "a\0C", 3) < 0);
}

VX_TEST_CASE(compare_custom_traits)
{
    const str::basic_string_view<char, nocase_traits> v("HeLLo");
    const str::basic_string_view<char, nocase_traits> w("hello");
    VX_CHECK(str::equal(v, w) && str::compare(v, w) == 0);
    VX_CHECK(str::equal(v, "HELLO") && str::compare("hellp", v) > 0);
}

} // namespace test
} // namespace vx

int main()
{
    return VX_RUN_TESTS();
}
