// Compares vx::string with std::string. Build in Release.

#include <cstddef>
#include <iostream>
#include <string>
#include <utility>

#include "vertex/core/string/string.hpp"
#include "vertex_test/profiler.hpp"

namespace {

template <typename S>
void push_growing()
{
    S s;
    for (int i = 0; i < 1000; ++i) { s.push_back(static_cast<char>('a' + (i & 15))); }
    vx::test::do_not_optimize(s);
}

template <typename S>
void push_reserved()
{
    S s;
    s.reserve(1000);
    for (int i = 0; i < 1000; ++i) { s.push_back(static_cast<char>('a' + (i & 15))); }
    vx::test::do_not_optimize(s);
}

template <typename S>
void push_then_pop()
{
    S s;
    s.reserve(1000);
    for (int i = 0; i < 1000; ++i) { s.push_back('a'); }
    for (int i = 0; i < 1000; ++i) { s.pop_back(); }
    vx::test::do_not_optimize(s);
}

template <typename S>
void append_small()
{
    S s;
    s.reserve(8000);
    for (int i = 0; i < 1000; ++i) { s.append("abcdefgh", static_cast<size_t>(8)); }
    vx::test::do_not_optimize(s);
}

// big enough that growth and copying matter
template <typename S>
void push_large()
{
    S s;
    for (int i = 0; i < 10000000; ++i) { s.push_back('a'); }
    vx::test::do_not_optimize(s);
}

// read through volatile so the compiler cannot see the contents or length
const char* volatile short_text = "abcdefgh";                  // fits std's internal buffer
const char* volatile long_text = "abcdefghijklmnopqrstuvwxyz0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ+/"; // does not

template <typename S>
void construct_from(const char* volatile& text)
{
    for (int i = 0; i < 1000; ++i)
    {
        S s(text);
        vx::test::do_not_optimize(s);
    }
}

template <typename S>
void construct_empty()
{
    for (int i = 0; i < 1000; ++i)
    {
        S s;
        vx::test::do_not_optimize(s);
    }
}

template <typename S>
void copy_from(const char* volatile& text)
{
    const S source(text);
    for (int i = 0; i < 1000; ++i)
    {
        S s(source);
        vx::test::do_not_optimize(s);
    }
}

// the same two strings are moved back and forth, so no allocation is timed
template <typename S>
void move_around()
{
    S a(long_text);
    for (int i = 0; i < 500; ++i)
    {
        S b(std::move(a));
        vx::test::do_not_optimize(b);
        a = std::move(b);
        vx::test::do_not_optimize(a);
    }
}

// 4096 characters of 'a' with the needle at the very end
template <typename S>
S haystack()
{
    S s;
    s.reserve(4096);
    for (int i = 0; i < 4096 - 8; ++i) { s.push_back('a'); }
    for (const char c : { 'a', 'b', 'c', 'd', 'e', 'f', 'g', 'h' })
    {
        s.push_back(c);
    }
    return s;
}

template <typename S>
void find_in(const S& s)
{
    for (int i = 0; i < 100; ++i)
    {
        vx::test::do_not_optimize(s);
        const auto pos = s.find(short_text);
        vx::test::do_not_optimize(pos);
    }
}

template <typename S>
void compare_equal(const S& a, const S& b)
{
    for (int i = 0; i < 1000; ++i)
    {
        vx::test::do_not_optimize(a);
        vx::test::do_not_optimize(b);
        const bool equal = a == b;
        vx::test::do_not_optimize(equal);
    }
}

template <typename S>
void insert_middle()
{
    S s;
    s.reserve(8000);
    for (int i = 0; i < 1000; ++i) { s.insert(s.size() / 2, "abcdefgh"); }
    vx::test::do_not_optimize(s);
}

// alternates the length so the tail has to move every time
template <typename S>
void replace_middle()
{
    S s(long_text);
    s.reserve(128);
    for (int i = 0; i < 500; ++i)
    {
        s.replace(8, 4, "123456789012");
        s.replace(8, 12, "1234");
    }
    vx::test::do_not_optimize(s);
}

} // namespace

int main()
{
    vx::test::profiler prof;
    if (!prof.start("profile_string.csv"))
    {
        std::cerr << "could not open profile_string.csv\n";
        return 1;
    }

#define BOTH(name, fn) \
    prof.compare(name, 5000, "std", [](size_t) { fn<std::string>(); }, "vx", [](size_t) { fn<vx::string>(); })

    BOTH("push_back x1000", push_growing);
    BOTH("reserve + push_back x1000", push_reserved);
    BOTH("push + pop x1000", push_then_pop);
    BOTH("append 8 chars x1000", append_small);

    prof.compare("push_back x10M", 1,
        "std", [](size_t) { push_large<std::string>(); },
        "vx", [](size_t) { push_large<vx::string>(); });

    // std has no unchecked push, so this compares against its push_back
    prof.compare("reserve + assume_capacity x1000", 5000,
        "std", [](size_t) { push_reserved<std::string>(); },
        "vx", [](size_t) {
            vx::string s;
            s.reserve(1000);
            for (int i = 0; i < 1000; ++i) { s.push_back_assume_capacity(static_cast<char>('a' + (i & 15))); }
            vx::test::do_not_optimize(s);
        });

    BOTH("construct empty x1000", construct_empty);

#define BOTH_TEXT(name, fn, text) \
    prof.compare(name, 5000, "std", [](size_t) { fn<std::string>(text); }, "vx", [](size_t) { fn<vx::string>(text); })

    BOTH_TEXT("construct 8 chars x1000", construct_from, short_text);
    BOTH_TEXT("construct 64 chars x1000", construct_from, long_text);
    BOTH_TEXT("copy 8 chars x1000", copy_from, short_text);
    BOTH_TEXT("copy 64 chars x1000", copy_from, long_text);
    BOTH("move x1000", move_around);

    const auto std_hay = haystack<std::string>();
    const auto vx_hay = haystack<vx::string>();
    prof.compare("find in 4k x100", 500,
        "std", [&](size_t) { find_in(std_hay); },
        "vx", [&](size_t) { find_in(vx_hay); });

    const std::string std_a(long_text), std_b(long_text);
    const vx::string vx_a(long_text), vx_b(long_text);
    prof.compare("== 64 chars x1000", 5000,
        "std", [&](size_t) { compare_equal(std_a, std_b); },
        "vx", [&](size_t) { compare_equal(vx_a, vx_b); });

    prof.compare("insert middle x1000", 200,
        "std", [](size_t) { insert_middle<std::string>(); },
        "vx", [](size_t) { insert_middle<vx::string>(); });
    BOTH("replace x1000", replace_middle);

    prof.summary();
    std::cout << "sizeof: std::string " << sizeof(std::string) << ", vx::string " << sizeof(vx::string) << '\n';
    return 0;
}
