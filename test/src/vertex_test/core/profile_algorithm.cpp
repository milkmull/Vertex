// Speed of vx::range against the standard library. Build in Release.
//
//     std  the standard algorithm, with std::vector iterators
//     vx   vx::range, with iterators of our vector
//     ptr  vx::range, with pointer and size where there is such a version
//
// On 4096 elements of 1, 4 and 8 bytes. What changes its input starts from a fresh copy
// every time, in all three. Pass a word to only run the cases with it in their name.

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <iostream>
#include <numeric>
#include <string>
#include <vector>

#include "vertex/config/attributes.hpp"
#include "vertex/core/algorithm.hpp"
#include "vertex/core/container/vector.hpp"
#include "vertex/core/memory/default_allocator.hpp"
#include "vertex_test/profiler.hpp"

namespace {

using vx::test::do_not_optimize;
namespace rng = vx::range;

template <typename T>
using vec = vx::basic_vector<T, vx::mem::default_allocator<T>>;

// not a constant, which would let the compiler unroll the loops of the pointer versions
volatile size_t size_of_all = 4096;
const size_t N = size_of_all;
volatile size_t size_of_large = 65536;

vx::test::profiler prof;
std::string filter;

uint32_t next_random(uint32_t& s)
{
    s ^= s << 13;
    s ^= s >> 17;
    s ^= s << 5;
    return s;
}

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

// without a pointer version
template <typename A, typename B>
void compare(const std::string& name, size_t count, A a, B b)
{
    if (name.find(filter) != std::string::npos)
    {
        run(name, "std", count, a);
        run(name, "vx", count, b);
    }
}

template <typename A, typename B, typename C>
void compare(const std::string& name, size_t count, A a, B b, C c)
{
    if (name.find(filter) != std::string::npos)
    {
        run(name, "std", count, a);
        run(name, "vx", count, b);
        run(name, "ptr", count, c);
    }
}

// keeps the result of an algorithm
template <typename T>
void keep(const T& x)
{
    do_not_optimize(x);
}

template <typename T>
struct data
{
    std::vector<T> s, s2, sorted, sorted2, out;
    vec<T> v, v2, vsorted, vsorted2, vout;
    std::vector<T> queries;

    // what the cases that change their input work on
    std::vector<T> sw;
    vec<T> vw;

    static constexpr T none = static_cast<T>(101); // not in the data

    explicit data(size_t n)
        : out(3 * n), vout(3 * n), sw(n), vw(n)
    {
        uint32_t r = 0x9E3779B9u;
        for (size_t i = 0; i < n; ++i)
        {
            s.push_back(static_cast<T>(next_random(r) % 100));
        }

        s2 = s;
        s2[n - 1] = static_cast<T>(100);

        // wide values for what depends on the order
        for (size_t i = 0; i < 2 * n; ++i)
        {
            const T x = static_cast<T>(sizeof(T) == 1 ? next_random(r) % 256 : next_random(r) % 1000000);
            (i < n ? sorted : sorted2).push_back(x);
        }

        queries = sorted2;
        queries.resize(256);
        wide = sorted;
        std::sort(sorted.begin(), sorted.end());
        std::sort(sorted2.begin(), sorted2.end());

        v = vec<T>(s.begin(), s.end());
        v2 = vec<T>(s2.begin(), s2.end());
        vsorted = vec<T>(sorted.begin(), sorted.end());
        vsorted2 = vec<T>(sorted2.begin(), sorted2.end());
    }

    std::vector<T> wide; // unsorted

    void reset(const std::vector<T>& from)
    {
        std::copy(from.begin(), from.end(), sw.begin());
    }

    void vreset(const std::vector<T>& from)
    {
        rng::copy(vw.data(), from.data(), from.size());
    }
};

template <typename T>
void profile(const std::string& type)
{
    data<T> d(N);
    const size_t many = 300;
    const auto name = [&](const char* algorithm)
    { return std::string(algorithm) + ", " + type; };

    const T none = data<T>::none;
    const T five = static_cast<T>(5);
    const auto is_none = [](const T& x)
    { return x == data<T>::none; };
    const auto is_small = [](const T& x)
    { return x < static_cast<T>(50); };
    // instead of plus: small types are promoted to int, and std warns about the way back
    const auto add = [](const T& a, const T& b)
    { return static_cast<T>(a + b); };

    auto& s = d.s;
    auto& v = d.v;

    //=========================================================================
    // find
    //=========================================================================

    compare(name("find"), many, [&]
        { keep(std::find(s.begin(), s.end(), none)); }, [&]
        { keep(rng::find(v.begin(), v.end(), none)); }, [&]
        { keep(rng::find(v.data(), N, none)); });
    compare(name("find_if"), many, [&]
        { keep(std::find_if(s.begin(), s.end(), is_none)); }, [&]
        { keep(rng::find_if(v.begin(), v.end(), is_none)); }, [&]
        { keep(rng::find_if(v.data(), N, is_none)); });
    compare(name("count"), many, [&]
        { keep(std::count(s.begin(), s.end(), five)); }, [&]
        { keep(rng::count(v.begin(), v.end(), five)); }, [&]
        { keep(rng::count(v.data(), N, five)); });
    compare(name("count_if"), many, [&]
        { keep(std::count_if(s.begin(), s.end(), is_small)); }, [&]
        { keep(rng::count_if(v.begin(), v.end(), is_small)); }, [&]
        { keep(rng::count_if(v.data(), N, is_small)); });
    compare(name("adjacent_find"), many, [&]
        { keep(std::adjacent_find(d.sorted.begin(), d.sorted.end(), std::greater<>{})); }, [&]
        { keep(rng::adjacent_find(d.vsorted.begin(), d.vsorted.end(), vx::greater<>{})); }, [&]
        { keep(rng::adjacent_find(d.vsorted.data(), N, vx::greater<>{})); });

    // never found, but its first and last element are: std starts from the last one in find_end
    const T needle[4] = { s[100], s[101], none, s[102] };
    compare(name("search"), many, [&]
        { keep(std::search(s.begin(), s.end(), needle, needle + 4)); }, [&]
        { keep(rng::search(v.begin(), v.end(), needle, needle + 4)); }, [&]
        { keep(rng::search(v.data(), N, needle, 4)); });
    compare(name("find_end"), many, [&]
        { keep(std::find_end(s.begin(), s.end(), needle, needle + 4)); }, [&]
        { keep(rng::find_end(v.begin(), v.end(), needle, needle + 4)); }, [&]
        { keep(rng::find_end(v.data(), N, needle, 4)); });

    const T set[4] = { none, static_cast<T>(102), static_cast<T>(103), static_cast<T>(104) };
    compare(name("find_first_of"), many, [&]
        { keep(std::find_first_of(s.begin(), s.end(), set, set + 4)); }, [&]
        { keep(rng::find_first_of(v.begin(), v.end(), set, set + 4)); }, [&]
        { keep(rng::find_first_of(v.data(), N, set, 4)); });

    //=========================================================================
    // compare
    //=========================================================================

    compare(name("equal"), many, [&]
        { keep(std::equal(s.begin(), s.end(), d.s2.begin())); }, [&]
        { keep(rng::equal(v.begin(), v.end(), d.v2.begin())); }, [&]
        { keep(rng::equal(v.data(), d.v2.data(), N)); });
    compare(name("mismatch"), many, [&]
        { keep(std::mismatch(s.begin(), s.end(), d.s2.begin())); }, [&]
        { keep(rng::mismatch(v.begin(), v.end(), d.v2.begin())); }, [&]
        { keep(rng::mismatch(v.data(), d.v2.data(), N)); });
    compare(name("lexicographical_compare"), many, [&]
        { keep(std::lexicographical_compare(s.begin(), s.end(), d.s2.begin(), d.s2.end())); }, [&]
        { keep(rng::lexicographical_compare(v.begin(), v.end(), d.v2.begin(), d.v2.end())); }, [&]
        { keep(rng::compare(v.data(), d.v2.data(), N)); });
    compare(name("is_sorted"), many, [&]
        { keep(std::is_sorted(d.sorted.begin(), d.sorted.end())); }, [&]
        { keep(rng::is_sorted(d.vsorted.begin(), d.vsorted.end())); }, [&]
        { keep(rng::is_sorted(d.vsorted.data(), N)); });
    compare(name("min"), many, [&]
        { keep(std::min_element(s.begin(), s.end())); }, [&]
        { keep(rng::min(v.begin(), v.end())); }, [&]
        { keep(rng::min(v.data(), N)); });
    compare(name("max"), many, [&]
        { keep(std::max_element(s.begin(), s.end())); }, [&]
        { keep(rng::max(v.begin(), v.end())); }, [&]
        { keep(rng::max(v.data(), N)); });
    compare(name("minmax"), many, [&]
        { keep(std::minmax_element(s.begin(), s.end())); }, [&]
        { keep(rng::minmax(v.begin(), v.end())); }, [&]
        { keep(rng::minmax(v.data(), N)); });

    //=========================================================================
    // copy, fill, transform
    //=========================================================================

    compare(name("copy"), many, [&]
        { keep(std::copy(s.begin(), s.end(), d.out.begin())); }, [&]
        { keep(rng::copy(d.vout.begin(), v.begin(), v.end())); }, [&]
        { keep(rng::copy(d.vout.data(), v.data(), N)); });
    compare(name("copy_backward"), many, [&]
        { keep(std::copy_backward(s.begin(), s.end(), d.out.begin() + N)); }, [&]
        { keep(rng::copy_backward(d.vout.begin() + N, v.begin(), v.end())); });
    compare(name("fill"), many, [&]
        { std::fill(d.out.begin(), d.out.begin() + N, five); do_not_optimize(d.out[0]); }, [&]
        { rng::fill(d.vout.begin(), d.vout.begin() + N, five); do_not_optimize(d.vout[0]); }, [&]
        { rng::fill(d.vout.data(), N, five); do_not_optimize(d.vout[0]); });
    compare(name("fill 0"), many, [&]
        { std::fill(d.out.begin(), d.out.begin() + N, T(0)); do_not_optimize(d.out[0]); }, [&]
        { rng::fill(d.vout.begin(), d.vout.begin() + N, T(0)); do_not_optimize(d.vout[0]); }, [&]
        { rng::fill(d.vout.data(), N, T(0)); do_not_optimize(d.vout[0]); });
    compare(name("iota"), many, [&]
        { std::iota(d.out.begin(), d.out.begin() + N, five); do_not_optimize(d.out[0]); }, [&]
        { rng::iota(d.vout.begin(), d.vout.begin() + N, five); do_not_optimize(d.vout[0]); });

    const auto twice = [](const T& x)
    { return static_cast<T>(x + x); };
    compare(name("transform"), many, [&]
        { keep(std::transform(s.begin(), s.end(), d.out.begin(), twice)); }, [&]
        { keep(rng::transform(d.vout.begin(), v.begin(), v.end(), twice)); }, [&]
        { keep(rng::transform(d.vout.data(), v.data(), N, twice)); });
    compare(name("replace"), many, [&]
        { d.reset(s); std::replace(d.sw.begin(), d.sw.end(), five, none); do_not_optimize(d.sw[0]); }, [&]
        { d.vreset(s); rng::replace(d.vw.begin(), d.vw.end(), five, none); do_not_optimize(d.vw[0]); }, [&]
        { d.vreset(s); rng::replace(d.vw.data(), N, five, none); do_not_optimize(d.vw[0]); });
    compare(name("accumulate"), many, [&]
        { keep(std::accumulate(s.begin(), s.end(), T(0), add)); }, [&]
        { keep(rng::accumulate(v.begin(), v.end(), T(0), add)); });
    compare(name("partial_sum"), many, [&]
        { keep(std::partial_sum(s.begin(), s.end(), d.out.begin(), add)); }, [&]
        { keep(rng::partial_sum(v.begin(), v.end(), d.vout.begin(), add)); });

    //=========================================================================
    // order
    //=========================================================================

    compare(name("swap_ranges"), many, [&]
        { keep(std::swap_ranges(d.out.begin(), d.out.begin() + N, d.out.begin() + N)); }, [&]
        { keep(rng::swap(d.vout.begin(), d.vout.begin() + N, d.vout.begin() + N)); }, [&]
        { keep(rng::swap(d.vout.data(), d.vout.data() + N, N)); });
    compare(name("reverse"), many, [&]
        { std::reverse(d.sw.begin(), d.sw.end()); do_not_optimize(d.sw[0]); }, [&]
        { rng::reverse(d.vw.begin(), d.vw.end()); do_not_optimize(d.vw[0]); }, [&]
        { rng::reverse(d.vw.data(), N); do_not_optimize(d.vw[0]); });
    compare(name("reverse_copy"), many, [&]
        { keep(std::reverse_copy(s.begin(), s.end(), d.out.begin())); }, [&]
        { keep(rng::reverse_copy(d.vout.begin(), v.begin(), v.end())); }, [&]
        { keep(rng::reverse_copy(d.vout.data(), v.data(), N)); });
    compare(name("rotate by 10"), many, [&]
        { keep(std::rotate(d.sw.begin(), d.sw.begin() + 10, d.sw.end())); }, [&]
        { keep(rng::rotate(d.vw.begin(), d.vw.begin() + 10, d.vw.end())); }, [&]
        { keep(rng::rotate(d.vw.data(), N, 10)); });
    compare(name("rotate by a third"), many, [&]
        { keep(std::rotate(d.sw.begin(), d.sw.begin() + N / 3, d.sw.end())); }, [&]
        { keep(rng::rotate(d.vw.begin(), d.vw.begin() + N / 3, d.vw.end())); }, [&]
        { keep(rng::rotate(d.vw.data(), N, N / 3)); });
    compare(name("remove"), many, [&]
        { d.reset(s); keep(std::remove(d.sw.begin(), d.sw.end(), five)); }, [&]
        { d.vreset(s); keep(rng::remove(d.vw.begin(), d.vw.end(), five)); }, [&]
        { d.vreset(s); keep(rng::remove(d.vw.data(), N, five)); });
}

// Short ranges, which are what most calls get. The length changes from call to call, so
// that not always the same path is taken.
template <typename T>
void profile_short(const std::string& type)
{
    data<T> d(N);
    const size_t many = 20;
    const size_t calls = 1000;
    const T none = data<T>::none;
    const auto is_none = [](const T& x)
    { return x == data<T>::none; };

    const auto name = [&](const char* algorithm)
    { return std::string("short ") + algorithm + ", " + type; };
    const auto each = [&](auto call)
    {
        for (size_t i = 0; i < calls; ++i)
        {
            call(i * 7 % 24); // 0 to 23
        }
    };

    const T* const s = d.s.data();
    const T* const sorted = d.sorted.data();
    T* const out = d.out.data();
    T* const out2 = out + N;

    compare(name("find"), many, [&]
        { each([&](size_t n)
              { keep(std::find(s, s + n, none)); }); }, [&]
        { each([&](size_t n)
              { keep(rng::find(s, s + n, none)); }); }, [&]
        { each([&](size_t n)
              { keep(rng::find(s, n, none)); }); });
    compare(name("find_if"), many, [&]
        { each([&](size_t n)
              { keep(std::find_if(s, s + n, is_none)); }); }, [&]
        { each([&](size_t n)
              { keep(rng::find_if(s, s + n, is_none)); }); }, [&]
        { each([&](size_t n)
              { keep(rng::find_if(s, n, is_none)); }); });
    compare(name("equal"), many, [&]
        { each([&](size_t n)
              { keep(std::equal(s, s + n, s)); }); }, [&]
        { each([&](size_t n)
              { keep(rng::equal(s, s + n, s)); }); }, [&]
        { each([&](size_t n)
              { keep(rng::equal(s, s, n)); }); });
    compare(name("is_sorted"), many, [&]
        { each([&](size_t n)
              { keep(std::is_sorted(sorted, sorted + n)); }); }, [&]
        { each([&](size_t n)
              { keep(rng::is_sorted(sorted, sorted + n)); }); }, [&]
        { each([&](size_t n)
              { keep(rng::is_sorted(sorted, n)); }); });
    compare(name("min"), many, [&]
        { each([&](size_t n)
              { keep(std::min_element(s, s + n)); }); }, [&]
        { each([&](size_t n)
              { keep(rng::min(s, s + n)); }); });
    compare(name("copy"), many, [&]
        { each([&](size_t n)
              { keep(std::copy(s, s + n, out)); }); }, [&]
        { each([&](size_t n)
              { keep(rng::copy(out, s, s + n)); }); }, [&]
        { each([&](size_t n)
              { keep(rng::copy(out, s, n)); }); });
    compare(name("fill"), many, [&]
        { each([&](size_t n)
              { std::fill(out, out + n, none); do_not_optimize(out[0]); }); }, [&]
        { each([&](size_t n)
              { rng::fill(out, out + n, none); do_not_optimize(out[0]); }); }, [&]
        { each([&](size_t n)
              { rng::fill(out, n, none); do_not_optimize(out[0]); }); });
    compare(name("swap_ranges"), many, [&]
        { each([&](size_t n)
              { std::swap_ranges(out, out + n, out2); do_not_optimize(out[0]); }); }, [&]
        { each([&](size_t n)
              { rng::swap(out, out + n, out2); do_not_optimize(out[0]); }); }, [&]
        { each([&](size_t n)
              { rng::swap(out, out2, n); do_not_optimize(out[0]); }); });
    compare(name("reverse"), many, [&]
        { each([&](size_t n)
              { std::reverse(out, out + n); do_not_optimize(out[0]); }); }, [&]
        { each([&](size_t n)
              { rng::reverse(out, out + n); do_not_optimize(out[0]); }); }, [&]
        { each([&](size_t n)
              { rng::reverse(out, n); do_not_optimize(out[0]); }); });
}

// What depends on guessing branches. With few elements the processor learns the whole
// input by heart after some runs, and code with branches looks faster than it is.
template <typename T>
void profile_branches(const std::string& type)
{
    const size_t n = size_of_large;
    data<T> d(n);
    const size_t many = 20;
    const size_t few = 3;
    const auto name = [&](const char* algorithm)
    { return std::string(algorithm) + ", " + type; };
    const auto is_small = [](const T& x)
    { return x < static_cast<T>(50); };
    auto& s = d.s;

    compare(name("remove_if half"), many, [&]
        { d.reset(s); keep(std::remove_if(d.sw.begin(), d.sw.end(), is_small)); }, [&]
        { d.vreset(s); keep(rng::remove_if(d.vw.begin(), d.vw.end(), is_small)); }, [&]
        { d.vreset(s); keep(rng::remove_if(d.vw.data(), n, is_small)); });
    compare(name("unique"), many, [&]
        { d.reset(d.sorted); keep(std::unique(d.sw.begin(), d.sw.end())); }, [&]
        { d.vreset(d.sorted); keep(rng::unique(d.vw.begin(), d.vw.end())); }, [&]
        { d.vreset(d.sorted); keep(rng::unique(d.vw.data(), n)); });
    compare(name("partition"), many, [&]
        { d.reset(s); keep(std::partition(d.sw.begin(), d.sw.end(), is_small)); }, [&]
        { d.vreset(s); keep(rng::partition(d.vw.begin(), d.vw.end(), is_small)); }, [&]
        { d.vreset(s); keep(rng::partition(d.vw.data(), n, is_small)); });
    compare(name("stable_partition"), many, [&]
        { d.reset(s); keep(std::stable_partition(d.sw.begin(), d.sw.end(), is_small)); }, [&]
        { d.vreset(s); keep(rng::stable_partition(d.vw.begin(), d.vw.end(), is_small)); });

    //=========================================================================
    // sort, and sorted ranges
    //=========================================================================

    compare(name("sort"), few, [&]
        { d.reset(d.wide); std::sort(d.sw.begin(), d.sw.end()); do_not_optimize(d.sw[0]); }, [&]
        { d.vreset(d.wide); rng::sort(d.vw.begin(), d.vw.end()); do_not_optimize(d.vw[0]); });
    compare(name("sort, sorted"), few, [&]
        { d.reset(d.sorted); std::sort(d.sw.begin(), d.sw.end()); do_not_optimize(d.sw[0]); }, [&]
        { d.vreset(d.sorted); rng::sort(d.vw.begin(), d.vw.end()); do_not_optimize(d.vw[0]); });
    compare(name("stable_sort"), few, [&]
        { d.reset(d.wide); std::stable_sort(d.sw.begin(), d.sw.end()); do_not_optimize(d.sw[0]); }, [&]
        { d.vreset(d.wide); rng::stable_sort(d.vw.begin(), d.vw.end()); do_not_optimize(d.vw[0]); });
    compare(name("partial_sort 100"), few, [&]
        { d.reset(d.wide); std::partial_sort(d.sw.begin(), d.sw.begin() + 100, d.sw.end()); do_not_optimize(d.sw[0]); }, [&]
        { d.vreset(d.wide); rng::partial_sort(d.vw.begin(), d.vw.begin() + 100, d.vw.end()); do_not_optimize(d.vw[0]); });
    compare(name("nth_element"), few, [&]
        { d.reset(d.wide); std::nth_element(d.sw.begin(), d.sw.begin() + n / 2, d.sw.end()); do_not_optimize(d.sw[0]); }, [&]
        { d.vreset(d.wide); rng::nth_element(d.vw.begin(), d.vw.begin() + n / 2, d.vw.end()); do_not_optimize(d.vw[0]); });
    compare(name("make_heap"), few, [&]
        { d.reset(d.wide); std::make_heap(d.sw.begin(), d.sw.end()); do_not_optimize(d.sw[0]); }, [&]
        { d.vreset(d.wide); rng::make_heap(d.vw.begin(), d.vw.end()); do_not_optimize(d.vw[0]); });
    compare(name("make_heap + sort_heap"), few, [&]
        { d.reset(d.wide); std::make_heap(d.sw.begin(), d.sw.end()); std::sort_heap(d.sw.begin(), d.sw.end()); do_not_optimize(d.sw[0]); }, [&]
        { d.vreset(d.wide); rng::make_heap(d.vw.begin(), d.vw.end()); rng::sort_heap(d.vw.begin(), d.vw.end()); do_not_optimize(d.vw[0]); });

    compare(name("merge"), many, [&]
        { keep(std::merge(d.sorted.begin(), d.sorted.end(), d.sorted2.begin(), d.sorted2.end(), d.out.begin())); }, [&]
        { keep(rng::merge(d.vout.begin(), d.vsorted.begin(), d.vsorted.end(), d.vsorted2.begin(), d.vsorted2.end())); });
    compare(name("set_union"), many, [&]
        { keep(std::set_union(d.sorted.begin(), d.sorted.end(), d.sorted2.begin(), d.sorted2.end(), d.out.begin())); }, [&]
        { keep(rng::set_union(d.vout.begin(), d.vsorted.begin(), d.vsorted.end(), d.vsorted2.begin(), d.vsorted2.end())); });
    compare(name("set_intersection"), many, [&]
        { keep(std::set_intersection(d.sorted.begin(), d.sorted.end(), d.sorted2.begin(), d.sorted2.end(), d.out.begin())); }, [&]
        { keep(rng::set_intersection(d.vout.begin(), d.vsorted.begin(), d.vsorted.end(), d.vsorted2.begin(), d.vsorted2.end())); });
    compare(name("lower_bound x 256"), many, [&]
        { ptrdiff_t sum = 0; for (const T& q : d.queries) { sum += std::lower_bound(d.sorted.begin(), d.sorted.end(), q) - d.sorted.begin(); } keep(sum); }, [&]
        { ptrdiff_t sum = 0; for (const T& q : d.queries) { sum += rng::lower_bound(d.vsorted.begin(), d.vsorted.end(), q) - d.vsorted.begin(); } keep(sum); }, [&]
        { ptrdiff_t sum = 0; for (const T& q : d.queries) { sum += rng::lower_bound(d.vsorted.data(), n, q) - d.vsorted.data(); } keep(sum); });
}

} // namespace

int main(int argc, char** argv)
{
    filter = argc > 1 ? argv[1] : "";

    if (!prof.start("profile_algorithm.csv"))
    {
        std::cerr << "could not open profile_algorithm.csv\n";
        return 1;
    }

    profile<unsigned char>("1 byte");
    profile_branches<unsigned char>("1 byte");
    profile_short<unsigned char>("1 byte");
    profile<int>("int");
    profile_branches<int>("int");
    profile_short<int>("int");
    profile<double>("double");
    profile_branches<double>("double");
    profile_short<double>("double");

    prof.summary();
    std::cout << "Each case is " << N << " elements, from remove_if to lower_bound " << size_of_large
              << ".\nShort: 1000 calls with 0 to 23 elements.\n";
    return 0;
}
