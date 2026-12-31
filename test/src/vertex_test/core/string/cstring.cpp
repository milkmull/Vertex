#include <vector>
#include <cstddef>
#include <type_traits>
#include <utility>

#include "vertex/config/feature_detection.hpp"
#include "vertex/core/string/cstring.hpp"
#include "vertex_test/core/string/test_common.hpp"
#include "vertex_test/test.hpp"

namespace {

using namespace vx;

//=========================================================================
// helpers
//=========================================================================

// Each literal exists in every character type: lit::get(C{}) returns const C*.
#if VX_HAVE_STD_CHAR8_T
    #define VX_TEST_LIT_U8(text) \
        static constexpr const char8_t* get(char8_t) \
        { return u8##text; }
#else
    #define VX_TEST_LIT_U8(text)
#endif

#define VX_TEST_DEFINE_LIT(name, text) \
    struct name \
    { \
        static constexpr const char* get(char) \
        { return text; } \
        static constexpr const wchar_t* get(wchar_t) \
        { return L##text; } \
        static constexpr const char16_t* get(char16_t) \
        { return u##text; } \
        static constexpr const char32_t* get(char32_t) \
        { return U##text; } \
        VX_TEST_LIT_U8(text) \
    }

VX_TEST_DEFINE_LIT(lit_empty, "");
VX_TEST_DEFINE_LIT(lit_abc, "abc");
VX_TEST_DEFINE_LIT(lit_abd, "abd");
VX_TEST_DEFINE_LIT(lit_abcd, "abcd");
VX_TEST_DEFINE_LIT(lit_hello, "hello");

// Early-return check for the constexpr scenarios; the id says which one failed.
#define VX_TEST_CHK(id, ...) \
    do \
    { \
        if (!(__VA_ARGS__)) \
        { \
            return id; \
        } \
    } while (0)

template <typename C>
constexpr C ch(const int c)
{
    return static_cast<C>(c);
}

// A value that does not fit in a byte on wide types (so a byte-wise backend
// would get it wrong). Plain 'A' for 1-byte types.
template <typename C>
constexpr C wide_char()
{
    return static_cast<C>(sizeof(C) >= 4 ? 0x10241 : sizeof(C) == 2 ? 0x1241
                                                                    : 'A');
}

// A value whose low byte is zero on wide types ('B' for 1-byte types).
template <typename C>
constexpr C low_zero()
{
    return static_cast<C>(sizeof(C) >= 2 ? 0x0100 : 'B');
}

// Background value for the boundary loops.
template <typename C>
constexpr C filler()
{
    return static_cast<C>(sizeof(C) >= 2 ? 0x1278 : 'x');
}

// i-th distinct value
template <typename C>
constexpr C seq(const size_t i)
{
    return static_cast<C>((sizeof(C) >= 2 ? 0x1200 : 0x20) + i);
}

template <typename C>
constexpr bool eq(const C* a, const C* b)
{
    while (*a && *a == *b)
    {
        ++a;
        ++b;
    }
    return *a == *b;
}

template <typename C, size_t N>
constexpr void fill(C (&a)[N], const C v)
{
    for (size_t i = 0; i < N; ++i)
    {
        a[i] = v;
    }
}

const char* type_name(char)
{ return "char"; }
const char* type_name(wchar_t)
{ return "wchar_t"; }
const char* type_name(char16_t)
{ return "char16_t"; }
const char* type_name(char32_t)
{ return "char32_t"; }
#if VX_HAVE_STD_CHAR8_T
const char* type_name(char8_t)
{ return "char8_t"; }
#endif

template <typename C>
void run_scenario(const char* name, int (*fn)())
{
    const int r = fn();
    if (r != 0)
    {
        VX_MESSAGE("  %s<%s> failed at check %d", name, type_name(C{}), r);
    }
    VX_CHECK(r == 0);
}

#if VX_HAVE_STD_CHAR8_T
    #define VX_TEST_RUN_CHAR8(fn)    run_scenario<char8_t>(#fn, fn<char8_t>);
    #define VX_TEST_STATIC_CHAR8(fn) VX_STATIC_CHECK(fn<char8_t>() == 0);
#else
    #define VX_TEST_RUN_CHAR8(fn)
    #define VX_TEST_STATIC_CHAR8(fn)
#endif

#define VX_TEST_RUN_ALL(fn) \
    do \
    { \
        run_scenario<char>(#fn, fn<char>); \
        run_scenario<wchar_t>(#fn, fn<wchar_t>); \
        run_scenario<char16_t>(#fn, fn<char16_t>); \
        run_scenario<char32_t>(#fn, fn<char32_t>); \
        VX_TEST_RUN_CHAR8(fn) \
    } while (0)

#define VX_TEST_STATIC_ALL(fn) \
    VX_TEST_STATIC_CHAR8(fn) \
    VX_STATIC_CHECK(fn<char>() == 0); \
    VX_STATIC_CHECK(fn<wchar_t>() == 0); \
    VX_STATIC_CHECK(fn<char16_t>() == 0); \
    VX_STATIC_CHECK(fn<char32_t>() == 0)

//=========================================================================
// signatures: return types and noexcept for every overload
//=========================================================================

template <typename C>
constexpr int signatures_scenario()
{
    using cp = const C*;
    using p = C*;

    VX_TEST_CHK(1, (std::is_same<decltype(str::compare(std::declval<cp>(), std::declval<cp>())), int>::value));
    VX_TEST_CHK(2, (std::is_same<decltype(str::compare_n(std::declval<cp>(), std::declval<cp>(), size_t{})), int>::value));
    VX_TEST_CHK(3, (std::is_same<decltype(str::copy(std::declval<p>(), std::declval<cp>())), C*>::value));
    VX_TEST_CHK(4, (std::is_same<decltype(str::copy_n(std::declval<p>(), std::declval<cp>(), size_t{})), C*>::value));
    VX_TEST_CHK(5, (std::is_same<decltype(str::length(std::declval<cp>())), size_t>::value));
    VX_TEST_CHK(6, (std::is_same<decltype(str::fill(std::declval<p>(), C{})), C*>::value));
    VX_TEST_CHK(7, (std::is_same<decltype(str::fill_n(std::declval<p>(), size_t{}, C{})), C*>::value));
    VX_TEST_CHK(8, (std::is_same<decltype(str::find_char(std::declval<cp>(), C{})), cp>::value));
    VX_TEST_CHK(9, (std::is_same<decltype(str::find_n(std::declval<cp>(), size_t{}, C{})), cp>::value));

    VX_TEST_CHK(11, noexcept(str::compare(std::declval<cp>(), std::declval<cp>())));
    VX_TEST_CHK(12, noexcept(str::compare_n(std::declval<cp>(), std::declval<cp>(), size_t{})));
    VX_TEST_CHK(13, noexcept(str::copy(std::declval<p>(), std::declval<cp>())));
    VX_TEST_CHK(14, noexcept(str::copy_n(std::declval<p>(), std::declval<cp>(), size_t{})));
    VX_TEST_CHK(15, noexcept(str::length(std::declval<cp>())));
    VX_TEST_CHK(16, noexcept(str::fill(std::declval<p>(), C{})));
    VX_TEST_CHK(17, noexcept(str::fill_n(std::declval<p>(), size_t{}, C{})));
    VX_TEST_CHK(18, noexcept(str::find_char(std::declval<cp>(), C{})));
    VX_TEST_CHK(19, noexcept(str::find_n(std::declval<cp>(), size_t{}, C{})));
    return 0;
}

VX_TEST_STATIC_ALL(signatures_scenario);

//=========================================================================
// compare / compare_n
//=========================================================================

template <typename C>
constexpr int compare_scenario()
{
    const C* const abc = lit_abc::get(C{});
    const C* const abd = lit_abd::get(C{});
    const C* const abcd = lit_abcd::get(C{});
    const C* const empty = lit_empty::get(C{});

    VX_TEST_CHK(1, str::compare(abc, abc) == 0);
    VX_TEST_CHK(2, str::compare(empty, empty) == 0);
    VX_TEST_CHK(3, str::compare(abc, abd) < 0);
    VX_TEST_CHK(4, str::compare(abd, abc) > 0);
    VX_TEST_CHK(5, str::compare(abc, abcd) < 0); // a prefix sorts first
    VX_TEST_CHK(6, str::compare(abcd, abc) > 0);
    VX_TEST_CHK(7, str::compare(empty, abc) < 0);
    VX_TEST_CHK(8, str::compare(abc, empty) > 0);

    const C same_abc[4] = { ch<C>('a'), ch<C>('b'), ch<C>('c'), C{} };
    VX_TEST_CHK(9, str::compare(abc, same_abc) == 0);

    // a wide value whose low byte is zero must not look like a terminator
    const C lz[2] = { low_zero<C>(), C{} };
    const C none[1] = { C{} };
    VX_TEST_CHK(10, str::compare(lz, none) > 0);
    VX_TEST_CHK(11, str::compare(none, lz) < 0);

    // values that differ only above the low byte
    const C v1[2] = { wide_char<C>(), C{} };
    const C v2[2] = { static_cast<C>(wide_char<C>() + 1), C{} };
    VX_TEST_CHK(12, str::compare(v1, v2) < 0);
    VX_TEST_CHK(13, str::compare(v2, v1) > 0);

    // difference at every position of a long string (vector-width boundaries)
    C x[40] = {};
    C y[40] = {};
    fill(x, filler<C>());
    fill(y, filler<C>());
    x[39] = C{};
    y[39] = C{};
    for (size_t pos = 0; pos < 36; ++pos)
    {
        y[pos] = static_cast<C>(filler<C>() + 1);
        VX_TEST_CHK(14, str::compare(x, y) < 0);
        VX_TEST_CHK(15, str::compare(y, x) > 0);
        y[pos] = filler<C>();
    }
    VX_TEST_CHK(16, str::compare(x, y) == 0);
    return 0;
}

template <typename C>
constexpr int compare_n_scenario()
{
    const C* const abc = lit_abc::get(C{});
    const C* const abd = lit_abd::get(C{});
    const C* const abcd = lit_abcd::get(C{});

    VX_TEST_CHK(1, str::compare_n(abc, abd, 0) == 0); // n == 0 never compares
    VX_TEST_CHK(2, str::compare_n(abc, abd, 2) == 0);
    VX_TEST_CHK(3, str::compare_n(abc, abd, 3) < 0);
    VX_TEST_CHK(4, str::compare_n(abd, abc, 3) > 0);
    VX_TEST_CHK(5, str::compare_n(abc, abc, 4) == 0); // includes the terminator
    VX_TEST_CHK(6, str::compare_n(abc, abcd, 3) == 0);
    VX_TEST_CHK(7, str::compare_n(abc, abcd, 4) < 0);

    const C lz[2] = { low_zero<C>(), C{} };
    const C none[2] = { C{}, C{} };
    VX_TEST_CHK(8, str::compare_n(lz, none, 1) > 0);

    C x[40] = {};
    C y[40] = {};
    fill(x, filler<C>());
    fill(y, filler<C>());
    x[39] = C{};
    y[39] = C{};
    for (size_t pos = 0; pos < 36; ++pos)
    {
        y[pos] = static_cast<C>(filler<C>() + 1);
        VX_TEST_CHK(9, str::compare_n(x, y, pos) == 0); // difference is outside the range
        VX_TEST_CHK(10, str::compare_n(x, y, pos + 1) < 0);
        VX_TEST_CHK(11, str::compare_n(y, x, pos + 1) > 0);
        y[pos] = filler<C>();
    }
    return 0;
}

VX_TEST_STATIC_ALL(compare_scenario);
VX_TEST_STATIC_ALL(compare_n_scenario);

// Strings compare as unsigned values (strcmp semantics): 0xE9 sorts after 'a'.
constexpr int compare_high_char_scenario()
{
    const char hi[2] = { static_cast<char>(0xE9), '\0' };
    const char lo[2] = { 'a', '\0' };
    VX_TEST_CHK(1, str::compare(hi, lo) > 0);
    VX_TEST_CHK(2, str::compare(lo, hi) < 0);
    VX_TEST_CHK(3, str::compare_n(hi, lo, 1) > 0);
    return 0;
}

VX_STATIC_CHECK(compare_high_char_scenario() == 0);

//=========================================================================
// copy / copy_n
//=========================================================================

template <typename C>
constexpr int copy_scenario()
{
    const C z = ch<C>('z');
    const C* const abc = lit_abc::get(C{});
    const C* const empty = lit_empty::get(C{});

    C dst[8] = {};
    fill(dst, z);

    C* r = str::copy(dst, abc);
    VX_TEST_CHK(1, r == dst);
    VX_TEST_CHK(2, eq<C>(dst, abc));
    VX_TEST_CHK(3, dst[3] == C{}); // terminator copied
    VX_TEST_CHK(4, dst[4] == z);   // nothing written past it
    VX_TEST_CHK(5, dst[7] == z);

    fill(dst, z);
    r = str::copy(dst, empty);
    VX_TEST_CHK(6, r == dst);
    VX_TEST_CHK(7, dst[0] == C{});
    VX_TEST_CHK(8, dst[1] == z);

    // wide values, including one with a zero low byte
    const C src[3] = { wide_char<C>(), low_zero<C>(), C{} };
    fill(dst, z);
    str::copy(dst, src);
    VX_TEST_CHK(9, dst[0] == wide_char<C>());
    VX_TEST_CHK(10, dst[1] == low_zero<C>());
    VX_TEST_CHK(11, dst[2] == C{});
    VX_TEST_CHK(12, dst[3] == z);

    // every length across vector boundaries
    C big_src[40] = {};
    C big[40] = {};
    fill(big_src, filler<C>());
    for (size_t len = 0; len < 34; ++len)
    {
        big_src[len] = C{};
        fill(big, z);
        VX_TEST_CHK(13, str::copy(big, big_src) == big);
        for (size_t i = 0; i < len; ++i)
        {
            VX_TEST_CHK(14, big[i] == filler<C>());
        }
        VX_TEST_CHK(15, big[len] == C{});
        VX_TEST_CHK(16, big[len + 1] == z);
        big_src[len] = filler<C>();
    }
    return 0;
}

template <typename C>
constexpr int copy_n_scenario()
{
    const C z = ch<C>('z');

    C src[40] = {};
    for (size_t i = 0; i < 40; ++i)
    {
        src[i] = seq<C>(i);
    }

    C dst[40] = {};
    for (size_t n = 0; n < 34; ++n)
    {
        fill(dst, z);
        VX_TEST_CHK(1, str::copy_n(dst, src, n) == dst);
        for (size_t i = 0; i < 40; ++i)
        {
            if (i < n)
            {
                VX_TEST_CHK(2, dst[i] == src[i]);
            }
            else
            {
                VX_TEST_CHK(3, dst[i] == z); // exactly n elements, no terminator added
            }
        }
    }

    // embedded terminators are copied like any other element
    const C emb[4] = { ch<C>('a'), C{}, ch<C>('b'), ch<C>('c') };
    fill(dst, z);
    str::copy_n(dst, emb, 4);
    VX_TEST_CHK(4, dst[0] == ch<C>('a'));
    VX_TEST_CHK(5, dst[1] == C{});
    VX_TEST_CHK(6, dst[2] == ch<C>('b'));
    VX_TEST_CHK(7, dst[3] == ch<C>('c'));
    VX_TEST_CHK(8, dst[4] == z);

    // wide values survive (catches a missing * sizeof scaling)
    const C wide[2] = { wide_char<C>(), low_zero<C>() };
    fill(dst, z);
    str::copy_n(dst, wide, 2);
    VX_TEST_CHK(9, dst[0] == wide_char<C>());
    VX_TEST_CHK(10, dst[1] == low_zero<C>());
    VX_TEST_CHK(11, dst[2] == z);
    return 0;
}

VX_TEST_STATIC_ALL(copy_scenario);
VX_TEST_STATIC_ALL(copy_n_scenario);

//=========================================================================
// length
//=========================================================================

template <typename C>
constexpr int length_loop(const C f)
{
    C buf[40] = {};
    fill(buf, f);
    buf[39] = C{};

    // terminator at every position, read from several start offsets
    for (size_t off = 0; off < 8; ++off)
    {
        for (size_t n = off; n < 33; ++n)
        {
            buf[n] = C{};
            VX_TEST_CHK(1, str::length(buf + off) == n - off);
            buf[n] = f;
        }
    }
    return 0;
}

template <typename C>
constexpr int length_scenario()
{
    VX_TEST_CHK(1, str::length(lit_empty::get(C{})) == 0);
    VX_TEST_CHK(2, str::length(lit_abc::get(C{})) == 3);
    VX_TEST_CHK(3, str::length(lit_hello::get(C{})) == 5);

    // stops at the first terminator
    const C emb[4] = { ch<C>('a'), C{}, ch<C>('b'), C{} };
    VX_TEST_CHK(4, str::length(emb) == 1);

    // a wide value with a zero low byte is not a terminator
    const C lz[3] = { low_zero<C>(), ch<C>('a'), C{} };
    VX_TEST_CHK(5, str::length(lz) == 2);

    VX_TEST_CHK(6, length_loop<C>(filler<C>()) == 0);
    VX_TEST_CHK(7, length_loop<C>(low_zero<C>()) == 0);
    return 0;
}

VX_TEST_STATIC_ALL(length_scenario);

//=========================================================================
// fill / fill_n
//=========================================================================

template <typename C>
constexpr int fill_scenario()
{
    const C z = ch<C>('z');

    // fills every element before the terminator, returns s
    C buf[8] = {};
    fill(buf, z);
    buf[0] = ch<C>('a');
    buf[1] = ch<C>('b');
    buf[2] = ch<C>('c');
    buf[3] = C{};

    VX_TEST_CHK(1, str::fill(buf, wide_char<C>()) == buf);
    VX_TEST_CHK(2, buf[0] == wide_char<C>());
    VX_TEST_CHK(3, buf[1] == wide_char<C>());
    VX_TEST_CHK(4, buf[2] == wide_char<C>());
    VX_TEST_CHK(5, buf[3] == C{}); // terminator kept
    VX_TEST_CHK(6, buf[4] == z);   // nothing written past it

    // a value with a zero low byte is a real fill value, not a terminator
    str::fill(buf, low_zero<C>());
    VX_TEST_CHK(7, buf[0] == low_zero<C>());
    VX_TEST_CHK(8, buf[2] == low_zero<C>());
    VX_TEST_CHK(9, buf[3] == C{});

    // empty string: nothing to fill
    C empty[3] = { C{}, z, z };
    VX_TEST_CHK(10, str::fill(empty, ch<C>('q')) == empty);
    VX_TEST_CHK(11, empty[0] == C{});
    VX_TEST_CHK(12, empty[1] == z);

    // starts at s, not at the beginning of the buffer
    C mid[6] = { ch<C>('a'), ch<C>('b'), ch<C>('c'), ch<C>('d'), C{}, z };
    VX_TEST_CHK(13, str::fill(mid + 2, ch<C>('q')) == mid + 2);
    VX_TEST_CHK(14, mid[0] == ch<C>('a'));
    VX_TEST_CHK(15, mid[1] == ch<C>('b'));
    VX_TEST_CHK(16, mid[2] == ch<C>('q'));
    VX_TEST_CHK(17, mid[3] == ch<C>('q'));
    VX_TEST_CHK(18, mid[4] == C{});
    VX_TEST_CHK(19, mid[5] == z);

    // every length across vector boundaries
    C big[40] = {};
    for (size_t len = 0; len < 34; ++len)
    {
        fill(big, ch<C>('a'));
        big[len] = C{};
        big[len + 1] = z;
        VX_TEST_CHK(20, str::fill(big, wide_char<C>()) == big);
        for (size_t i = 0; i < len; ++i)
        {
            VX_TEST_CHK(21, big[i] == wide_char<C>());
        }
        VX_TEST_CHK(22, big[len] == C{});
        VX_TEST_CHK(23, big[len + 1] == z);
    }
    return 0;
}

template <typename C>
constexpr int fill_n_loop(const C v)
{
    const C z = ch<C>('z');
    C dst[40] = {};

    for (size_t n = 0; n < 34; ++n)
    {
        fill(dst, z);
        VX_TEST_CHK(1, str::fill_n(dst, n, v) == dst);
        for (size_t i = 0; i < 40; ++i)
        {
            if (i < n)
            {
                VX_TEST_CHK(2, dst[i] == v);
            }
            else
            {
                VX_TEST_CHK(3, dst[i] == z);
            }
        }
    }
    return 0;
}

template <typename C>
constexpr int fill_n_scenario()
{
    VX_TEST_CHK(1, fill_n_loop<C>(wide_char<C>()) == 0);
    VX_TEST_CHK(2, fill_n_loop<C>(ch<C>(0xE9)) == 0); // negative for signed char
    VX_TEST_CHK(3, fill_n_loop<C>(C{}) == 0);
    VX_TEST_CHK(4, fill_n_loop<C>(low_zero<C>()) == 0);
    return 0;
}

//VX_TEST_STATIC_ALL(fill_scenario);
//VX_TEST_STATIC_ALL(fill_n_scenario);

//=========================================================================
// find / find_n
//=========================================================================

template <typename C>
constexpr int find_loop(const C target)
{
    const C f = filler<C>();
    const C absent = static_cast<C>(f + 1);

    C buf[40] = {};
    fill(buf, f);
    buf[36] = C{};

    for (size_t pos = 0; pos < 36; ++pos)
    {
        buf[pos] = target;
        for (size_t off = 0; off < 4; ++off)
        {
            if (pos >= off)
            {
                VX_TEST_CHK(1, str::find_char(buf + off, target) == buf + pos);
            }
        }
        VX_TEST_CHK(2, str::find_char(buf, absent) == nullptr);
        buf[pos] = f;
    }
    return 0;
}

template <typename C>
constexpr int find_scenario()
{
    const C* const abc = lit_abc::get(C{});
    const C* const hello = lit_hello::get(C{});
    const C* const empty = lit_empty::get(C{});

    VX_TEST_CHK(1, str::find_char(abc, ch<C>('a')) == abc);
    VX_TEST_CHK(2, str::find_char(abc, ch<C>('b')) == abc + 1);
    VX_TEST_CHK(3, str::find_char(abc, ch<C>('c')) == abc + 2);
    VX_TEST_CHK(4, str::find_char(abc, ch<C>('d')) == nullptr);
    VX_TEST_CHK(5, str::find_char(hello, ch<C>('l')) == hello + 2); // first occurrence
    VX_TEST_CHK(6, str::find_char(empty, ch<C>('a')) == nullptr);

    // wide values, not confused with their low byte
    const C arr[4] = { ch<C>('a'), low_zero<C>(), wide_char<C>(), C{} };
    VX_TEST_CHK(7, str::find_char(arr, low_zero<C>()) == arr + 1);
    VX_TEST_CHK(8, str::find_char(arr, wide_char<C>()) == arr + 2);
    VX_TEST_CHK(9, str::find_char(arr, ch<C>('Z')) == nullptr);

    VX_TEST_CHK(10, find_loop<C>(wide_char<C>()) == 0);
    VX_TEST_CHK(11, find_loop<C>(low_zero<C>()) == 0);
    return 0;
}

template <typename C>
constexpr int find_n_loop(const C target)
{
    const C f = filler<C>();
    const C absent = static_cast<C>(f + 1);

    C buf[40] = {};
    fill(buf, f); // no terminator: find_n only looks at n elements

    for (size_t pos = 0; pos < 36; ++pos)
    {
        buf[pos] = target;
        VX_TEST_CHK(1, str::find_n(buf, 40, target) == buf + pos);
        VX_TEST_CHK(2, str::find_n(buf, pos, target) == nullptr); // target is just outside
        VX_TEST_CHK(3, str::find_n(buf, pos + 1, target) == buf + pos);
        VX_TEST_CHK(4, str::find_n(buf, 40, absent) == nullptr);
        for (size_t off = 0; off < 4; ++off)
        {
            if (pos >= off)
            {
                VX_TEST_CHK(5, str::find_n(buf + off, 40 - off, target) == buf + pos);
            }
        }
        buf[pos] = f;
    }
    return 0;
}

template <typename C>
constexpr int find_n_scenario()
{
    const C* const hello = lit_hello::get(C{});

    VX_TEST_CHK(1, str::find_n(hello, 5, ch<C>('l')) == hello + 2);
    VX_TEST_CHK(2, str::find_n(hello, 2, ch<C>('l')) == nullptr);
    VX_TEST_CHK(3, str::find_n(hello, 3, ch<C>('l')) == hello + 2);
    VX_TEST_CHK(4, str::find_n(hello, 0, ch<C>('h')) == nullptr);
    VX_TEST_CHK(5, str::find_n(hello, 1, ch<C>('h')) == hello);
    VX_TEST_CHK(6, str::find_n(hello, 5, ch<C>('z')) == nullptr);

    VX_TEST_CHK(7, find_n_loop<C>(wide_char<C>()) == 0);
    VX_TEST_CHK(8, find_n_loop<C>(low_zero<C>()) == 0);
    VX_TEST_CHK(9, find_n_loop<C>(C{}) == 0); // searching for the terminator value itself
    return 0;
}

VX_TEST_STATIC_ALL(find_scenario);
VX_TEST_STATIC_ALL(find_n_scenario);

//=========================================================================
// ranged compare: (a, a_size, b, b_size), nulls are ordinary characters
//=========================================================================

template <typename C>
constexpr int compare_ranged_scenario()
{
    const C a[3] = { ch<C>('a'), C{}, ch<C>('b') };
    const C b[3] = { ch<C>('a'), C{}, ch<C>('c') };

    VX_TEST_CHK(1, str::compare(a, 3, a, 3) == 0);
    VX_TEST_CHK(2, str::compare(a, 3, b, 3) == -1); // differs after a null
    VX_TEST_CHK(3, str::compare(b, 3, a, 3) == 1);
    VX_TEST_CHK(4, str::compare(a, 2, b, 2) == 0);
    VX_TEST_CHK(5, str::compare(a, 2, a, 3) == -1); // a prefix sorts first
    VX_TEST_CHK(6, str::compare(a, 3, a, 2) == 1);
    VX_TEST_CHK(7, str::compare(a, 0, b, 0) == 0);

    const C hi[1] = { ch<C>(0xE9) };
    VX_TEST_CHK(8, str::compare(hi, 1, a, 1) == 1); // char orders as unsigned
    return 0;
}

VX_TEST_STATIC_ALL(compare_ranged_scenario);

//=========================================================================
// semantics that follow the C library (strchr, strncmp, memchr)
//=========================================================================

template <typename C>
constexpr int semantics_scenario()
{
    const C* const abc = lit_abc::get(C{});
    const C* const empty = lit_empty::get(C{});

    // find can locate the terminator, like strchr
    VX_TEST_CHK(1, str::find_char(abc, C{}) == abc + 3);
    VX_TEST_CHK(2, str::find_char(empty, C{}) == empty);

    // compare_n stops at a terminator, like strncmp
    const C a[4] = { ch<C>('a'), ch<C>('b'), C{}, ch<C>('x') };
    const C b[4] = { ch<C>('a'), ch<C>('b'), C{}, ch<C>('y') };
    VX_TEST_CHK(3, str::compare_n(a, b, 4) == 0);

    // find_n does not stop at a terminator, like memchr
    const C emb[4] = { ch<C>('a'), C{}, ch<C>('b'), ch<C>('c') };
    VX_TEST_CHK(4, str::find_n(emb, 4, ch<C>('b')) == emb + 2);
    VX_TEST_CHK(5, str::find_n(emb, 4, ch<C>('c')) == emb + 3);
    VX_TEST_CHK(6, str::find_n(abc, 4, C{}) == abc + 3);
    return 0;
}

VX_TEST_STATIC_ALL(semantics_scenario);

} // namespace

//=========================================================================
// tests (each scenario runs the runtime backend for every character type)
//=========================================================================

VX_TEST_CASE(str_compare)
{
    VX_SECTION("compare");
    VX_TEST_RUN_ALL(compare_scenario);

    VX_SECTION("compare_n");
    VX_TEST_RUN_ALL(compare_n_scenario);

    VX_SECTION("ranged compare");
    VX_TEST_RUN_ALL(compare_ranged_scenario);

    VX_SECTION("char compares as unsigned");
    run_scenario<char>("compare_high_char_scenario", compare_high_char_scenario);
}

VX_TEST_CASE(str_copy)
{
    VX_SECTION("copy");
    VX_TEST_RUN_ALL(copy_scenario);

    VX_SECTION("copy_n");
    VX_TEST_RUN_ALL(copy_n_scenario);
}

VX_TEST_CASE(str_length)
{
    VX_TEST_RUN_ALL(length_scenario);
}

VX_TEST_CASE(str_fill)
{
    VX_SECTION("fill");
    VX_TEST_RUN_ALL(fill_scenario);

    VX_SECTION("fill_n");
    VX_TEST_RUN_ALL(fill_n_scenario);
}

VX_TEST_CASE(str_find)
{
    VX_SECTION("find");
    VX_TEST_RUN_ALL(find_scenario);

    VX_SECTION("find_n");
    VX_TEST_RUN_ALL(find_n_scenario);
}

VX_TEST_CASE(str_semantics)
{
    VX_TEST_RUN_ALL(semantics_scenario);
}

namespace vx {
namespace test {

//=============================================================================
// every length and starting alignment
//=============================================================================

// Buffers end exactly at the last character the function may touch, so
// sanitizers can catch over-reads.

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
VX_TEST_CASE(stress_copy_and_fill) { VX_TEST_FOR_ALL_CHARS(test_copy_and_fill); }

} // namespace test
} // namespace vx

int main(int argc, char** argv)
{
    return VX_RUN_TESTS(argc, argv);
}
