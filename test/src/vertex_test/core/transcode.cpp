#include <iterator>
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

// Iterator forms (no output bound) must agree with transcode_size.
VX_TEST_CASE(transcode_iterator_forms)
{
    const std::string src = "a\xC3\xA9\xF0\x9F\x98\x80\xFF";
    const std::u16string expected = u"a\u00E9\U0001F600!";

    std::u16string out;
    str::transcode<char16_t>(src.begin(), src.end(), std::back_inserter(out), u'!');
    VX_CHECK(out == expected);
    VX_CHECK(str::transcode_size<char16_t>(src.begin(), src.end()) == expected.size());
    VX_CHECK(str::transcode_size<char16_t>(src.data(), src.size()) == expected.size());
}

VX_TEST_CASE(transcode_single_character)
{
    const char src[] = "\xF0\x9F\x98\x80z";
    const char* first = src;
    char16_t out[2]{};

    VX_CHECK(str::transcode_char(first, src + 5, out) == out + 2);
    VX_CHECK(first == src + 4);
    VX_CHECK(std::u16string(out, 2) == u"\U0001F600");
}

VX_TEST_CASE(transcode_empty_and_exact_fit)
{
    char dst[4]{};
    const auto empty = str::transcode(u"", 0, dst, 4);
    VX_CHECK(empty.complete && empty.dst_end == dst);

    const auto exact = str::transcode(U"\U0001F600", 1, dst, 4);
    VX_CHECK(exact.complete && exact.dst_end == dst + 4);
}

VX_TEST_CASE(transcode_ascii_bounded)
{
    char16_t dst[4]{};
    const auto full = str::ascii::transcode("abc", 3, dst, 4);
    VX_CHECK(full.complete && full.dst_end == dst + 3 && full.replaced == 0);

    const char* src = "abcdef";
    const auto cut = str::ascii::transcode(src, 6, dst, 4);
    VX_CHECK(!cut.complete && cut.src_end == src + 4 && cut.dst_end == dst + 4);
    VX_CHECK(std::u16string(dst, 4) == u"abcd");
}

} // namespace test
} // namespace vx

int main()
{
    VX_RUN_TESTS();
    return 0;
}
