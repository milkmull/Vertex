#include <string>

#include "vertex/core/string/transcode.hpp"
#include "vertex_test/test.hpp"

namespace vx {
namespace test {

VX_TEST_CASE(transcode_bounded)
{
    const std::u32string src = U"a\u00E9\u20AC\U0001F600";
    char dst[16]{};
    const auto r = str::transcode(src.data(), src.size(), dst, sizeof(dst));

    VX_CHECK(r.complete);
    VX_CHECK(r.replaced == 0);
    VX_CHECK(r.dst_end - dst == 10);
    VX_CHECK(str::transcode_size<char>(src.data(), src.size()) == 10);
}

VX_TEST_CASE(transcode_never_splits_a_code_point)
{
    char dst[3]{};
    const auto r = str::transcode(u"a\u20AC", 2, dst, 3);

    VX_CHECK(!r.complete);
    VX_CHECK(r.dst_end - dst == 1);
}

VX_TEST_CASE(transcode_counts_replacements)
{
    char32_t dst[8]{};
    const auto r = str::transcode("\xC3(ab\xFF", 5, dst, 8);

    VX_CHECK(r.complete);
    VX_CHECK(r.replaced == 2);
    VX_CHECK(dst[0] == U'?');
}

VX_TEST_CASE(transcode_does_not_count_unwritten_replacements)
{
    const char16_t src[] = { u'a', 0xD800 };
    char dst[1]{};
    const auto r = str::transcode(src, 2, dst, 1);

    VX_CHECK(!r.complete);
    VX_CHECK(r.replaced == 0);
}

} // namespace test
} // namespace vx

int main()
{
    VX_RUN_TESTS();
    return 0;
}
