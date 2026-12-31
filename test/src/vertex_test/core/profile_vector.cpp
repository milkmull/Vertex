// Compares vx::basic_vector with std::vector. Build in Release.

#include <cstddef>
#include <iostream>
#include <string>
#include <vector>

#include "vertex/core/container/vector.hpp"
#include "vertex/core/memory/default_allocator.hpp"
#include "vertex_test/profiler.hpp"

namespace {

struct pod32
{
    double a, b, c, d;
};

template <typename T>
using std_vec = std::vector<T>;

template <typename T>
using vx_vec = vx::basic_vector<T, vx::mem::default_allocator<T>>;

// runs the same generic body once with std::vector and once with the vx vector
template <template <typename> class V>
struct tag
{
    template <typename T>
    using vec = V<T>;
};

template <typename Body>
void both(vx::test::profiler& prof, const std::string& name, size_t count, Body body)
{
    prof.compare(name, count,
        "std", [&](size_t) { body(tag<std_vec>{}); },
        "vx",  [&](size_t) { body(tag<vx_vec>{}); });
}

#define VEC(T) typename decltype(impl)::template vec<T>

} // namespace

int main()
{
    using vx::test::do_not_optimize;

    vx::test::profiler prof;
    if (!prof.start("profile_vector.csv"))
    {
        std::cerr << "could not open profile_vector.csv\n";
        return 1;
    }

    // count is how many times the body runs per sample. Cheap bodies need more,
    // so that one sample is long compared with the resolution of the clock.

    both(prof, "push int x1000", 2000, [](auto impl) {
        VEC(int) v;
        for (int i = 0; i < 1000; ++i) { v.push_back(i); }
        do_not_optimize(v);
    });

    both(prof, "push int x10M", 1, [](auto impl) {
        VEC(int) v;
        for (int i = 0; i < 10000000; ++i) { v.push_back(i); }
        do_not_optimize(v);
    });

    both(prof, "reserve + push int x1000", 5000, [](auto impl) {
        VEC(int) v;
        v.reserve(1000);
        for (int i = 0; i < 1000; ++i) { v.push_back(i); }
        do_not_optimize(v);
    });

    // diagnostics for the case above. std has no unchecked push, so both compare against push_back.
    const auto std_push = [](size_t) {
        std_vec<int> v;
        v.reserve(1000);
        for (int i = 0; i < 1000; ++i) { v.push_back(i); }
        do_not_optimize(v);
    };

    // skips the capacity check and returns no result
    prof.compare("reserve + assume_capacity x1000", 5000, "std", std_push, "vx", [](size_t) {
        vx_vec<int> v;
        v.reserve(1000);
        for (int i = 0; i < 1000; ++i) { v.push_back_assume_capacity(i); }
        do_not_optimize(v);
    });

    // allocation and free only, to see how much of the case is not pushing
    both(prof, "reserve 1000 only", 5000, [](auto impl) {
        VEC(int) v;
        v.reserve(1000);
        do_not_optimize(v);
    });

    both(prof, "push 32B x100k", 20, [](auto impl) {
        VEC(pod32) v;
        for (int i = 0; i < 100000; ++i) { v.push_back(pod32{ 1, 2, 3, 4 }); }
        do_not_optimize(v);
    });

    both(prof, "push string x1000", 200, [](auto impl) {
        VEC(std::string) v;
        for (int i = 0; i < 1000; ++i) { v.emplace_back("abc"); }
        do_not_optimize(v);
    });

    both(prof, "insert middle x1000", 100, [](auto impl) {
        VEC(int) v;
        for (int i = 0; i < 1000; ++i) { v.insert(v.begin() + static_cast<std::ptrdiff_t>(v.size() / 2), i); }
        do_not_optimize(v);
    });

    const std_vec<int> std_source(10000, 3);
    const vx_vec<int> vx_source(10000, 3);
    prof.compare("copy 10k ints", 5000,
        "std", [&](size_t) { std_vec<int> v(std_source); do_not_optimize(v); },
        "vx",  [&](size_t) { vx_vec<int> v(vx_source); do_not_optimize(v); });

    both(prof, "fill construct 1M ints", 50, [](auto impl) {
        VEC(int) v(1000000, 1);
        do_not_optimize(v);
    });

    both(prof, "zeroed 1M, reserve 16M", 20, [](auto impl) {
        VEC(int) v(1000000, 0);
        v.reserve(16000000);
        do_not_optimize(v);
    });

    // vx does not zero in resize, so writing every element keeps this fair
    both(prof, "resize 1M then write all", 50, [](auto impl) {
        VEC(int) v;
        v.resize(1000000);
        for (int i = 0; i < 1000000; ++i) { v[static_cast<size_t>(i)] = i; }
        do_not_optimize(v);
    });

    // comparisons: the two sides are equal up to the last element, so all of it is read
    auto compare_cases = [&](const std::string& type, auto value) {
        using T = decltype(value);
        const std_vec<T> std_a(10000, value);
        std_vec<T> std_b(std_a);
        const vx_vec<T> vx_a(10000, value);
        vx_vec<T> vx_b(vx_a);
        std_b[9999] = static_cast<T>(value + 1);
        vx_b[9999] = static_cast<T>(value + 1);

        prof.compare("== 10k " + type, 2000,
            "std", [&](size_t) { do_not_optimize(std_a); do_not_optimize(std_b); const bool r = std_a == std_b; do_not_optimize(r); },
            "vx",  [&](size_t) { do_not_optimize(vx_a); do_not_optimize(vx_b); const bool r = vx_a == vx_b; do_not_optimize(r); });
        prof.compare("<  10k " + type, 2000,
            "std", [&](size_t) { do_not_optimize(std_a); do_not_optimize(std_b); const bool r = std_a < std_b; do_not_optimize(r); },
            "vx",  [&](size_t) { do_not_optimize(vx_a); do_not_optimize(vx_b); const bool r = vx_a < vx_b; do_not_optimize(r); });
    };

    compare_cases("bytes", static_cast<unsigned char>(3));
    compare_cases("ints", 3);
    compare_cases("floats", 3.0f);

    prof.summary();
    return 0;
}
