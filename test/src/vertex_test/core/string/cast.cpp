#include <algorithm>
#include <iterator>
#include <list>
#include <string>
#include <string_view>
#include <vector>

#include "vertex/core/string/string.hpp"
#include "vertex/core/string/string_cast.hpp"
#include "vertex/core/string/transcode.hpp"
#include "vertex_test/core/string/test_common.hpp"

// transcode.hpp and string_cast.hpp.

namespace vx {
namespace test {

//=============================================================================
// transcode
//=============================================================================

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

//=============================================================================
// fast paths
//=============================================================================

// Random text with runs of ascii, so that they start and end anywhere in a block.
template <typename C>
static std::basic_string<C> random_text(uint32_t& state, size_t count)
{
    const auto next = [&state]()
    {
        state = state * 1664525u + 1013904223u;
        return state >> 8;
    };

    std::basic_string<C> r;
    uint32_t run = 0;

    for (size_t i = 0; i < count; ++i)
    {
        if (run != 0 || next() % 3 == 0)
        {
            run = run != 0 ? run - 1 : next() % 20;
            r.push_back(static_cast<C>(next() % 0x80)); // nulls too
            continue;
        }

        C b[4];
        C* end = b;
        switch (next() % 8)
        {
            case 0: *end++ = static_cast<C>(0x80 + next() % 0x80); break; // mostly broken
            case 1: *end++ = static_cast<C>(0xD800 + next() % 0x800); break;
            case 2: *end++ = static_cast<C>(0x110000 + next()); break;
            case 3: end = utf::utf_traits<C>::encode(0x80 + next() % 0x780, b); break;
            case 4: end = utf::utf_traits<C>::encode(0x10000 + next() % 0x100000, b); break;
            default: end = utf::utf_traits<C>::encode(0x800 + next() % 0xC000, b); break;
        }

        // sometimes cut off
        const size_t n = static_cast<size_t>(end - b);
        r.append(b, next() % 10 == 0 ? 1 : n);
    }

    return r;
}

// Every size of the output, against one transcode_char after the other.
template <typename From, typename To>
static void test_fast_paths()
{
    const To guard = static_cast<To>(0x55);
    const To replacement = static_cast<To>('!');
    uint32_t state = 1;

    for (size_t round = 0; round < 300; ++round)
    {
        // exactly as large as the text, so that reading past the end is caught
        const std::basic_string<From> text = random_text<From>(state, round % 50);
        const std::vector<From> src(text.begin(), text.end());
        const From* const first = src.data();
        const From* const last = first + src.size();

        std::vector<To> expected;
        std::vector<size_t> src_ends{ 0 }; // after each character
        std::vector<size_t> dst_ends{ 0 };
        std::vector<size_t> replaced{ 0 };

        for (const From* p = first; p != last;)
        {
            utf::code_point c{};
            utf::utf_traits<From>::decode(p, last, c);

            To b[4];
            To* const end = str::transcode_char(p, last, b, replacement);
            expected.insert(expected.end(), b, end);
            src_ends.push_back(static_cast<size_t>(p - first));
            dst_ends.push_back(expected.size());
            replaced.push_back(replaced.back() + !utf::is_valid_codepoint(c));
        }

        VX_CHECK(str::transcode_size<To>(first, src.size()) == expected.size());
        VX_CHECK(str::transcode_size<To>(text.begin(), text.end()) == expected.size());

        for (size_t size = 0; size <= expected.size() + 12; ++size)
        {
            std::vector<To> dst(size + 8, guard);
            const auto r = str::transcode(first, src.size(), dst.data(), size, replacement);

            size_t n = 0; // characters that fit
            while (n + 1 < dst_ends.size() && dst_ends[n + 1] <= size)
            {
                ++n;
            }

            VX_CHECK(r.src_end == first + src_ends[n]);
            VX_CHECK(r.dst_end == dst.data() + dst_ends[n]);
            VX_CHECK(r.complete == (r.src_end == last));
            VX_CHECK(r.replaced == replaced[n]);
            VX_CHECK(std::equal(dst.data(), dst.data() + dst_ends[n], expected.data()));
            VX_CHECK(std::count(dst.begin() + static_cast<ptrdiff_t>(size), dst.end(), guard) == 8);
        }

        // the unbounded form must not write one unit more
        std::vector<To> dst(expected.size() + 8, guard);
        VX_CHECK(str::transcode<To>(first, last, dst.data(), replacement) == dst.data() + expected.size());
        VX_CHECK(std::equal(expected.begin(), expected.end(), dst.begin()));
        VX_CHECK(std::count(dst.begin() + static_cast<ptrdiff_t>(expected.size()), dst.end(), guard) == 8);

        // not contiguous
        const std::list<From> list(src.begin(), src.end());
        std::vector<To> appended;
        str::transcode<To>(list.begin(), list.end(), std::back_inserter(appended), replacement);
        VX_CHECK(appended == expected);
        VX_CHECK(str::transcode_size<To>(list.begin(), list.end()) == expected.size());
    }
}

template <typename From>
static void test_fast_paths_from()
{
    test_fast_paths<From, char>();
    test_fast_paths<From, wchar_t>();
    test_fast_paths<From, char16_t>();
    test_fast_paths<From, char32_t>();
}

VX_TEST_CASE(transcode_fast_paths)
{
    test_fast_paths_from<char>();
    test_fast_paths_from<wchar_t>();
    test_fast_paths_from<char16_t>();
    test_fast_paths_from<char32_t>();
}

VX_TEST_CASE(transcode_own_string_iterators)
{
    const str::basic_string<char> src("plenty of ascii \xC3\xA9 and more of it");
    const std::u16string expected = u"plenty of ascii \u00E9 and more of it";

    str::basic_string<char16_t> dst;
    VX_CHECK(dst.resize(expected.size()));
    const auto end = str::transcode<char16_t>(src.begin(), src.end(), dst.begin());

    VX_CHECK(end == dst.end());
    VX_CHECK(std::u16string(dst.data(), dst.size()) == expected);
    VX_CHECK(str::transcode_size<char16_t>(src.begin(), src.end()) == expected.size());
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
//=============================================================================
// string_cast
//=============================================================================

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
}

// Well-formed text survives a round trip through every encoding pair.
template <typename From, typename To>
static void test_round_trip(const std::basic_string<From>& from, const std::basic_string<To>& to)
{
    VX_CHECK(str::string_cast<std::basic_string<To>>(from).value() == to);
    VX_CHECK(str::string_cast<std::basic_string<To>>(std::basic_string_view<From>(from)).value() == to);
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

    VX_CHECK(str::string_cast<std::string>(std::u16string()).value().empty());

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

} // namespace test
} // namespace vx

int main()
{
    return VX_RUN_TESTS();
}
