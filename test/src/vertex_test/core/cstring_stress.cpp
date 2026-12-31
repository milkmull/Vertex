#include <vector>

#include "vertex/core/string/cstring.hpp"
#include "vertex_test/core/string_test_common.hpp"

// cstring.hpp at every length and starting alignment. Buffers end exactly at the
// last character the function may touch, so sanitizers can catch over-reads.

namespace vx {
namespace test {

constexpr size_t max_len = 70;
constexpr size_t max_align = 16;

// `len` non-zero characters starting `align` into the buffer, then a null.
template <typename C>
static std::vector<C> make(const size_t align, const size_t len)
{
    std::vector<C> buf(align + len + 1, C('#'));
    for (size_t i = 0; i < len; ++i)
    {
        buf[align + i] = static_cast<C>('a' + i % 23);
    }
    buf[align + len] = C();
    return buf;
}

static int sign(const int v)
{
    return (v > 0) - (v < 0);
}

template <typename C>
static void test_length_and_find()
{
    for (size_t align = 0; align < max_align; ++align)
    {
        for (size_t len = 0; len <= max_len; ++len)
        {
            auto buf = make<C>(align, len);
            C* const s = buf.data() + align;

            VX_CHECK(str::length(s) == len);
            VX_CHECK(str::find_char(s, C()) == s + len);
            VX_CHECK(str::find_char(s, C('!')) == nullptr);
            VX_CHECK(str::find_n(s, len, C()) == nullptr);
            VX_CHECK(str::find_n(s, len + 1, C()) == s + len);
            VX_CHECK(str::find_n(s, len, C('!')) == nullptr);

            for (size_t at = 0; at < len; ++at)
            {
                const C saved = s[at];
                s[at] = C('!');
                VX_CHECK(str::find_char(s, C('!')) == s + at);
                VX_CHECK(str::find_n(s, len, C('!')) == s + at);
                VX_CHECK(str::find_n(s, at, C('!')) == nullptr);
                s[at] = saved;
            }
        }
    }
}

template <typename C>
static void test_compare()
{
    for (size_t align = 0; align < max_align; ++align)
    {
        for (size_t len = 0; len <= max_len; ++len)
        {
            auto left = make<C>(align, len);
            auto right = make<C>((align * 7) % max_align, len);
            C* const a = left.data() + align;
            C* const b = right.data() + (align * 7) % max_align;

            VX_CHECK(str::compare(a, b) == 0);
            VX_CHECK(str::compare_n(a, b, len) == 0);
            VX_CHECK(str::compare_n(a, b, len + 1) == 0);

            for (size_t at = 0; at < len; ++at)
            {
                const C saved = b[at];
                b[at] = C('~'); // above every filler character
                VX_CHECK(sign(str::compare(a, b)) == -1);
                VX_CHECK(sign(str::compare(b, a)) == 1);
                VX_CHECK(sign(str::compare_n(a, b, len)) == -1);
                VX_CHECK(str::compare_n(a, b, at) == 0);
                b[at] = C(); // shorter string
                VX_CHECK(sign(str::compare(a, b)) == 1);
                b[at] = saved;
            }
        }
    }
}

// compare_n stops at a null; the sized compare does not
template <typename C>
static void test_compare_past_null()
{
    const C a[] = { C('a'), C(), C('b') };
    const C b[] = { C('a'), C(), C('c') };
    VX_CHECK(str::compare_n(a, b, 3) == 0);
    VX_CHECK(str::compare(a, 3, b, 3) == -1);
}

template <typename C>
static void test_copy_and_fill()
{
    for (size_t align = 0; align < max_align; ++align)
    {
        for (size_t len = 0; len <= max_len; ++len)
        {
            auto src = make<C>(align, len);
            const C* const s = src.data() + align;

            // copy writes the terminator and nothing after it
            std::vector<C> dst(align + len + 1, C('#'));
            VX_CHECK(str::copy(dst.data() + align, s) == dst.data() + align);
            VX_CHECK(str::compare(dst.data() + align, len + 1, s, len + 1) == 0);
            VX_CHECK(align == 0 || dst[align - 1] == C('#'));

            std::vector<C> part(align + len + 2, C('#'));
            str::copy_n(part.data() + align, s, len);
            VX_CHECK(str::compare(part.data() + align, len, s, len) == 0);

            std::vector<C> filled(align + len + 1, C('#'));
            str::fill_n(filled.data() + align, len, C('z'));
            VX_CHECK(str::find_n(filled.data() + align, len, C('#')) == nullptr);
            VX_CHECK(filled[align + len] == C('#'));
        }
    }
}

VX_TEST_CASE(stress_length_and_find) { VX_TEST_FOR_ALL_CHARS(test_length_and_find); }
VX_TEST_CASE(stress_compare) { VX_TEST_FOR_ALL_CHARS(test_compare); }
VX_TEST_CASE(stress_compare_past_null) { VX_TEST_FOR_ALL_CHARS(test_compare_past_null); }
VX_TEST_CASE(stress_copy_and_fill) { VX_TEST_FOR_ALL_CHARS(test_copy_and_fill); }

} // namespace test
} // namespace vx

int main()
{
    return VX_RUN_TESTS();
}
