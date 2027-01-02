#include <list>
#include <type_traits>

#include "vertex/std/string/static_string.hpp"
#include "vertex/std/string/string.hpp"
#include "vertex_test/base/string/test_common.hpp"
#include "vertex_test/std/string/range_cases.hpp"

namespace vx {
namespace test {

//=========================================================================
// helpers
//=========================================================================

template <typename C, size_t N = 32>
using sstring = str::basic_static_string<C, N>;

// Matches the expected characters (embedded nulls kept), with the terminator in place.
template <typename S, size_t N>
static bool is(const S& s, const char (&expected)[N])
{
    using C = typename S::value_type;
    if (s.size() != N - 1 || s.data()[s.size()] != C())
    {
        return false;
    }
    for (size_t i = 0; i + 1 < N; ++i)
    {
        if (s[i] != static_cast<C>(static_cast<unsigned char>(expected[i])))
        {
            return false;
        }
    }
    return true;
}

static int sign(int x)
{
    return (x > 0) - (x < 0);
}

static_assert(std::is_trivially_copyable<str::basic_static_string<char, 8>>::value, "");
static_assert(std::is_trivially_destructible<str::basic_static_string<char, 8>>::value, "");
static_assert(sizeof(static_string<14>) == 16, "");

//=========================================================================
// construction
//=========================================================================

template <typename C>
static void test_construct()
{
    using S = sstring<C>;
    const auto abc = widen<C>("abc\0def");

    S empty;
    VX_CHECK(is(empty, ""));
    VX_CHECK(empty.empty() && !empty.full());
    VX_CHECK(empty.capacity() == 32);

    S from_ptr(abc.c_str());
    VX_CHECK(is(from_ptr, "abc"));
    S from_range(abc.data(), abc.size());
    VX_CHECK(is(from_range, "abc\0def"));

    S filled(size_t(5), C('x'));
    VX_CHECK(is(filled, "xxxxx"));

    S init{ C('h'), C('i') };
    VX_CHECK(is(init, "hi"));

    const std::list<C> list(abc.begin(), abc.end());
    S from_list(list.begin(), list.end());
    VX_CHECK(is(from_list, "abc\0def"));

    S copy(from_range);
    VX_CHECK(is(copy, "abc\0def"));
    S moved(vx::move(copy));
    VX_CHECK(is(moved, "abc\0def"));

    const str::basic_string_view<C> view = from_range;
    S from_view(view);
    VX_CHECK(is(from_view, "abc\0def"));
    S sub(view, size_t(4), size_t(2));
    VX_CHECK(is(sub, "de"));

    const str::basic_string<C> dynamic(abc.data(), abc.size());
    S from_string(dynamic);
    VX_CHECK(is(from_string, "abc\0def"));

    sstring<C, 4> narrow(widen<C>("wxyz").c_str());
    VX_CHECK(narrow.full());
    S wider(narrow);
    VX_CHECK(is(wider, "wxyz"));

    // and back to the dynamic string
    const str::basic_string<C> back(narrow);
    VX_CHECK(is(back, "wxyz"));

    VX_CHECK((!sstring<C, 3>::create(widen<C>("wxyz").c_str())));
    VX_CHECK((!sstring<C, 3>::create(size_t(4), C('a'))));
    const auto made = sstring<C, 3>::create(widen<C>("ab").c_str());
    VX_CHECK(made && is(made.value(), "ab"));
}

VX_TEST_CASE(static_string_construct)
{
    VX_TEST_FOR_ALL_CHARS(test_construct);
}

//=========================================================================
// modifiers
//=========================================================================

// each case starts from "abcdef"
template <typename C>
static void test_modifiers()
{
    using S = sstring<C>;
    const auto abc = widen<C>("abcdef");
    const auto xy = widen<C>("XY");
    const S wxyz(widen<C>("WXYZ").c_str());
    const std::list<C> list(xy.begin(), xy.end());

#define CASE(expr, expected) \
    { \
        S s(abc.c_str()); \
        VX_CHECK(expr); \
        VX_CHECK(is(s, expected)); \
    }
#define RUN(statement, expected) \
    { \
        S s(abc.c_str()); \
        statement; \
        VX_CHECK(is(s, expected)); \
    }

    CASE(s.assign(xy.c_str()), "XY")
    CASE(s.assign(size_t(3), C('z')), "zzz")
    CASE(s.assign(C('q')), "q")
    CASE(s.assign(wxyz, 1, 2), "XY")
    CASE(s.push_back(C('X')), "abcdefX")
    CASE(s.append(xy.c_str()), "abcdefXY")
    CASE(s.append(xy.data(), size_t(1)), "abcdefX")
    CASE(s.append(size_t(2), C('z')), "abcdefzz")
    CASE(s.append(list.begin(), list.end()), "abcdefXY")
    CASE(s.append(wxyz, 2), "abcdefYZ")
    CASE(s.insert(size_t(0), xy.c_str()), "XYabcdef")
    CASE(s.insert(size_t(6), xy.c_str()), "abcdefXY")
    CASE(s.insert(size_t(3), C('Q')), "abcQdef")
    CASE(s.insert(size_t(2), size_t(3), C('z')), "abzzzcdef")
    CASE(s.insert(size_t(1), list.begin(), list.end()), "aXYbcdef")
    CASE(s.insert(size_t(2), wxyz, size_t(1), size_t(2)), "abXYcdef")
    CASE(s.erase(size_t(2), size_t(2)), "abef")
    CASE(s.erase(size_t(2)), "ab")
    CASE(s.erase(size_t(6)), "abcdef")
    CASE(s.erase(size_t(0), size_t(0)), "abcdef")
    CASE(s.erase(), "")
    CASE(s.replace(size_t(1), size_t(2), xy.c_str()), "aXYdef")
    CASE(s.replace(size_t(1), size_t(2), wxyz), "aWXYZdef")
    CASE(s.replace(size_t(1), size_t(4), xy.data(), size_t(1)), "aXf")
    CASE(s.replace(size_t(4), size_t(99), wxyz), "abcdWXYZ")
    CASE(s.replace(size_t(6), size_t(0), xy.c_str()), "abcdefXY")
    CASE(s.replace(size_t(0), size_t(6), xy.data(), size_t(0)), "")
    CASE(s.replace(size_t(2), size_t(2), size_t(3), C('z')), "abzzzef")
    CASE(s.resize(3), "abc")
    CASE(s.grow_for_overwrite(6), "abcdef")
    CASE(s.resize(8, C('z')), "abcdefzz")

    RUN(s.pop_back(), "abcde")
    RUN(s.shrink(3), "abc")
    RUN(s.shrink(6), "abcdef")
    RUN(s.clear(), "")
    RUN(s += C('X'), "abcdefX")
    RUN(s += xy.c_str(), "abcdefXY")
    RUN(s += wxyz, "abcdefWXYZ")
    RUN(s = xy.c_str(), "XY")
    RUN(s = wxyz, "WXYZ")
    RUN(s.erase(s.begin() + 1), "acdef")
    RUN(s.erase(s.begin() + 1, s.begin() + 4), "aef")
    RUN(s.insert(s.begin() + 1, C('Q')), "aQbcdef")
    RUN(s.insert(s.begin() + 1, list.begin(), list.end()), "aXYbcdef")
    RUN(s.replace(s.begin() + 1, s.begin() + 3, list.begin(), list.end()), "aXYdef")
    RUN(s.replace(s.begin() + 1, s.begin() + 3, wxyz), "aWXYZdef")

#undef CASE
#undef RUN
}

VX_TEST_CASE(static_string_modifiers)
{
    VX_TEST_FOR_ALL_CHARS(test_modifiers);
}

//=========================================================================
// modifying a string with its own characters
//=========================================================================

template <typename C>
static void test_self_aliasing()
{
    using S = sstring<C>;

#define CASE(expr, expected) \
    { \
        S s(widen<C>("0123456789").c_str()); \
        VX_CHECK(expr); \
        VX_CHECK(is(s, expected)); \
    }

    // source before, across and after the edit point
    CASE(s.insert(size_t(0), s.data() + 2, size_t(3)), "2340123456789")
    CASE(s.insert(size_t(10), s.data(), size_t(4)), "01234567890123")
    CASE(s.insert(size_t(4), s.data() + 2, size_t(5)), "012323456456789")
    CASE(s.insert(size_t(2), s.data() + 6, size_t(3)), "0167823456789")
    CASE(s.insert(size_t(8), s.data() + 1, size_t(3)), "0123456712389")
    CASE(s.insert(size_t(5), s), "01234012345678956789")
    CASE(s.insert(size_t(3), s.c_str() + 8), "012893456789")
    CASE(s.replace(size_t(4), size_t(3), s.data() + 2, size_t(5)), "012323456789")
    CASE(s.replace(size_t(2), size_t(3), s.data() + 6, size_t(2)), "016756789")
    CASE(s.replace(size_t(5), size_t(3), s.data(), size_t(3)), "0123401289")
    CASE(s.replace(size_t(1), size_t(3), s.data(), size_t(10)), "00123456789456789")
    CASE(s.replace(size_t(8), size_t(3), s.data() + 3, size_t(4)), "012345673456")
    CASE(s.replace(size_t(2), size_t(6), s.data() + 4, size_t(2)), "014589")
    CASE(s.append(s.data() + 3, size_t(4)), "01234567893456")
    CASE(s.append(s), "01234567890123456789")
    CASE(s.append(s.data() + 9, size_t(2)), "01234567899\0")
    CASE(s.push_back(s[1]), "01234567891")
    CASE(s.assign(s.data() + 2, size_t(5)), "23456")
    CASE(s.assign(s.begin() + 1, s.begin() + 4), "123")
    CASE(s.assign(s.rbegin(), s.rend()), "9876543210")
    CASE(s.append(s.rbegin(), s.rend()), "01234567899876543210")

#undef CASE

    S s(widen<C>("abc").c_str());
    VX_WARNING_PUSH()
    VX_WARNING_DISABLE_CLANG("-Wself-assign-overloaded")
    s = s;
    VX_WARNING_POP()
    VX_CHECK(is(s, "abc"));
    swap(s, s);
    VX_CHECK(is(s, "abc"));
}

VX_TEST_CASE(static_string_self_aliasing)
{
    VX_TEST_FOR_ALL_CHARS(test_self_aliasing);
}

//=========================================================================
// errors
//=========================================================================

// every failed edit leaves the string as it was
template <typename C>
static void test_overflow()
{
    using S = sstring<C, 6>;
    const auto big = widen<C>("1234567");
    const auto two = widen<C>("12");
    const std::list<C> list(two.begin(), two.end());

#define FAILS(expr) \
    VX_CHECK(!(expr)); \
    VX_CHECK(is(s, "abcde"))

    S s(widen<C>("abcde").c_str());
    FAILS(s.assign(big.c_str()));
    FAILS(s.assign(size_t(7), C('x')));
    FAILS(s.append(two.c_str()));
    FAILS(s.append(size_t(2), C('x')));
    FAILS(s.append(list.begin(), list.end()));
    FAILS(s.append(s));
    FAILS(s.insert(size_t(1), two.c_str()));
    FAILS(s.insert(size_t(1), size_t(2), C('x')));
    FAILS(s.replace(size_t(1), size_t(1), big.c_str()));
    FAILS(s.replace(size_t(1), size_t(0), s));
    FAILS(s.resize(7));
    FAILS(s.grow_for_overwrite(7));
    FAILS(s.reserve(7));

#undef FAILS

    // exactly filling is fine
    VX_CHECK(s.push_back(C('f')));
    VX_CHECK(s.full());
    VX_CHECK(!s.push_back(C('g')));
    VX_CHECK(is(s, "abcdef"));
    VX_CHECK(s.replace(size_t(0), size_t(2), two.c_str()));
    VX_CHECK(is(s, "12cdef"));
}

VX_TEST_CASE(static_string_overflow)
{
    VX_TEST_FOR_ALL_CHARS(test_overflow);
}

VX_TEST_CASE(static_string_range_errors)
{
    static_string<8> s("abc");
    VX_CHECK(!s.insert(size_t(4), "x"));
    VX_CHECK(!s.replace(size_t(4), size_t(0), "x"));
    VX_CHECK(!s.erase(size_t(4)));
    VX_CHECK(!s.append(s, 4));
    VX_CHECK(s.at(2).value() == 'c');
    VX_CHECK(s.at(3).error() == err::out_of_range);
    VX_CHECK(is(s, "abc"));

    char out[4]{};
    VX_CHECK(s.copy(out, 4, 4) == 0);
    VX_CHECK(s.copy(out, 10, 1) == 2);
    VX_CHECK(out[0] == 'b' && out[1] == 'c' && out[2] == '\0');
    VX_CHECK(is(s.substr(1), "bc"));
    VX_CHECK(is(s.substr(4), ""));
    VX_CHECK(s.view(4).empty());
}

//=========================================================================
// comparison, search and operators
//=========================================================================

template <typename C>
static void test_compare_and_operators()
{
    using S = sstring<C>;
    const auto make = [](const auto& literal)
    {
        const auto wide = widen<C>(literal);
        return S(wide.data(), wide.size());
    };

    const auto check = [](const auto& a, const auto& b, int expected)
    {
        return (a == b) == (expected == 0) && (a != b) == (expected != 0) && (a < b) == (expected < 0) && (a <= b) == (expected <= 0) && (a > b) == (expected > 0) && (a >= b) == (expected >= 0);
    };

    VX_CHECK(check(make(""), make(""), 0));
    VX_CHECK(check(make(""), make("a"), -1));
    VX_CHECK(check(make("ab"), make("ab"), 0));
    VX_CHECK(check(make("a"), make("ab"), -1));
    VX_CHECK(check(make("b"), make("ab"), 1));
    VX_CHECK(check(make("a"), make("a\0b"), -1));
    VX_CHECK(check(make("\x80"), make("a"), 1));
    VX_CHECK(sign(make("abc").compare(make("abd"))) == -1);

    const auto literal = widen<C>("ab");
    const S s = make("ab");

    // against pointers, a different capacity, views and the dynamic string
    VX_CHECK(check(s, literal.c_str(), 0));
    VX_CHECK(check(literal.c_str(), s, 0));
    VX_CHECK(check(s, sstring<C, 4>(literal.c_str()), 0));
    VX_CHECK(check(s, str::basic_string_view<C>(literal.c_str()), 0));
    VX_CHECK(check(str::basic_string_view<C>(literal.c_str()), s, 0));
    VX_CHECK(check(s, str::basic_string<C>(literal.c_str()), 0));
    VX_CHECK(check(str::basic_string<C>(literal.c_str()), s, 0));

    VX_CHECK(is(s + make("cd"), "abcd"));
    VX_CHECK(is(s + C('c'), "abc"));
    VX_CHECK(is(C('c') + s, "cab"));
    VX_CHECK(is(s + widen<C>("cd").c_str(), "abcd"));
    VX_CHECK(is(widen<C>("cd").c_str() + s, "cdab"));
    VX_CHECK(is(s + sstring<C, 4>(widen<C>("cd").c_str()), "abcd"));
}

VX_TEST_CASE(static_string_compare_and_operators)
{
    VX_TEST_FOR_ALL_CHARS(test_compare_and_operators);
}

// expected positions in "abracadabra"
template <typename C>
static void test_search()
{
    using S = sstring<C>;
    const S s(widen<C>("abracadabra").c_str());
    const auto w = [](const auto& literal)
    { return S(widen<C>(literal).c_str()); };
    constexpr auto npos = S::npos;

    VX_CHECK(s.find(w("abra"), 1) == 7);
    VX_CHECK(s.find(w("zz")) == npos);
    VX_CHECK(s.find(C('r'), 3) == 9);
    VX_CHECK(s.find(widen<C>("cad").c_str()) == 4);
    VX_CHECK(s.rfind(w("abra")) == 7);
    VX_CHECK(s.rfind(C('r'), 8) == 2);
    VX_CHECK(s.find_first_of(w("cd")) == 4);
    VX_CHECK(s.find_last_of(w("cd")) == 6);
    VX_CHECK(s.find_first_not_of(w("ab")) == 2);
    VX_CHECK(s.find_last_not_of(C('a')) == 9);
    VX_CHECK(s.contains(w("cad")));
    VX_CHECK(!s.contains(C('z')));
}

VX_TEST_CASE(static_string_search)
{
    VX_TEST_FOR_ALL_CHARS(test_search);
}

//=========================================================================

VX_TEST_CASE(static_string_ranges)
{
    check_ranges<str::basic_static_string<char, 64>>();
}

} // namespace test
} // namespace vx

int main()
{
    return VX_RUN_TESTS();
}
