#include <string>
#include <string_view>

#include "vertex/core/string/string_cast.hpp"
#include "vertex/core/string_convert/to_string.hpp"
#include "vertex_test/core/string_test_common.hpp"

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

    VX_CHECK(str::ascii::to_lower('A') == 'a');
    VX_CHECK(str::ascii::to_upper('a') == 'A');
    VX_CHECK(str::ascii::case_compare('a', 'A') == 0);
}

// Well-formed text survives a round trip through every encoding pair.
template <typename From, typename To>
static void test_round_trip(const std::basic_string<From>& from, const std::basic_string<To>& to)
{
    VX_CHECK(str::string_cast<std::basic_string<To>>(from).value() == to);
    VX_CHECK(str::string_cast<std::basic_string<To>>(from.c_str()).value() == to);
    VX_CHECK(str::string_cast_size<To>(from.c_str()) == to.size());

    std::basic_string<To> buf(to.size() + 1, To('#'));
    const auto r = str::string_cast(from.c_str(), &buf[0], buf.size());
    VX_CHECK(r.complete && r.replaced == 0);
    VX_CHECK(r.dst_end == &buf[0] + to.size() && *r.dst_end == To(0));
    VX_CHECK(buf.compare(0, to.size(), to) == 0);
}

template <typename From>
static void test_round_trips_from(const std::basic_string<From>& from)
{
    test_round_trip(from, std::string("a\xC3\xA9\xE2\x82\xAC\xF0\x9F\x98\x80"));
    test_round_trip(from, std::u16string(u"a\u00E9\u20AC\U0001F600"));
    test_round_trip(from, std::u32string(U"a\u00E9\u20AC\U0001F600"));
    test_round_trip(from, std::wstring(L"a\u00E9\u20AC\U0001F600"));
}

VX_TEST_CASE(string_cast_every_encoding_pair)
{
    test_round_trips_from(std::string("a\xC3\xA9\xE2\x82\xAC\xF0\x9F\x98\x80"));
    test_round_trips_from(std::u16string(u"a\u00E9\u20AC\U0001F600"));
    test_round_trips_from(std::u32string(U"a\u00E9\u20AC\U0001F600"));
    test_round_trips_from(std::wstring(L"a\u00E9\u20AC\U0001F600"));
}

VX_TEST_CASE(string_cast_buffer_edges)
{
    char dst[4] = { '#', '#', '#', '#' };

    // zero capacity writes nothing
    const auto none = str::string_cast(u"a", dst, 0);
    VX_CHECK(!none.complete && none.dst_end == dst && dst[0] == '#');
    VX_CHECK(!str::string_cast(std::u16string(u"a"), dst, 0).complete);
    VX_CHECK(!str::ascii::string_cast("a", dst, 0).complete);

    // room for the terminator only
    VX_CHECK(!str::string_cast(u"a", dst, 1).complete && dst[0] == '\0');

    // never a partial code point
    const auto cut = str::string_cast(u"a\U0001F600", dst, sizeof(dst));
    VX_CHECK(!cut.complete && std::string(dst) == "a");

    const auto ascii = str::ascii::string_cast("abcdef", dst, sizeof(dst));
    VX_CHECK(!ascii.complete && std::string(dst) == "abc");
}

VX_TEST_CASE(string_cast_allocation_failure)
{
    VX_CHECK(str::string_cast<small_string>(u"hello").error() == err::out_of_memory);
    VX_CHECK(str::string_cast<small_string>(std::u16string(u"hello")).error() == err::out_of_memory);
    VX_CHECK(str::string_cast<small_string>(u"abcd").value().size() == 4);
}

VX_TEST_CASE(to_string_allocation_failure)
{
    small_string out;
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
