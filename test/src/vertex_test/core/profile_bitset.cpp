// Compares vx::bitset with std::bitset. Build in Release.

#include <bitset>
#include <cstddef>
#include <cstdint>
#include <iostream>
#include <string>
#include <type_traits>

#include "vertex/core/container/bitset.hpp"
#include "vertex_test/profiler.hpp"

namespace {

using vx::test::do_not_optimize;

// cheap pseudo random bits, so both sides hold the same data
inline uint64_t next_random(uint64_t& state)
{
    state ^= state << 13;
    state ^= state >> 7;
    state ^= state << 17;
    return state;
}

template <typename B>
void fill_random(B& b, uint64_t seed)
{
    for (size_t i = 0; i < b.size(); ++i)
    {
        if (next_random(seed) & 1)
        {
            b[i] = true;
        }
    }
}

// vx returns a result from the checked functions, std throws instead
template <size_t N>
void profile_size(vx::test::profiler& prof, size_t count)
{
    using std_bits = std::bitset<N>;
    using vx_bits = vx::bitset<N>;

    // static, so large sizes do not live on the stack
    static std_bits std_a, std_b, std_x, std_zero, std_ones;
    static vx_bits vx_a, vx_b, vx_x, vx_zero, vx_ones;

    fill_random(std_a, 1);
    fill_random(vx_a, 1);
    fill_random(std_b, 2);
    fill_random(vx_b, 2);
    std_ones.set();
    vx_ones.set();

    const std::string n = " " + std::to_string(N);

    // runs the same generic body once on each set of bitsets
    const auto both = [&](const char* name, auto body)
    {
        prof.compare(name + n, count, "std", [&](size_t i)
            { body(std_a, std_b, std_x, std_zero, std_ones, i); }, "vx", [&](size_t i)
            { body(vx_a, vx_b, vx_x, vx_zero, vx_ones, i); });
    };

    both("count", [](auto& a, auto&, auto&, auto&, auto&, size_t)
        {
        do_not_optimize(a);
        const size_t r = a.count();
        do_not_optimize(r); });

    // worst cases: every word has to be read
    both("any, none set", [](auto&, auto&, auto&, auto& zero, auto&, size_t)
        {
        do_not_optimize(zero);
        const bool r = zero.any();
        do_not_optimize(r); });

    both("all, all set", [](auto&, auto&, auto&, auto&, auto& ones, size_t)
        {
        do_not_optimize(ones);
        const bool r = ones.all();
        do_not_optimize(r); });

    both("== equal", [](auto& a, auto&, auto& x, auto&, auto&, size_t)
        {
        x = a;
        do_not_optimize(x);
        const bool r = a == x;
        do_not_optimize(r); });

    both("set()", [](auto&, auto&, auto& x, auto&, auto&, size_t)
        {
        x.set();
        do_not_optimize(x); });

    both("reset()", [](auto&, auto&, auto& x, auto&, auto&, size_t)
        {
        x.reset();
        do_not_optimize(x); });

    both("flip()", [](auto&, auto&, auto& x, auto&, auto&, size_t)
        {
        x.flip();
        do_not_optimize(x); });

    both("&=", [](auto&, auto& b, auto& x, auto&, auto&, size_t)
        {
        x &= b;
        do_not_optimize(x); });

    both("|=", [](auto&, auto& b, auto& x, auto&, auto&, size_t)
        {
        x |= b;
        do_not_optimize(x); });

    both("^=", [](auto&, auto& b, auto& x, auto&, auto&, size_t)
        {
        x ^= b;
        do_not_optimize(x); });

    both("a & b", [](auto& a, auto& b, auto& x, auto&, auto&, size_t)
        {
        x = a & b;
        do_not_optimize(x); });

    both("<<= 1", [](auto&, auto&, auto& x, auto&, auto&, size_t)
        {
        x <<= 1;
        do_not_optimize(x); });

    both(">>= 1", [](auto&, auto&, auto& x, auto&, auto&, size_t)
        {
        x >>= 1;
        do_not_optimize(x); });

    both("a << 67", [](auto& a, auto&, auto& x, auto&, auto&, size_t)
        {
        do_not_optimize(a);
        x = a << 67;
        do_not_optimize(x); });

    both("a >> 67", [](auto& a, auto&, auto& x, auto&, auto&, size_t)
        {
        do_not_optimize(a);
        x = a >> 67;
        do_not_optimize(x); });
}

// single bit operations, at positions the compiler cannot predict
template <size_t N>
void profile_bits(vx::test::profiler& prof)
{
    static std::bitset<N> std_x;
    static vx::bitset<N> vx_x;

    static size_t pos[1000];
    uint64_t state = 3;
    for (size_t& p : pos)
    {
        p = static_cast<size_t>(next_random(state) % N);
    }

    const std::string n = " x1000 " + std::to_string(N);

    const auto both = [&](const char* name, auto body)
    {
        prof.compare(name + n, 2000, "std", [&](size_t)
            { do_not_optimize(pos); body(std_x); }, "vx", [&](size_t)
            { do_not_optimize(pos); body(vx_x); });
    };

    both("read []", [](auto& x)
        {
        size_t r = 0;
        for (const size_t p : pos) { r += static_cast<const std::remove_reference_t<decltype(x)>&>(x)[p]; }
        do_not_optimize(r); });

    both("write [] =", [](auto& x)
        {
        for (const size_t p : pos) { x[p] = (p & 1) != 0; }
        do_not_optimize(x); });

    both("flip(pos)", [](auto& x)
        {
        for (const size_t p : pos) { x.flip(p); }
        do_not_optimize(x); });

    // checked: std throws, vx returns an error
    both("set(pos)", [](auto& x)
        {
        for (const size_t p : pos) { x.set(p); }
        do_not_optimize(x); });
}

} // namespace

int main()
{
    vx::test::profiler prof;
    if (!prof.start("profile_bitset.csv"))
    {
        std::cerr << "could not open profile_bitset.csv\n";
        return 1;
    }

    profile_size<64>(prof, 100000);
    profile_size<256>(prof, 50000);
    profile_size<4096>(prof, 5000);
    profile_size<1 << 20>(prof, 20);

    profile_bits<64>(prof);
    profile_bits<4096>(prof);

    prof.summary();
    return 0;
}
