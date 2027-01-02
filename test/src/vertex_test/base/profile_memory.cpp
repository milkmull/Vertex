// Speed of the functions in vx::mem that work on bytes. Build in Release.
//
//     std   memcpy, memmove, memset, memcmp, memchr, and std::swap_ranges, std::reverse
//           and std::rotate on bytes
//     vx    vx::mem
//
// "fixed" is 1000 calls with 16 bytes, which is known when compiling, as for copying a
// small struct. "0-31" is 1000 calls, each with another size. move has regions that
// overlap. An argument runs only the cases with that text in their name:
//
//     test_base_profile_memory rotate

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <iostream>
#include <string>
#include <vector>

#include "vertex/base/memory.hpp"
#include "vertex/base/memory/reorder.hpp"
#include "vertex/config/attributes.hpp"
#include "vertex_test/profiler.hpp"

namespace {

using vx::test::do_not_optimize;
namespace mem = vx::mem;

using byte_t = unsigned char;

vx::test::profiler prof;
std::string filter;

// its own function, so that the cases don't change what gets inlined in each other
template <typename Fn>
VX_NO_INLINE void once(Fn& fn)
{
    fn();
}

template <typename Fn>
void run(const std::string& name, const char* label, size_t count, Fn fn)
{
    prof.run(name + " [" + label + "]", count, [&](size_t)
        { once(fn); });
}

template <typename A, typename B>
void compare(const std::string& name, size_t count, A a, B b)
{
    if (name.find(filter) != std::string::npos)
    {
        run(name, "std", count, a);
        run(name, "vx", count, b);
    }
}

// keeps the result and what was written
template <typename T>
void keep(const T& x, const byte_t* written)
{
    do_not_optimize(x);
    do_not_optimize(*written);
}

struct buffers
{
    explicit buffers(size_t n)
        : va(n + 64), vb(n + 64), a(va.data()), b(vb.data())
    {
        for (size_t i = 0; i < va.size(); ++i)
        {
            va[i] = static_cast<byte_t>(i % 100);
        }

        vb = va;
        b = vb.data();
    }

    std::vector<byte_t> va;
    std::vector<byte_t> vb;
    byte_t* a;
    byte_t* b;
};

// calls(f) calls f with one or more sizes
template <typename Calls>
void profile(const std::string& size, size_t count, size_t largest, Calls calls)
{
    buffers d(largest);
    byte_t* const a = d.a;
    byte_t* const b = d.b;
    const int none = 200; // not in the data
    const auto name = [&](const char* function)
    { return std::string(function) + ", " + size; };

    compare(name("copy"), count, [&]
        { calls([&](size_t n)
              { keep(std::memcpy(b, a, n), b); }); }, [&]
        { calls([&](size_t n)
              { keep(mem::copy(b, a, n), b); }); });
    compare(name("move"), count, [&]
        { calls([&](size_t n)
              { keep(std::memmove(b + 1, b, n), b); }); }, [&]
        { calls([&](size_t n)
              { keep(mem::move(b + 1, b, n), b); }); });
    compare(name("set"), count, [&]
        { calls([&](size_t n)
              { keep(std::memset(b, 5, n), b); }); }, [&]
        { calls([&](size_t n)
              { keep(mem::set(b, 5, n), b); }); });

    std::copy(d.va.begin(), d.va.end(), d.vb.begin());

    compare(name("compare"), count, [&]
        { calls([&](size_t n)
              { keep(std::memcmp(a, b, n), b); }); }, [&]
        { calls([&](size_t n)
              { keep(mem::compare(a, b, n), b); }); });
    compare(name("find"), count, [&]
        { calls([&](size_t n)
              { keep(std::memchr(a, none, n), a); }); }, [&]
        { calls([&](size_t n)
              { keep(mem::find(a, none, n), a); }); });
    compare(name("swap"), count, [&]
        { calls([&](size_t n)
              { keep(std::swap_ranges(a, a + n, b), b); }); }, [&]
        { calls([&](size_t n)
              { mem::swap(a, b, n); keep(a, b); }); });
    compare(name("reverse_bytes"), count, [&]
        { calls([&](size_t n)
              { std::reverse(a, a + n); keep(a, a); }); }, [&]
        { calls([&](size_t n)
              { mem::reverse_bytes(a, n); keep(a, a); }); });
    compare(name("rotate by a third"), count, [&]
        { calls([&](size_t n)
              { keep(std::rotate(a, a + n / 3, a + n), a); }); }, [&]
        { calls([&](size_t n)
              { keep(mem::rotate(a, n, n / 3), a); }); });
    compare(name("rotate by half"), count, [&]
        { calls([&](size_t n)
              { keep(std::rotate(a, a + n / 2, a + n), a); }); }, [&]
        { calls([&](size_t n)
              { keep(mem::rotate(a, n, n / 2), a); }); });
    compare(name("rotate by 8"), count, [&]
        { calls([&](size_t n)
              { const size_t m = n < 8 ? n : 8; keep(std::rotate(a, a + m, a + n), a); }); }, [&]
        { calls([&](size_t n)
              { const size_t m = n < 8 ? n : 8; keep(mem::rotate(a, n, m), a); }); });
}

// not constants, which the compiler could use
volatile size_t sizes[] = { 16, 64, 256, 4096, 1048576 };

} // namespace

int main(int argc, char** argv)
{
    filter = argc > 1 ? argv[1] : "";

    if (!prof.start("profile_memory.csv"))
    {
        std::cerr << "could not open profile_memory.csv\n";
        return 1;
    }

    constexpr size_t calls = 1000;

    profile("fixed", 20, 16, [](auto f)
        {
            for (size_t i = 0; i < calls; ++i)
            {
                f(16);
            } });
    profile("0-31", 20, 32, [](auto f)
        {
            for (size_t i = 0; i < calls; ++i)
            {
                f(i * 7 % 32);
            } });

    for (volatile size_t& s : sizes)
    {
        const size_t n = s;
        profile(std::to_string(n), n > 100000 ? 5 : 1000, n, [n](auto f)
            { f(n); });
    }

    prof.summary();
    std::cout << "fixed and 0-31 are 1000 calls, the others are one.\n";
    return 0;
}
