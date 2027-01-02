#include <cstdlib>
#include <list>

#include "vertex/std/string/string.hpp"
#include "vertex_test/base/string/test_common.hpp"
#include "vertex_test/std/string/range_cases.hpp"

namespace vx {
namespace test {

//=========================================================================
// helpers
//=========================================================================

template <typename C>
using string_t = str::basic_string<C>;

// Matches the expected characters (embedded nulls kept), with the terminator in place.
template <typename S, size_t N>
static bool is(const S& s, const char (&expected)[N])
{
    using C = typename S::value_type;
    if (s.size() != N - 1 || s.capacity() < s.size() || s.data()[s.size()] != C())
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

static int g_allocations_left = 0;

template <typename T>
struct limited_allocator
{
    using value_type = T;

    T* allocate(size_t n) noexcept
    {
        if (g_allocations_left <= 0)
        {
            return nullptr;
        }
        --g_allocations_left;
        return static_cast<T*>(std::malloc(n * sizeof(T)));
    }

    void deallocate(T* p, size_t) noexcept
    {
        std::free(p);
    }
};

//=========================================================================
// construction and assignment
//=========================================================================

template <typename C>
static void test_construct()
{
    using S = string_t<C>;
    const auto abc = widen<C>("abc\0def"); // embedded null

    S empty;
    VX_CHECK(is(empty, ""));
    VX_CHECK(empty.capacity() == 0);
    VX_CHECK(empty.c_str()[0] == C());

    S from_ptr(abc.c_str());
    VX_CHECK(is(from_ptr, "abc"));
    S from_range(abc.data(), abc.size());
    VX_CHECK(is(from_range, "abc\0def"));
    VX_CHECK(from_range.capacity() == abc.size());

    S filled(size_t(5), C('x'));
    VX_CHECK(is(filled, "xxxxx"));

    S init{ C('h'), C('i') };
    VX_CHECK(is(init, "hi"));

    const std::list<C> list(abc.begin(), abc.end());
    S from_list(list.begin(), list.end());
    VX_CHECK(is(from_list, "abc\0def"));

    S sub(from_range, size_t(4), size_t(2));
    VX_CHECK(is(sub, "de"));

    S copy(from_range);
    VX_CHECK(is(copy, "abc\0def"));
    VX_CHECK(copy.data() != from_range.data());

    const C* const buffer = copy.data();
    S moved(vx::move(copy));
    VX_CHECK(moved.data() == buffer);
    VX_CHECK(is(copy, ""));
}

VX_TEST_CASE(string_construct)
{
    VX_TEST_FOR_ALL_CHARS(test_construct);
}

template <typename C>
static void test_assign()
{
    using S = string_t<C>;
    S s(widen<C>("hello world").c_str());

    VX_CHECK(s.assign(widen<C>("abc").c_str()));
    VX_CHECK(is(s, "abc"));
    VX_CHECK(s.assign(size_t(20), C('z')));
    VX_CHECK(is(s, "zzzzzzzzzzzzzzzzzzzz"));
    VX_CHECK(s.assign(C('q')));
    VX_CHECK(is(s, "q"));

    s = widen<C>("0123456789").c_str();

    // from itself
    VX_CHECK(s.assign(s.data() + 2, size_t(5)));
    VX_CHECK(is(s, "23456"));
    S& self = s;
    s = self;
    VX_CHECK(is(s, "23456"));
    VX_CHECK(s.assign(s, 1, 3));
    VX_CHECK(is(s, "345"));

    VX_CHECK(!s.assign(s, 4)); // offset past the end
    VX_CHECK(is(s, "345"));
}

VX_TEST_CASE(string_assign)
{
    VX_TEST_FOR_ALL_CHARS(test_assign);
}

//=========================================================================
// the shared empty buffer
//=========================================================================

// A default string points at a read-only terminator. Anything that does
// nothing must not write to it (a write would crash).
template <typename C>
static void test_empty_is_never_written()
{
    using S = string_t<C>;
    const auto one = widen<C>("x");

    S s;
    s.clear();
    s.pop_back();
    VX_CHECK(s.append(one.data(), size_t(0)));
    VX_CHECK(s.append(size_t(0), C('a')));
    VX_CHECK(s.assign(one.data(), size_t(0)));
    VX_CHECK(s.insert(size_t(0), one.data(), size_t(0)));
    VX_CHECK(s.insert(size_t(0), size_t(0), C('a')));
    VX_CHECK(s.insert_assume_no_alias(size_t(0), one.data(), size_t(0)));
    VX_CHECK(s.replace(size_t(0), size_t(0), one.data(), size_t(0)));
    VX_CHECK(s.replace_assume_no_alias(size_t(0), size_t(0), one.data(), size_t(0)));
    VX_CHECK(s.erase());
    VX_CHECK(s.resize(0));
    VX_CHECK(s.reserve(0));
    VX_CHECK(s.shrink_to_fit());
    s.erase(s.begin(), s.end());
    VX_CHECK(is(s, ""));
    VX_CHECK(s.capacity() == 0);
}

VX_TEST_CASE(string_empty_is_never_written)
{
    VX_TEST_FOR_ALL_CHARS(test_empty_is_never_written);
}

//=========================================================================
// capacity
//=========================================================================

template <typename C>
static void test_capacity()
{
    using S = string_t<C>;
    S s;

    VX_CHECK(s.reserve(10));
    VX_CHECK(s.capacity() == 10);
    VX_CHECK(is(s, ""));

    VX_CHECK(s.append(widen<C>("ab").c_str()));
    VX_CHECK(s.shrink_to_fit());
    VX_CHECK(s.capacity() == 2);
    VX_CHECK(is(s, "ab"));

    VX_CHECK(s.resize(5, C('z')));
    VX_CHECK(is(s, "abzzz"));
    VX_CHECK(s.resize(1));
    VX_CHECK(is(s, "a"));

    s.clear();
    VX_CHECK(is(s, ""));
    VX_CHECK(s.shrink_to_fit());
    VX_CHECK(s.capacity() == 0);

    // new characters are unspecified, so write them before looking
    VX_CHECK(s.grow_for_overwrite(0)); // on the shared empty buffer
    s.shrink(0);
    VX_CHECK(is(s, "") && s.capacity() == 0);
    VX_CHECK(s.grow_for_overwrite(2)); // from nothing
    VX_CHECK(s.size() == 2 && s.capacity() == 2 && s.data()[2] == C(0));
    s[0] = C('a');
    s[1] = C('b');
    VX_CHECK(is(s, "ab"));
    VX_CHECK(s.grow_for_overwrite(200)); // keeps what was there
    VX_CHECK(s.size() == 200 && s.data()[200] == C(0));
    VX_CHECK(s[0] == C('a') && s[1] == C('b'));
    s.shrink(200); // the same size
    VX_CHECK(s.size() == 200);
    s.shrink(1);
    VX_CHECK(is(s, "a") && s.capacity() == 200);
    VX_CHECK(s.grow_for_overwrite(3)); // within the capacity
    s[1] = C('x');
    s[2] = C('y');
    VX_CHECK(is(s, "axy") && s.capacity() == 200);
    s.shrink(0);
    VX_CHECK(is(s, ""));
    VX_CHECK(!s.grow_for_overwrite(s.max_size() + 1));
    VX_CHECK(is(s, ""));
}

VX_TEST_CASE(string_capacity)
{
    VX_TEST_FOR_ALL_CHARS(test_capacity);
}

//=========================================================================
// modifiers
//=========================================================================

// each case starts from "abcdef"
template <typename C>
static void test_modifiers()
{
    using S = string_t<C>;
    const auto abc = widen<C>("abcdef");
    const auto xy = widen<C>("XY");
    const S wxyz(widen<C>("WXYZ").c_str());
    const std::list<C> list(xy.begin(), xy.end());

    {
        S s(abc.c_str());
        VX_CHECK(s.push_back(C('X')));
        VX_CHECK(is(s, "abcdefX"));
    }
    {
        S s(abc.c_str());
        VX_CHECK(s.append(xy.c_str()));
        VX_CHECK(is(s, "abcdefXY"));
    }
    {
        S s(abc.c_str());
        VX_CHECK(s.append(xy.data(), size_t(1)));
        VX_CHECK(is(s, "abcdefX"));
    }
    {
        S s(abc.c_str());
        VX_CHECK(s.append(size_t(2), C('z')));
        VX_CHECK(is(s, "abcdefzz"));
    }
    {
        S s(abc.c_str());
        VX_CHECK(s.append(list.begin(), list.end()));
        VX_CHECK(is(s, "abcdefXY"));
    }
    {
        S s(abc.c_str());
        VX_CHECK(s.insert(size_t(0), xy.c_str()));
        VX_CHECK(is(s, "XYabcdef"));
    }
    {
        S s(abc.c_str());
        VX_CHECK(s.insert(size_t(6), xy.c_str()));
        VX_CHECK(is(s, "abcdefXY"));
    }
    {
        S s(abc.c_str());
        VX_CHECK(s.insert(size_t(3), C('Q')));
        VX_CHECK(is(s, "abcQdef"));
    }
    {
        S s(abc.c_str());
        VX_CHECK(s.insert(size_t(2), size_t(3), C('z')));
        VX_CHECK(is(s, "abzzzcdef"));
    }
    {
        S s(abc.c_str());
        VX_CHECK(s.insert(size_t(2), wxyz, size_t(1), size_t(2)));
        VX_CHECK(is(s, "abXYcdef"));
    }
    {
        S s(abc.c_str());
        VX_CHECK(s.insert_assume_no_alias(size_t(2), xy.c_str()));
        VX_CHECK(is(s, "abXYcdef"));
    }
    {
        S s(abc.c_str());
        VX_CHECK(s.erase(size_t(2), size_t(2)));
        VX_CHECK(is(s, "abef"));
    }
    {
        S s(abc.c_str());
        VX_CHECK(s.erase(size_t(2)));
        VX_CHECK(is(s, "ab"));
    }
    {
        S s(abc.c_str());
        VX_CHECK(s.erase(size_t(6)));
        VX_CHECK(is(s, "abcdef"));
    }
    {
        S s(abc.c_str());
        VX_CHECK(s.erase(size_t(0), size_t(0)));
        VX_CHECK(is(s, "abcdef"));
    }
    {
        S s(abc.c_str());
        VX_CHECK(s.replace(size_t(1), size_t(2), xy.c_str()));
        VX_CHECK(is(s, "aXYdef"));
    }
    {
        S s(abc.c_str());
        VX_CHECK(s.replace(size_t(1), size_t(2), wxyz));
        VX_CHECK(is(s, "aWXYZdef"));
    }
    {
        S s(abc.c_str());
        VX_CHECK(s.replace(size_t(1), size_t(4), xy.data(), size_t(1)));
        VX_CHECK(is(s, "aXf"));
    }
    {
        S s(abc.c_str());
        VX_CHECK(s.replace(size_t(4), size_t(99), wxyz));
        VX_CHECK(is(s, "abcdWXYZ"));
    }
    {
        S s(abc.c_str());
        VX_CHECK(s.replace(size_t(6), size_t(0), xy.c_str()));
        VX_CHECK(is(s, "abcdefXY"));
    }
    {
        S s(abc.c_str());
        VX_CHECK(s.replace(size_t(0), size_t(6), xy.data(), size_t(0)));
        VX_CHECK(is(s, ""));
    }
    {
        S s(abc.c_str());
        VX_CHECK(s.replace(size_t(2), size_t(2), size_t(3), C('z')));
        VX_CHECK(is(s, "abzzzef"));
    }
    {
        S s(abc.c_str());
        VX_CHECK(s.replace_assume_no_alias(size_t(1), size_t(2), xy.c_str()));
        VX_CHECK(is(s, "aXYdef"));
    }
    {
        S s(abc.c_str());
        s.pop_back();
        VX_CHECK(is(s, "abcde"));
    }
    {
        S s(abc.c_str());
        s += C('X');
        VX_CHECK(is(s, "abcdefX"));
    }
    {
        S s(abc.c_str());
        s.erase(s.begin() + 1);
        VX_CHECK(is(s, "acdef"));
    }
    {
        S s(abc.c_str());
        s.erase(s.begin() + 1, s.begin() + 4);
        VX_CHECK(is(s, "aef"));
    }
    {
        S s(abc.c_str());
        s.insert(s.begin() + 1, list.begin(), list.end());
        VX_CHECK(is(s, "aXYbcdef"));
    }
    {
        S s(abc.c_str());
        s.replace(s.begin() + 1, s.begin() + 3, list.begin(), list.end());
        VX_CHECK(is(s, "aXYdef"));
    }
}

VX_TEST_CASE(string_modifiers)
{
    VX_TEST_FOR_ALL_CHARS(test_modifiers);
}

template <typename C>
static void test_growth()
{
    string_t<C> s;
    for (size_t i = 0; i < 1000; ++i)
    {
        VX_CHECK(s.push_back(static_cast<C>('a' + i % 26)));
    }
    VX_CHECK(s.size() == 1000);
    VX_CHECK(s.data()[1000] == C());
    for (size_t i = 0; i < 1000; ++i)
    {
        VX_CHECK(s[i] == static_cast<C>('a' + i % 26));
    }
}

VX_TEST_CASE(string_growth)
{
    VX_TEST_FOR_ALL_CHARS(test_growth);
}

//=========================================================================
// modifying a string with its own characters
//=========================================================================

template <typename C>
static void test_self_aliasing()
{
    using S = string_t<C>;
    const auto text = widen<C>("0123456789");

    // run each case both reallocating and in place
    for (const size_t capacity : { size_t(10), size_t(64) })
    {
        const auto start = [&text, capacity]()
        {
            S s(text.c_str());
            s.reserve(capacity);
            return s;
        };

        {
            S s = start();
            VX_CHECK(s.insert(size_t(0), s.data() + 2, size_t(3)));
            VX_CHECK(is(s, "2340123456789"));
        }
        {
            S s = start();
            VX_CHECK(s.insert(size_t(10), s.data(), size_t(4)));
            VX_CHECK(is(s, "01234567890123"));
        }
        {
            S s = start();
            VX_CHECK(s.insert(size_t(4), s.data() + 2, size_t(5)));
            VX_CHECK(is(s, "012323456456789"));
        }
        {
            S s = start();
            VX_CHECK(s.insert(size_t(2), s.data() + 6, size_t(3)));
            VX_CHECK(is(s, "0167823456789"));
        }
        {
            S s = start();
            VX_CHECK(s.insert(size_t(8), s.data() + 1, size_t(3)));
            VX_CHECK(is(s, "0123456712389"));
        }
        {
            S s = start();
            VX_CHECK(s.insert(size_t(5), s));
            VX_CHECK(is(s, "01234012345678956789"));
        }
        {
            S s = start();
            VX_CHECK(s.replace(size_t(4), size_t(3), s.data() + 2, size_t(5)));
            VX_CHECK(is(s, "012323456789"));
        }
        {
            S s = start();
            VX_CHECK(s.replace(size_t(2), size_t(3), s.data() + 6, size_t(2)));
            VX_CHECK(is(s, "016756789"));
        }
        {
            S s = start();
            VX_CHECK(s.replace(size_t(5), size_t(3), s.data(), size_t(3)));
            VX_CHECK(is(s, "0123401289"));
        }
        {
            S s = start();
            VX_CHECK(s.replace(size_t(1), size_t(3), s.data(), size_t(10)));
            VX_CHECK(is(s, "00123456789456789"));
        }
        {
            S s = start();
            VX_CHECK(s.replace(size_t(8), size_t(3), s.data() + 3, size_t(4)));
            VX_CHECK(is(s, "012345673456"));
        }
        {
            S s = start();
            VX_CHECK(s.append(s.data() + 3, size_t(4)));
            VX_CHECK(is(s, "01234567893456"));
        }
        {
            S s = start();
            VX_CHECK(s.append(s));
            VX_CHECK(is(s, "01234567890123456789"));
        }
        {
            S s = start();
            VX_CHECK(s.push_back(s[1]));
            VX_CHECK(is(s, "01234567891"));
        }
        {
            S s = start();
            VX_CHECK(s.assign(s.data() + 2, size_t(5)));
            VX_CHECK(is(s, "23456"));
        }
    }
}

VX_TEST_CASE(string_self_aliasing)
{
    VX_TEST_FOR_ALL_CHARS(test_self_aliasing);
}

//=========================================================================
// errors
//=========================================================================

VX_TEST_CASE(string_range_errors)
{
    string_t<char> s("abc");

    VX_CHECK(!s.insert(size_t(4), "x"));
    VX_CHECK(!s.insert_assume_no_alias(size_t(4), "x"));
    VX_CHECK(!s.replace(size_t(4), size_t(0), "x"));
    VX_CHECK(!s.replace_assume_no_alias(size_t(4), size_t(0), "x"));
    VX_CHECK(!s.erase(size_t(4)));
    VX_CHECK(s.at(3).error() == err::out_of_range);
    VX_CHECK(s.at(2).value() == 'c');
    VX_CHECK(is(s, "abc"));

    char out[4]{};
    VX_CHECK(s.copy(out, 4, 4) == 0);
    VX_CHECK(s.copy(out, 10, 1) == 2);
    VX_CHECK(out[0] == 'b' && out[1] == 'c' && out[2] == '\0');
    VX_CHECK(is(s.substr(4), ""));
    VX_CHECK(s.view(4).empty());
}

VX_TEST_CASE(string_allocation_failure)
{
    using S = str::basic_string<char, limited_allocator<char>>;

    g_allocations_left = 0;
    VX_CHECK(!S::create("hello"));

    g_allocations_left = 1;
    auto made = S::create("hello");
    VX_CHECK(made);
    S s = vx::move(made.value());

    // a failed operation leaves the contents alone
    const char* const long_text = "a string that does not fit in the current buffer";
    g_allocations_left = 0;
    VX_CHECK(!s.push_back('!'));
    VX_CHECK(!s.append(long_text));
    VX_CHECK(!s.assign(long_text));
    VX_CHECK(!s.insert(size_t(1), long_text));
    VX_CHECK(!s.replace(size_t(1), size_t(1), long_text));
    VX_CHECK(!s.reserve(100));
    VX_CHECK(!s.resize(100));
    VX_CHECK(!s.grow_for_overwrite(100));
    VX_CHECK(is(s, "hello"));
}

//=========================================================================
// comparison, search and operators
//=========================================================================

template <typename C>
static void test_compare_and_operators()
{
    using S = string_t<C>;
    const auto make = [](const auto& literal)
    {
        const auto wide = widen<C>(literal);
        return S(wide.data(), wide.size());
    };

    const auto check = [](const S& a, const S& b, int expected)
    {
        return sign(a.compare(b)) == expected
            && (a == b) == (expected == 0)
            && (a != b) == (expected != 0)
            && (a < b) == (expected < 0)
            && (a <= b) == (expected <= 0)
            && (a > b) == (expected > 0)
            && (a >= b) == (expected >= 0);
    };

    VX_CHECK(check(make(""), make(""), 0));
    VX_CHECK(check(make(""), make("a"), -1));
    VX_CHECK(check(make("a"), make(""), 1));
    VX_CHECK(check(make("ab"), make("ab"), 0));
    VX_CHECK(check(make("a"), make("ab"), -1));
    VX_CHECK(check(make("b"), make("ab"), 1));
    VX_CHECK(check(make("a"), make("a\0b"), -1));
    VX_CHECK(check(make("a\0b"), make("a\0c"), -1));
    VX_CHECK(check(make("\x80"), make("a"), 1)); // unsigned order

    const S s = make("ab");
    VX_CHECK(is(s + make("cd"), "abcd"));
    VX_CHECK(is(s + C('c'), "abc"));
    VX_CHECK(is(C('c') + s, "cab"));
    VX_CHECK(is(s + widen<C>("cd").c_str(), "abcd"));
    VX_CHECK(is(widen<C>("cd").c_str() + s, "cdab"));

    S t = make("ab");
    t += make("cd");
    VX_CHECK(is(t, "abcd"));
}

VX_TEST_CASE(string_compare_and_operators)
{
    VX_TEST_FOR_ALL_CHARS(test_compare_and_operators);
}

// expected positions in "abracadabra"
template <typename C>
static void test_search()
{
    using S = string_t<C>;
    const S s(widen<C>("abracadabra").c_str());
    const auto w = [](const auto& literal) { return S(widen<C>(literal).c_str()); };
    constexpr auto npos = S::npos;

    VX_CHECK(s.find(w("a"), 0) == 0);
    VX_CHECK(s.find(w("a"), 1) == 3);
    VX_CHECK(s.find(w("abra"), 0) == 0);
    VX_CHECK(s.find(w("abra"), 1) == 7);
    VX_CHECK(s.find(w("abra"), 8) == npos);
    VX_CHECK(s.find(w("cad"), 0) == 4);
    VX_CHECK(s.find(w("zz"), 0) == npos);
    VX_CHECK(s.find(w("abracadabra!"), 0) == npos);
    VX_CHECK(s.find(w(""), 0) == 0);
    VX_CHECK(s.find(w(""), 11) == 11);
    VX_CHECK(s.find(w(""), 12) == npos);

    VX_CHECK(s.rfind(w("a"), npos) == 10);
    VX_CHECK(s.rfind(w("a"), 9) == 7);
    VX_CHECK(s.rfind(w("abra"), npos) == 7);
    VX_CHECK(s.rfind(w("abra"), 6) == 0);
    VX_CHECK(s.rfind(w("zz"), npos) == npos);
    VX_CHECK(s.rfind(w(""), npos) == 11);
    VX_CHECK(s.rfind(w(""), 4) == 4);

    VX_CHECK(s.find_first_of(w("cd"), 0) == 4);
    VX_CHECK(s.find_first_of(w("cd"), 5) == 6);
    VX_CHECK(s.find_first_of(w("cd"), 7) == npos);
    VX_CHECK(s.find_first_of(w(""), 0) == npos);

    VX_CHECK(s.find_last_of(w("cd"), npos) == 6);
    VX_CHECK(s.find_last_of(w("cd"), 5) == 4);
    VX_CHECK(s.find_last_of(w("cd"), 3) == npos);
    VX_CHECK(s.find_last_of(w(""), npos) == npos);

    VX_CHECK(s.find_first_not_of(w("ab"), 0) == 2);
    VX_CHECK(s.find_first_not_of(w("ab"), 3) == 4);
    VX_CHECK(s.find_first_not_of(w("abrcd"), 0) == npos);
    VX_CHECK(s.find_first_not_of(w(""), 0) == 0);

    VX_CHECK(s.find_last_not_of(w("a"), npos) == 9);
    VX_CHECK(s.find_last_not_of(w("abr"), npos) == 6);
    VX_CHECK(s.find_last_not_of(w("ar"), 2) == 1);
    VX_CHECK(s.find_last_not_of(w("abr"), 3) == npos);
    VX_CHECK(s.find_last_not_of(w(""), npos) == 10);

    VX_CHECK(s.find(C('r')) == 2);
    VX_CHECK(s.find(C('r'), 3) == 9);
    VX_CHECK(s.rfind(C('r')) == 9);
    VX_CHECK(s.rfind(C('r'), 1) == npos);
    VX_CHECK(s.contains(w("cad")));
    VX_CHECK(!s.contains(C('z')));
}

VX_TEST_CASE(string_search)
{
    VX_TEST_FOR_ALL_CHARS(test_search);
}

//=========================================================================
// release / acquire
//=========================================================================

VX_TEST_CASE(string_release_and_acquire)
{
    string_t<char> s("hello");
    const auto released = s.release();
    VX_CHECK(is(s, ""));
    VX_CHECK(released.size == 5);
    VX_CHECK(released.ptr[0] == 'h' && released.ptr[5] == '\0');

    string_t<char> t("x");
    VX_CHECK(t.acquire(released.ptr, released.size, released.capacity));
    VX_CHECK(t.data() == released.ptr);
    VX_CHECK(is(t, "hello"));

    string_t<char> empty;
    VX_CHECK(empty.release().ptr == nullptr);
}

//=========================================================================

VX_TEST_CASE(string_ranges)
{
    check_ranges<string_t<char>>();
}

} // namespace test
} // namespace vx

int main()
{
    return VX_RUN_TESTS();
}
