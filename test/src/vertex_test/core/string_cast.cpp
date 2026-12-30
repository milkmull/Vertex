#include <string>
#include <string_view>

#include "vertex/core/string/string_cast.hpp"
#include "vertex_test/test.hpp"

namespace vx {
namespace test {

VX_TEST_CASE(string_cast_between_string_types)
{
    const std::string s8 = "a\xC3\xA9\xF0\x9F\x98\x80";
    const auto s16 = str::string_cast<std::u16string>(s8).value();

    VX_CHECK(s16 == u"a\u00E9\U0001F600");
    VX_CHECK(str::string_cast<std::string>(std::u16string_view(s16)).value() == s8);
    VX_CHECK(str::string_cast<std::u32string>(s8.c_str()).value().size() == 3);
}

VX_TEST_CASE(string_cast_keeps_embedded_nulls)
{
    const std::string s("a\0b", 3);
    VX_CHECK(str::string_cast<std::u16string>(s).value().size() == 3);
}

VX_TEST_CASE(string_cast_reports_replacements)
{
    size_t replaced = 0;
    const auto s = str::string_cast<std::u16string>("\xFF", u'!', &replaced).value();

    VX_CHECK(s == u"!");
    VX_CHECK(replaced == 1);
}

VX_TEST_CASE(string_cast_into_buffer)
{
    char dst[3]{};
    const auto r = str::string_cast(std::u16string(u"abc"), dst, sizeof(dst));

    VX_CHECK(!r.complete);
    VX_CHECK(std::string(dst) == "ab");
    VX_CHECK(str::string_cast<std::string>(std::u16string()).value().empty());
}

VX_TEST_CASE(string_cast_ascii)
{
    char16_t wide[8]{};
    const auto r = str::ascii::string_cast("abc", wide, 8);
    VX_CHECK(r.complete);
    VX_CHECK(std::u16string(wide) == u"abc");
    VX_CHECK(str::ascii::string_cast_size<char>(u"abc") == 3);

    char32_t out[4]{};
    const char* first = "z";
    str::ascii::transcode_char(first, out);
    VX_CHECK(out[0] == U'z');
    VX_CHECK(str::ascii::transcode_size<char>(u"ab", 2) == 2);

    VX_CHECK(str::ascii::to_lower_unchecked('A') == 'a');
    VX_CHECK(str::ascii::to_upper_unchecked('a') == 'A');
    VX_CHECK(str::ascii::case_compare_unchecked('a', 'A') == 0);
}

} // namespace test
} // namespace vx

int main()
{
    VX_RUN_TESTS();
    return 0;
}
