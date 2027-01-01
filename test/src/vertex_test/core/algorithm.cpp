#include <algorithm>
#include <forward_list>
#include <iterator>
#include <limits>
#include <list>
#include <map>
#include <numeric>
#include <random>
#include <string>
#include <utility>
#include <vector>

#include "vertex/core/algorithm.hpp"
#include "vertex/core/container/vector.hpp"
#include "vertex/core/memory/default_allocator.hpp"
#include "vertex_test/test.hpp"

namespace rng = vx::range;

namespace {

//=============================================================================
// helpers
//=============================================================================

using ints = std::vector<int>;

std::ptrdiff_t as_diff(size_t n)
{ return static_cast<std::ptrdiff_t>(n); }

// Only defines operator<. `id` tells apart elements that compare equal.
struct keyed
{
    int key;
    int id;

    constexpr bool operator<(const keyed& o) const
    { return key < o.key; }
};

struct by_key_greater
{
    constexpr bool operator()(const keyed& a, const keyed& b) const
    { return b.key < a.key; }
};

// Counts live objects
struct tracked
{
    static int live;
    int value;

    tracked() : value(7)
    { ++live; }
    tracked(const tracked& o) : value(o.value)
    { ++live; }
    tracked(tracked&& o) noexcept : value(o.value)
    {
        o.value = -1;
        ++live;
    }
    tracked& operator=(const tracked&) = default;
    tracked& operator=(tracked&& o) noexcept
    {
        value = o.value;
        o.value = -1;
        return *this;
    }
    ~tracked()
    { --live; }
};

int tracked::live = 0;

const auto is_even = [](int x)
{ return x % 2 == 0; };
const auto is_odd = [](int x)
{ return x % 2 != 0; };

//=============================================================================
// reference implementations
//
// Deliberately naive, so they are correct by inspection. They must not call
// into the library under test.
//=============================================================================

namespace ref {

// how many times each value appears (keys iterate in ascending order)
using histogram = std::map<int, size_t>;

histogram tally(const ints& v)
{
    histogram h;
    for (int x : v)
    {
        ++h[x];
    }
    return h;
}

// counting sort
ints sorted(const ints& v)
{
    ints out;
    for (const auto& entry : tally(v))
    {
        out.insert(out.end(), entry.second, entry.first);
    }
    return out;
}

ints reversed(const ints& v)
{
    return ints(v.rbegin(), v.rend());
}

// element `mid` becomes the first element
ints rotated(const ints& v, size_t mid)
{
    ints out;
    for (size_t i = 0; i < v.size(); ++i)
    {
        out.push_back(v[(i + mid) % v.size()]);
    }
    return out;
}

template <typename Pred>
ints keep_if(const ints& v, Pred pred)
{
    ints out;
    for (int x : v)
    {
        if (pred(x))
        {
            out.push_back(x);
        }
    }
    return out;
}

// removes consecutive duplicates
ints dedup(const ints& v)
{
    ints out;
    for (int x : v)
    {
        if (out.empty() || out.back() != x)
        {
            out.push_back(x);
        }
    }
    return out;
}

// index of the first element matching pred, or v.size()
template <typename Pred>
size_t first_where(const ints& v, Pred pred)
{
    size_t i = 0;
    while (i < v.size() && !pred(v[i]))
    {
        ++i;
    }
    return i;
}

template <typename Pred>
size_t count_where(const ints& v, Pred pred)
{
    return keep_if(v, pred).size();
}

size_t count(const ints& v, int value)
{
    return count_where(v, [value](int x)
        { return x == value; });
}

// index of the first smallest / largest element, or 0 if empty
size_t index_of_min(const ints& v)
{
    size_t best = 0;
    for (size_t i = 1; i < v.size(); ++i)
    {
        if (v[i] < v[best])
        {
            best = i;
        }
    }
    return best;
}

size_t index_of_max(const ints& v)
{
    size_t best = 0;
    for (size_t i = 1; i < v.size(); ++i)
    {
        if (v[best] < v[i])
        {
            best = i;
        }
    }
    return best;
}

// index of the first element equal to its successor, or v.size()
size_t first_adjacent(const ints& v)
{
    for (size_t i = 1; i < v.size(); ++i)
    {
        if (v[i - 1] == v[i])
        {
            return i - 1;
        }
    }
    return v.size();
}

// compares [first, last) element by element against the range at first2
template <typename It1, typename It2>
bool equal(It1 first, It1 last, It2 first2)
{
    for (; first != last; ++first, ++first2)
    {
        if (!(*first == *first2))
        {
            return false;
        }
    }
    return true;
}

// no child is greater than its parent
bool max_heap(const ints& v)
{
    for (size_t i = 1; i < v.size(); ++i)
    {
        if (v[(i - 1) / 2] < v[i])
        {
            return false;
        }
    }
    return true;
}

} // namespace ref

//=============================================================================
// input data
//=============================================================================

// Deterministic values with plenty of duplicates
ints random_ints(size_t n, unsigned seed, int max_value = 20)
{
    std::mt19937 gen(seed);
    ints v(n);
    for (int& x : v)
    {
        x = static_cast<int>(gen() % static_cast<unsigned>(max_value));
    }
    return v;
}

// Ascending by construction: each step adds 0, 1 or 2
ints sorted_ints(size_t n, unsigned seed)
{
    ints v = random_ints(n, seed, 3);
    int total = 0;
    for (int& x : v)
    {
        total += x;
        x = total;
    }
    return v;
}

// Fisher-Yates
ints shuffled(ints v, unsigned seed)
{
    std::mt19937 gen(seed);
    for (size_t i = v.size(); i > 1; --i)
    {
        std::swap(v[i - 1], v[gen() % i]);
    }
    return v;
}

// empty, tiny, around small-sort thresholds, and large
const size_t sizes[] = { 0, 1, 2, 3, 7, 15, 16, 17, 31, 32, 33, 100, 1000 };

// n copies of value followed by a -1 sentinel. Built by inserting in front of the
// sentinel so GCC doesn't warn about `n + 1` wrapping to an empty vector.
std::vector<int> with_sentinel(size_t n, int value)
{
    std::vector<int> v(1, -1);
    v.insert(v.begin(), n, value);
    return v;
}

} // namespace

//=============================================================================
// minmax
//=============================================================================

VX_TEST_CASE(test_min_max_values)
{
    const int a = 1;
    const int b = 2;
    VX_CHECK(&vx::min(a, b) == &a);
    VX_CHECK(&vx::max(a, b) == &b);

    // equal elements: both return the first
    const keyed x{ 5, 1 };
    const keyed y{ 5, 2 };
    VX_CHECK(vx::min(x, y).id == 1);
    VX_CHECK(vx::max(x, y).id == 1);
    VX_CHECK(vx::min_by(x, keyed{ 9, 3 }, by_key_greater{}).id == 3);

    const auto mm = vx::minmax(b, a);
    VX_CHECK(&mm.min == &a && &mm.max == &b);

    VX_STATIC_CHECK(vx::min(3, 4) == 3);
    VX_STATIC_CHECK(vx::max(3, 4) == 4);
    VX_STATIC_CHECK(vx::min(7) == 7);
    VX_STATIC_CHECK(vx::max(7) == 7);
    VX_STATIC_CHECK(vx::min(5, 2, 8) == 2);
    VX_STATIC_CHECK(vx::max(5, 2, 8) == 8);
    VX_STATIC_CHECK(vx::min(6, 4, 9, 1, 3) == 1);
    VX_STATIC_CHECK(vx::max(6, 4, 9, 1, 3) == 9);
}

VX_TEST_CASE(test_clamp)
{
    VX_STATIC_CHECK(vx::clamp(-5, 0, 10) == 0);
    VX_STATIC_CHECK(vx::clamp(15, 0, 10) == 10);
    VX_STATIC_CHECK(vx::clamp(5, 0, 10) == 5);
    VX_CHECK(vx::clamp(std::string("e"), std::string("b"), std::string("d")) == "d");
    VX_CHECK(vx::clamp(keyed{ 1, 7 }, keyed{ 1, 0 }, keyed{ 9, 0 }).id == 7);
}

VX_TEST_CASE(test_min_max_ranges)
{
    // repeated extremes: the first occurrence wins
    const ints fixed = { 3, 1, 4, 1, 5, 9, 2, 9 };
    VX_CHECK(rng::min(fixed.begin(), fixed.end()) == fixed.begin() + 1);
    VX_CHECK(rng::max(fixed.begin(), fixed.end()) == fixed.begin() + 5);

    for (size_t n : sizes)
    {
        const ints v = random_ints(n, 1);
        const int* p = v.data();

        if (n == 0)
        {
            VX_CHECK(rng::min(v.begin(), v.end()) == v.end());
            VX_CHECK(rng::max(v.begin(), v.end()) == v.end());
            continue;
        }

        const size_t lo = ref::index_of_min(v);
        const size_t hi = ref::index_of_max(v);

        VX_CHECK(rng::min(v.begin(), v.end()) == v.begin() + as_diff(lo));
        VX_CHECK(rng::max(v.begin(), v.end()) == v.begin() + as_diff(hi));
        VX_CHECK(rng::min(p, n) == p + lo);
        VX_CHECK(rng::max(p, n) == p + hi);

        const auto mm = rng::minmax(v.begin(), v.end());
        VX_CHECK(*mm.min == v[lo]);
        VX_CHECK(*mm.max == v[hi]);
    }
}

//=============================================================================
// find
//=============================================================================

VX_TEST_CASE(test_find_and_count_fixed)
{
    const int v[] = { 1, 3, 5, 6, 6, 3 };
    const size_t n = 6;

    VX_CHECK(rng::find(v, n, 3) == v + 1);
    VX_CHECK(rng::find(v, n, 4) == v + n);
    VX_CHECK(rng::find_if(v, n, is_even) == v + 3);
    VX_CHECK(rng::find_if_not(v, v + n, is_odd) == v + 3);
    VX_CHECK(rng::count(v, n, 3) == 2);
    VX_CHECK(rng::count_if(v, v + n, is_odd) == 4);
    VX_CHECK(rng::adjacent_find(v, v + n) == v + 3);

    VX_CHECK(rng::any_of(v, n, is_even));
    VX_CHECK(!rng::all_of(v, n, is_even));
    VX_CHECK(!rng::none_of(v, v + n, is_even));

    // empty ranges
    VX_CHECK(!rng::any_of(v, size_t(0), is_even));
    VX_CHECK(rng::all_of(v, size_t(0), is_even));
    VX_CHECK(rng::none_of(v, v, is_even));
}

VX_TEST_CASE(test_find_and_count)
{
    for (size_t n : sizes)
    {
        const ints v = random_ints(n, 2);
        const int* p = v.data();

        const size_t three = ref::first_where(v, [](int x)
            { return x == 3; });
        const size_t even = ref::first_where(v, is_even);
        const size_t odd = ref::first_where(v, is_odd);
        const size_t evens = ref::count_where(v, is_even);

        VX_CHECK(rng::find(v.begin(), v.end(), 3) == v.begin() + as_diff(three));
        VX_CHECK(rng::find(p, n, 3) == p + three);
        VX_CHECK(rng::find(p, n, -1) == p + n);
        VX_CHECK(rng::find_if(v.begin(), v.end(), is_even) == v.begin() + as_diff(even));
        VX_CHECK(rng::find_if(p, n, is_even) == p + even);
        VX_CHECK(rng::find_if_not(v.begin(), v.end(), is_even) == v.begin() + as_diff(odd));

        VX_CHECK(rng::count(p, n, 3) == ref::count(v, 3));
        VX_CHECK(rng::count_if(v.begin(), v.end(), is_odd) == n - evens);

        VX_CHECK(rng::any_of(p, n, is_even) == (evens != 0));
        VX_CHECK(rng::all_of(p, n, is_even) == (evens == n));
        VX_CHECK(rng::none_of(v.begin(), v.end(), is_even) == (evens == 0));

        VX_CHECK(rng::adjacent_find(v.begin(), v.end()) == v.begin() + as_diff(ref::first_adjacent(v)));
    }
}

VX_TEST_CASE(test_search_family)
{
    int hay[] = { 1, 2, 3, 1, 2, 3, 4 };
    const int needle[] = { 1, 2, 3 };
    const int missing[] = { 3, 2 };
    const int any[] = { 4, 3 };

    VX_CHECK(rng::search(hay, size_t(7), needle, size_t(3)) == hay);
    VX_CHECK(rng::find_end(hay, size_t(7), needle, size_t(3)) == hay + 3);
    VX_CHECK(rng::search(hay, size_t(7), missing, size_t(2)) == hay + 7);
    VX_CHECK(rng::find_end(hay, size_t(7), missing, size_t(2)) == hay + 7);
    VX_CHECK(rng::search(hay, size_t(7), needle, size_t(0)) == hay);
    VX_CHECK(rng::find_first_of(hay, size_t(7), any, size_t(2)) == hay + 2);

    const std::list<int> l(hay, hay + 7);
    VX_CHECK(rng::search(l.begin(), l.end(), needle + 1, needle + 3) == std::next(l.begin(), 1));
    VX_CHECK(rng::find_end(l.begin(), l.end(), needle + 1, needle + 3) == std::next(l.begin(), 4));
}

//=============================================================================
// compare
//=============================================================================

VX_TEST_CASE(test_equal_mismatch_compare)
{
    const int a[] = { 1, 2, 3 };
    const int b[] = { 1, 2, 4 };

    VX_CHECK(rng::equal(a, b, size_t(2)));
    VX_CHECK(!rng::equal(a, b, size_t(3)));
    VX_CHECK(rng::equal(a, b, size_t(0)));
    VX_CHECK(!rng::equal(a, size_t(2), b, size_t(3)));
    VX_CHECK(rng::equal(a, a + 3, a));
    VX_CHECK(!rng::equal(a, a + 2, b, b + 3));

    const auto m = rng::mismatch(a, b, size_t(3));
    VX_CHECK(m.first == a + 2 && m.second == b + 2);
    const auto same = rng::mismatch(a, a, size_t(3));
    VX_CHECK(same.first == a + 3);

    VX_CHECK(rng::compare(a, b, size_t(3)) == -1);
    VX_CHECK(rng::compare(b, a, size_t(3)) == 1);
    VX_CHECK(rng::compare(a, a, size_t(3)) == 0);
    VX_CHECK(rng::compare(a, size_t(2), a, size_t(3)) == -1);
    VX_CHECK(rng::compare(a, a + 3, b, b + 3) == -1);
    VX_CHECK(rng::lexicographical_compare(a, a + 3, b, b + 3));
    VX_CHECK(!rng::lexicographical_compare(a, a + 3, a, a + 3));

    // signed values must not be ordered by their bytes
    const int neg[] = { -1 };
    const int pos[] = { 1 };
    VX_CHECK(rng::compare(neg, pos, size_t(1)) == -1);
}

VX_TEST_CASE(test_is_permutation)
{
    // same values, different multiplicities
    const ints x = { 1, 1, 2 };
    const ints y = { 1, 2, 2 };
    VX_CHECK(!rng::is_permutation(x.begin(), x.end(), y.begin()));
    VX_CHECK(!rng::is_permutation(x.begin(), x.end(), y.begin(), y.end()));

    // different lengths
    VX_CHECK(!rng::is_permutation(x.begin(), x.end(), x.begin(), x.end() - 1));

    for (size_t n : sizes)
    {
        const ints v = random_ints(n, 3);
        ints w = shuffled(v, 4);

        VX_CHECK(rng::is_permutation(v.begin(), v.end(), w.begin()));
        VX_CHECK(rng::is_permutation(v.begin(), v.end(), w.begin(), w.end()));

        if (n != 0)
        {
            w[0] += 100;
            VX_CHECK(!rng::is_permutation(v.begin(), v.end(), w.begin()));
        }
    }
}

//=============================================================================
// binary search / partition
//=============================================================================

VX_TEST_CASE(test_binary_search_family)
{
    for (size_t n : sizes)
    {
        const ints v = sorted_ints(n, 5);
        const int* p = v.data();
        const int largest = n == 0 ? 0 : v.back();

        for (int x = -1; x <= largest + 1; ++x)
        {
            // in a sorted range, the bounds are found by counting
            const size_t lo = ref::count_where(v, [x](int e)
                { return e < x; });
            const size_t hi = ref::count_where(v, [x](int e)
                { return e <= x; });

            VX_CHECK(rng::lower_bound(v.begin(), v.end(), x) == v.begin() + as_diff(lo));
            VX_CHECK(rng::upper_bound(v.begin(), v.end(), x) == v.begin() + as_diff(hi));
            VX_CHECK(rng::lower_bound(p, n, x) == p + lo);
            VX_CHECK(rng::upper_bound(p, n, x) == p + hi);
            VX_CHECK(rng::binary_search(p, n, x) == (lo != hi));

            const auto r = rng::equal_range(v.begin(), v.end(), x);
            VX_CHECK(r.lower_bound == v.begin() + as_diff(lo));
            VX_CHECK(r.upper_bound == v.begin() + as_diff(hi));
        }
    }
}

VX_TEST_CASE(test_partition_family)
{
    for (size_t n : sizes)
    {
        const ints v = random_ints(n, 6);
        const ints evens = ref::keep_if(v, is_even);
        const ints odds = ref::keep_if(v, is_odd);
        const size_t split = evens.size();

        ints a = v;
        const auto mid = rng::partition(a.begin(), a.end(), is_even);
        VX_CHECK(mid == a.begin() + as_diff(split));
        VX_CHECK(std::none_of(a.begin(), mid, is_odd));
        VX_CHECK(std::none_of(mid, a.end(), is_even));
        VX_CHECK(ref::tally(a) == ref::tally(v));
        VX_CHECK(rng::is_partitioned(a.begin(), a.end(), is_even));
        VX_CHECK(rng::partition_point(a.begin(), a.end(), is_even) == mid);

        ints expected = evens;
        expected.insert(expected.end(), odds.begin(), odds.end());

        ints b = v;
        const auto got = rng::stable_partition(b.begin(), b.end(), is_even);
        VX_CHECK(b == expected);
        VX_CHECK(got == b.begin() + as_diff(split));
    }

    const ints mixed = { 2, 1, 4 };
    VX_CHECK(!rng::is_partitioned(mixed.begin(), mixed.end(), is_even));
}

//=============================================================================
// copy / move / shift
//=============================================================================

VX_TEST_CASE(test_copy_and_move)
{
    const ints src = random_ints(50, 7);
    ints dst(50, -1);

    VX_CHECK(rng::copy(dst.data(), src.data(), size_t(50)) == dst.data() + 50);
    VX_CHECK(dst == src);

    std::list<int> l(50);
    VX_CHECK(rng::copy(l.begin(), src.begin(), src.end()) == l.end());
    VX_CHECK(ref::equal(l.begin(), l.end(), src.begin()));
    dst.assign(50, -1);
    VX_CHECK(rng::copy_n(dst.begin(), l.begin(), size_t(50)) == dst.end());
    VX_CHECK(dst == src);

    const ints expected = ref::keep_if(src, is_even);
    ints evens(50, -1);
    const auto end = rng::copy_if(evens.begin(), src.begin(), src.end(), is_even);
    VX_CHECK(ints(evens.begin(), end) == expected);

    std::string from[] = { "a", "b", "c" };
    std::string to[3];
    VX_CHECK(rng::move(to, from, size_t(3)) == to + 3);
    VX_CHECK(to[0] == "a" && to[1] == "b" && to[2] == "c");
}

VX_TEST_CASE(test_overlapping_copy_and_move)
{
    int a[] = { 1, 2, 3, 4, 5 };
    rng::copy(a, a + 1, size_t(4)); // toward lower addresses
    VX_CHECK(ints(a, a + 5) == ints({ 2, 3, 4, 5, 5 }));

    int b[] = { 1, 2, 3, 4, 5 };
    VX_CHECK(rng::copy_backward(b + 5, b, size_t(4)) == b + 1);
    VX_CHECK(ints(b, b + 5) == ints({ 1, 1, 2, 3, 4 }));

    std::string s[] = { "a", "b", "c", "" };
    rng::move_backward(s + 4, s, size_t(3));
    VX_CHECK(s[1] == "a" && s[2] == "b" && s[3] == "c");
}

VX_TEST_CASE(test_uninitialized_and_relocate)
{
    tracked::live = 0;
    alignas(tracked) unsigned char raw_a[sizeof(tracked) * 4];
    alignas(tracked) unsigned char raw_b[sizeof(tracked) * 4];
    tracked* a = reinterpret_cast<tracked*>(raw_a);
    tracked* b = reinterpret_cast<tracked*>(raw_b);

    VX_CHECK(rng::construct(a, size_t(4)) == a + 4);
    VX_CHECK(tracked::live == 4);

    rng::copy_uninitialized(b, a, size_t(4));
    VX_CHECK(tracked::live == 8 && b[3].value == 7);
    rng::destroy(b, size_t(4));
    VX_CHECK(tracked::live == 4);

    rng::move_uninitialized(b, a, size_t(4));
    VX_CHECK(tracked::live == 8 && b[0].value == 7 && a[0].value == -1);
    rng::destroy(b, b + 4);

    // relocate moves and ends the lifetime of the source
    rng::relocate(b, a, size_t(4));
    VX_CHECK(tracked::live == 4);
    rng::destroy_n(b, size_t(4));
    VX_CHECK(tracked::live == 0);
}

VX_TEST_CASE(test_shift)
{
    int a[] = { 1, 2, 3, 0, 0 };
    VX_CHECK(rng::shift_forward(a, a + 3, size_t(2)) == a + 2);
    VX_CHECK(a[2] == 1 && a[3] == 2 && a[4] == 3);

    int b[] = { 0, 0, 1, 2, 3 };
    VX_CHECK(rng::shift_backward(b + 2, b + 5, size_t(2)) == b + 3);
    VX_CHECK(b[0] == 1 && b[1] == 2 && b[2] == 3);

    std::string s[] = { "a", "b", "" };
    rng::shift_forward(s, s + 2, size_t(1));
    VX_CHECK(s[1] == "a" && s[2] == "b");
}

//=============================================================================
// fill / generate / transform / replace
//=============================================================================

VX_TEST_CASE(test_fill_and_generate)
{
    for (size_t n : sizes)
    {
        // one extra element at the end to catch overruns
        const auto filled = [n](int value)
        { return with_sentinel(n, value); };

        ints v = with_sentinel(n, -1);
        rng::fill(v.data(), n, 5);
        VX_CHECK(v == filled(5));

        rng::fill(v.begin(), v.end() - 1, 0);
        VX_CHECK(v == filled(0));

        rng::fill_n(v.begin(), n, 9);
        VX_CHECK(v == filled(9));

        int next = 0;
        rng::generate(v.begin(), v.end(), [&next]()
            { return next++; });

        ints counting;
        for (size_t i = 0; i <= n; ++i)
        {
            counting.push_back(static_cast<int>(i));
        }
        VX_CHECK(v == counting);

        ints w(n + 1, -1);
        rng::iota(w.begin(), w.end(), 0);
        VX_CHECK(w == counting);
    }

    int out[4] = {};
    rng::generate_n(out, size_t(3), []()
        { return 2; });
    VX_CHECK(ints(out, out + 4) == ints({ 2, 2, 2, 0 }));
}

VX_TEST_CASE(test_transform_for_each_replace)
{
    const ints src = { 1, 2, 3, 2 };
    ints dst(4);

    rng::transform(dst.begin(), src.begin(), src.end(), [](int x)
        { return x * 2; });
    VX_CHECK(dst == ints({ 2, 4, 6, 4 }));

    rng::transform(dst.data(), src.data(), dst.data(), size_t(4), vx::plus<>{});
    VX_CHECK(dst == ints({ 3, 6, 9, 6 }));

    int sum = 0;
    rng::for_each(dst.begin(), dst.end(), [&sum](int x)
        { sum += x; });
    VX_CHECK(sum == 24);
    rng::for_each_n(dst.begin(), size_t(2), [](int& x)
        { x = 0; });
    VX_CHECK(dst == ints({ 0, 0, 9, 6 }));

    ints r = src;
    rng::replace(r.begin(), r.end(), 2, 8);
    VX_CHECK(r == ints({ 1, 8, 3, 8 }));
    rng::replace_if(r.data(), size_t(4), is_even, 0);
    VX_CHECK(r == ints({ 1, 0, 3, 0 }));
}

//=============================================================================
// remove / unique / reorder
//=============================================================================

VX_TEST_CASE(test_remove_and_unique)
{
    for (size_t n : sizes)
    {
        const ints v = random_ints(n, 8, 4);
        const ints without_two = ref::keep_if(v, [](int x)
            { return x != 2; });
        const ints odds = ref::keep_if(v, is_odd);
        const ints evens = ref::keep_if(v, is_even);
        const ints deduped = ref::dedup(v);

        ints a = v;
        a.erase(rng::remove(a.begin(), a.end(), 2), a.end());
        VX_CHECK(a == without_two);

        a = v;
        a.erase(rng::remove_if(a.begin(), a.end(), is_even), a.end());
        VX_CHECK(a == odds);

        a = v;
        a.erase(rng::unique(a.begin(), a.end()), a.end());
        VX_CHECK(a == deduped);

        ints out = with_sentinel(n, 0); // never empty
        out.erase(rng::unique_copy(out.begin(), v.begin(), v.end()), out.end());
        VX_CHECK(out == deduped);

        out.assign(n, 0);
        out.erase(rng::remove_copy(out.begin(), v.begin(), v.end(), 2), out.end());
        VX_CHECK(out == without_two);

        out.assign(n, 0);
        out.erase(rng::remove_copy_if(out.begin(), v.begin(), v.end(), is_odd), out.end());
        VX_CHECK(out == evens);
    }
}

VX_TEST_CASE(test_reverse_and_rotate)
{
    for (size_t n : { size_t(0), size_t(1), size_t(2), size_t(9), size_t(40) })
    {
        const ints v = random_ints(n, 9);
        const ints backwards = ref::reversed(v);

        ints a = v;
        rng::reverse(a.begin(), a.end());
        VX_CHECK(a == backwards);

        ints out(n);
        rng::reverse_copy(out.begin(), v.begin(), v.end());
        VX_CHECK(out == backwards);

        for (size_t mid = 0; mid <= n; ++mid)
        {
            const ints e = ref::rotated(v, mid);

            a = v;
            VX_CHECK(rng::rotate(a.data(), n, mid) == a.data() + (n - mid));
            VX_CHECK(a == e);

            std::forward_list<int> f(v.begin(), v.end());
            rng::rotate(f.begin(), std::next(f.begin(), as_diff(mid)), f.end());
            VX_CHECK(ints(f.begin(), f.end()) == e);

            out.assign(n, 0);
            rng::rotate_copy(out.data(), v.data(), n, mid);
            VX_CHECK(out == e);
        }
    }
}

VX_TEST_CASE(test_swap_ranges)
{
    int a[] = { 1, 2, 3 };
    int b[] = { 4, 5, 6 };
    VX_CHECK(rng::swap(a, b, size_t(2)) == a + 2);
    VX_CHECK(a[0] == 4 && a[1] == 5 && a[2] == 3);
    VX_CHECK(b[0] == 1 && b[1] == 2 && b[2] == 6);
}

//=============================================================================
// sort / heap
//=============================================================================

VX_TEST_CASE(test_sort_family)
{
    for (size_t n : sizes)
    {
        const ints v = random_ints(n, 10, 1000);
        const ints e = ref::sorted(v);
        const ints descending = ref::reversed(e);

        ints a = v;
        rng::sort(a.begin(), a.end());
        VX_CHECK(a == e);
        VX_CHECK(rng::is_sorted(a.begin(), a.end()));

        a = v;
        rng::sort(a.data(), n, vx::greater<>{});
        VX_CHECK(a == descending);
        VX_CHECK(rng::is_sorted(a.data(), n, vx::greater<>{}));

        // already sorted, reversed and all equal inputs
        a = e;
        rng::sort(a.begin(), a.end());
        VX_CHECK(a == e);
        a = descending;
        rng::sort(a.begin(), a.end());
        VX_CHECK(a == e);
        a.assign(n, 3);
        rng::sort(a.begin(), a.end());
        VX_CHECK(a == ints(n, 3));

        a = v;
        rng::stable_sort(a.begin(), a.end());
        VX_CHECK(a == e);

        for (size_t k : { size_t(0), n / 2, n })
        {
            a = v;
            rng::partial_sort(a.begin(), a.begin() + as_diff(k), a.end());
            VX_CHECK(ints(a.begin(), a.begin() + as_diff(k)) == ints(e.begin(), e.begin() + as_diff(k)));
            VX_CHECK(ref::sorted(a) == e); // nothing lost or duplicated

            if (k < n)
            {
                a = v;
                rng::nth_element(a.begin(), a.begin() + as_diff(k), a.end());
                VX_CHECK(a[k] == e[k]);
                VX_CHECK(ref::sorted(a) == e);
                for (size_t i = 0; i < n; ++i)
                {
                    VX_CHECK(i < k ? a[i] <= a[k] : a[k] <= a[i]);
                }
            }
        }
    }

    const int unsorted[] = { 1, 3, 2 };
    VX_CHECK(!rng::is_sorted(unsorted, size_t(3), vx::greater<>{}));
    VX_CHECK(!rng::is_sorted(unsorted, unsorted + 3));
}

VX_TEST_CASE(test_stable_sort_keeps_order)
{
    std::vector<keyed> v;
    for (int i = 0; i < 200; ++i)
    {
        v.push_back({ (i * 7) % 5, i });
    }

    // keys in ascending order, ids in their original order within each key
    std::vector<keyed> e;
    for (int key = 0; key < 5; ++key)
    {
        for (const keyed& k : v)
        {
            if (k.key == key)
            {
                e.push_back(k);
            }
        }
    }

    rng::stable_sort(v.begin(), v.end());

    for (size_t i = 0; i < v.size(); ++i)
    {
        VX_CHECK(v[i].key == e[i].key && v[i].id == e[i].id);
    }
}

VX_TEST_CASE(test_heap)
{
    for (size_t n : sizes)
    {
        const ints v = random_ints(n, 11);
        const ints e = ref::sorted(v);

        ints a = v;
        rng::make_heap(a.begin(), a.end());
        VX_CHECK(ref::max_heap(a));
        VX_CHECK(ref::sorted(a) == e);
        rng::sort_heap(a.begin(), a.end());
        VX_CHECK(a == e);

        a.clear();
        for (int x : v)
        {
            a.push_back(x);
            rng::push_heap(a.begin(), a.end());
            VX_CHECK(ref::max_heap(a));
        }
        VX_CHECK(ref::sorted(a) == e);

        // popping must yield the values from largest to smallest
        for (size_t left = n; left > 0; --left)
        {
            rng::pop_heap(a.begin(), a.end());
            VX_CHECK(a.back() == e[left - 1]);
            a.pop_back();
            VX_CHECK(ref::max_heap(a));
        }
    }
}

//=============================================================================
// merge / set operations / numeric
//=============================================================================

VX_TEST_CASE(test_merge_and_sets)
{
    for (size_t n : sizes)
    {
        const ints a = sorted_ints(n, 12);
        const ints b = sorted_ints(n / 2 + 3, 13);

        ints joined = a;
        joined.insert(joined.end(), b.begin(), b.end());
        const ints merged = ref::sorted(joined);

        ints out(joined.size());
        VX_CHECK(rng::merge(out.begin(), a.begin(), a.end(), b.begin(), b.end()) == out.end());
        VX_CHECK(out == merged);

        rng::inplace_merge(joined.begin(), joined.begin() + as_diff(a.size()), joined.end());
        VX_CHECK(joined == merged);

        // a value appearing i times in a and j times in b appears
        // max(i, j), min(i, j) or i - j (if positive) times
        const ref::histogram in_a = ref::tally(a);
        const ref::histogram in_b = ref::tally(b);
        ints unite, intersect, subtract;

        for (const auto& entry : ref::tally(merged))
        {
            const int x = entry.first;
            const size_t i = ref::count(a, x);
            const size_t j = ref::count(b, x);

            unite.insert(unite.end(), i > j ? i : j, x);
            intersect.insert(intersect.end(), i < j ? i : j, x);
            subtract.insert(subtract.end(), i > j ? i - j : 0, x);
        }

        auto end = rng::set_union(out.begin(), a.begin(), a.end(), b.begin(), b.end());
        VX_CHECK(ints(out.begin(), end) == unite);

        end = rng::set_intersection(out.begin(), a.begin(), a.end(), b.begin(), b.end());
        VX_CHECK(ints(out.begin(), end) == intersect);

        end = rng::set_difference(out.begin(), a.begin(), a.end(), b.begin(), b.end());
        VX_CHECK(ints(out.begin(), end) == subtract);
    }
}

VX_TEST_CASE(test_merge_and_sets_fixed)
{
    const ints a = { 1, 2, 2, 2, 5 };
    const ints b = { 2, 3, 5, 5 };
    ints out(9);

    auto end = rng::merge(out.begin(), a.begin(), a.end(), b.begin(), b.end());
    VX_CHECK(ints(out.begin(), end) == ints({ 1, 2, 2, 2, 2, 3, 5, 5, 5 }));

    end = rng::set_union(out.begin(), a.begin(), a.end(), b.begin(), b.end());
    VX_CHECK(ints(out.begin(), end) == ints({ 1, 2, 2, 2, 3, 5, 5 }));

    end = rng::set_intersection(out.begin(), a.begin(), a.end(), b.begin(), b.end());
    VX_CHECK(ints(out.begin(), end) == ints({ 2, 5 }));

    end = rng::set_difference(out.begin(), a.begin(), a.end(), b.begin(), b.end());
    VX_CHECK(ints(out.begin(), end) == ints({ 1, 2, 2 }));
}

VX_TEST_CASE(test_numeric)
{
    const ints v = { 1, 2, 3, 4 };

    VX_CHECK(rng::accumulate(v.begin(), v.end(), 0) == 10);
    VX_CHECK(rng::accumulate(v.begin(), v.end(), 1, vx::multiplies<>{}) == 24);
    VX_CHECK(rng::accumulate(v.begin(), v.begin(), 5) == 5);
    VX_CHECK(rng::inner_product(v.begin(), v.end(), v.begin(), 0) == 30);

    ints out(4);
    VX_CHECK(rng::partial_sum(v.begin(), v.end(), out.begin()) == out.end());
    VX_CHECK(out == ints({ 1, 3, 6, 10 }));
    rng::partial_sum(v.begin(), v.end(), out.begin(), vx::multiplies<>{});
    VX_CHECK(out == ints({ 1, 2, 6, 24 }));
}

//=============================================================================
// pointer and size overloads
//=============================================================================

VX_TEST_CASE(test_binary_search_overloads)
{
    int a[] = { 1, 2, 2, 2, 5 };
    const auto less = [](int x, int y)
    { return x < y; };

    const auto r = rng::equal_range(a, 5, 2);
    VX_CHECK(r.lower_bound == a + 1 && r.upper_bound == a + 4);
    const auto missing = rng::equal_range(a, 5, 3, less);
    VX_CHECK(missing.lower_bound == a + 4 && missing.upper_bound == a + 4);

    VX_CHECK(rng::partition_point(a, 5, [](int x) { return x < 2; }) == a + 1);
    VX_CHECK(rng::partition_point(a, 0, is_even) == a);

    const std::list<int> l(a, a + 5);
    VX_CHECK(rng::binary_search(l.begin(), l.end(), 5));
    VX_CHECK(!rng::binary_search(l.begin(), l.end(), 4, less));
}

VX_TEST_CASE(test_compare_overloads)
{
    const int a[] = { 1, 2, 3 };
    const int b[] = { 1, 2, 4 };
    const auto greater = [](int x, int y)
    { return x > y; };
    const auto same = [](int x, int y)
    { return x == y; };

    VX_CHECK(rng::compare(a, b, 3, greater) == 1);
    VX_CHECK(rng::compare(a, 2, b, 3, greater) == -1);
    VX_CHECK(rng::equal(a, b, 2, same));
    VX_CHECK(!rng::equal(a, b, 3, same));
    VX_CHECK(rng::mismatch(a, b, 3, same).first == a + 2);

    const std::list<int> la(a, a + 3);
    const std::list<int> lb(b, b + 3);
    VX_CHECK(rng::equal(la.begin(), la.end(), la.begin()));
    VX_CHECK(!rng::equal(la.begin(), la.end(), lb.begin()));
    VX_CHECK(rng::equal(la.begin(), la.end(), la.begin(), same));
    VX_CHECK(!rng::equal(la.begin(), la.end(), lb.begin(), same));
    VX_CHECK(rng::lexicographical_compare(lb.begin(), lb.end(), la.begin(), la.end(), greater));
    VX_CHECK(!rng::lexicographical_compare(la.begin(), la.end(), la.begin(), la.end(), greater));
    VX_CHECK(*rng::mismatch(la.begin(), la.end(), lb.begin()).first == 3);
    VX_CHECK(*rng::mismatch(la.begin(), la.end(), lb.begin(), same).second == 4);
    VX_CHECK(*rng::mismatch(la.begin(), la.end(), lb.begin(), lb.end()).first == 3);
}

// larger than one memcmp block, so whole blocks are skipped first
VX_TEST_CASE(test_mismatch_large)
{
    std::vector<int> a(1000, 1);
    std::vector<int> b(a);
    VX_CHECK(rng::mismatch(a.data(), b.data(), a.size()).first == a.data() + 1000);
    b[777] = 2;
    VX_CHECK(rng::mismatch(a.data(), b.data(), a.size()).first == a.data() + 777);
}

// std::string is not trivially copyable, so these take the element loops
VX_TEST_CASE(test_non_trivial_element_loops)
{
    const std::string src[] = { "a", "b", "c" };
    std::string dst[3];

    VX_CHECK(rng::copy(dst, src, 3) == dst + 3);
    VX_CHECK(rng::equal(dst, src, 3));
    VX_CHECK(rng::mismatch(dst, src, 3).first == dst + 3);

    std::string back[3];
    VX_CHECK(rng::copy_backward(back + 3, src, 3) == back);
    VX_CHECK(rng::equal(back, src, 3));

    std::string x[] = { "1", "2" };
    std::string y[] = { "3", "4" };
    VX_CHECK(rng::swap(x, y, 2) == x + 2);
    VX_CHECK(x[0] == "3" && y[1] == "2");

    std::string s[] = { "", "a", "b" };
    VX_CHECK(rng::shift_backward(s + 1, s + 3, 1) == s + 2);
    VX_CHECK(s[0] == "a" && s[1] == "b");
}

VX_TEST_CASE(test_copy_overloads)
{
    int a[] = { 1, 2, 3, 4 };
    int out[4] = {};

    VX_CHECK(rng::copy_or_move(out, a, 4) == out + 4);
    VX_CHECK(rng::equal(out, a, 4));
    VX_CHECK(rng::copy_if(out, a, 4, is_even) == out + 2);
    VX_CHECK(out[0] == 2 && out[1] == 4);
    VX_CHECK(rng::copy_or_move_backward(out + 4, a, 4) == out);

    const std::list<int> l(a, a + 4);
    ints v(4);
    VX_CHECK(rng::copy_backward(v.end(), l.begin(), l.end()) == v.begin());
    VX_CHECK(v == ints({ 1, 2, 3, 4 }));
    ints w(4);
    VX_CHECK(rng::move_n(w.begin(), l.begin(), 4) == w.end());
    VX_CHECK(w == v);
    VX_CHECK(rng::copy_or_move(w.begin(), l.begin(), l.end()) == w.end());
    VX_CHECK(rng::copy_or_move_backward(w.end(), v.begin(), v.end()) == w.begin());

    ints u(4);
    VX_CHECK(rng::copy_uninitialized(u.begin(), l.begin(), l.end()) == u.end());
    VX_CHECK(u == v);
    VX_CHECK(rng::copy_uninitialized_n(u.begin(), l.begin(), 4) == u.end());
    VX_CHECK(rng::copy_or_move_uninitialized(out, a, 4) == out + 4);
    VX_CHECK(rng::copy_or_move_uninitialized(u.begin(), l.begin(), l.end()) == u.end());
    VX_CHECK(u == v);
}

VX_TEST_CASE(test_lifetime_iterator_overloads)
{
    VX_CHECK(tracked::live == 0);
    {
        alignas(tracked) unsigned char raw_a[2 * sizeof(tracked)];
        alignas(tracked) unsigned char raw_b[2 * sizeof(tracked)];
        tracked* a = reinterpret_cast<tracked*>(raw_a);
        tracked* b = reinterpret_cast<tracked*>(raw_b);
        std::reverse_iterator<tracked*> first(a + 2);
        std::reverse_iterator<tracked*> last(a);

        VX_CHECK(rng::construct(first, last) == last);
        VX_CHECK(tracked::live == 2);
        rng::relocate(b, std::make_move_iterator(a), std::make_move_iterator(a + 2));
        VX_CHECK(tracked::live == 2);
        VX_CHECK(b[0].value == 7 && b[1].value == 7);
        rng::destroy(b, 2);
    }
    VX_CHECK(tracked::live == 0);
}

VX_TEST_CASE(test_shift_uninitialized)
{
    // non-trivial: slots outside the source range are raw memory
    VX_CHECK(tracked::live == 0);
    {
        alignas(tracked) unsigned char raw[4 * sizeof(tracked)];
        tracked* p = reinterpret_cast<tracked*>(raw);
        rng::construct(p, 2);

        VX_CHECK(rng::shift_forward_uninitialized(p, p + 2, 2) == p + 2);
        VX_CHECK(p[2].value == 7 && p[3].value == 7);
        rng::destroy(p, 2);
        VX_CHECK(rng::shift_backward_uninitialized(p + 2, p + 4, 2) == p + 2);
        VX_CHECK(p[0].value == 7 && p[1].value == 7);
        rng::destroy(p, 4);
    }
    VX_CHECK(tracked::live == 0);

    // trivial: memmove path
    int n[4] = { 1, 2, 0, 0 };
    rng::shift_forward_uninitialized(n, n + 2, 2);
    VX_CHECK(n[2] == 1 && n[3] == 2);
    rng::shift_backward_uninitialized(n + 2, n + 4, 2);
    VX_CHECK(n[0] == 1 && n[1] == 2);
}

VX_TEST_CASE(test_fill_and_generate_overloads)
{
    int a[3] = {};
    int n = 0;
    const auto next = [&n]()
    { return ++n; };

    VX_CHECK(rng::generate(a, 3, next) == a + 3);
    VX_CHECK(a[0] == 1 && a[2] == 3);

    VX_CHECK(rng::fill_uninitialized(a, 3, 0) == a + 3); // all-zero memset
    VX_CHECK(a[0] == 0 && a[2] == 0);
    VX_CHECK(rng::fill_uninitialized(a, a + 3, 9) == a + 3); // loop
    VX_CHECK(a[0] == 9 && a[2] == 9);

    unsigned char bytes[3] = {};
    rng::fill_uninitialized(bytes, bytes + 3, static_cast<unsigned char>(5)); // memset
    VX_CHECK(bytes[0] == 5 && bytes[2] == 5);
}

VX_TEST_CASE(test_find_overloads)
{
    int a[] = { 1, 2, 2, 3 };
    const int needle[] = { 2, 3 };
    const auto same = [](int x, int y)
    { return x == y; };
    const std::list<int> l(a, a + 4);
    const std::list<int> n(needle, needle + 2);

    VX_CHECK(rng::count(l.begin(), l.end(), 2) == 2);
    VX_CHECK(rng::count_if(a, 4, is_odd) == 2);
    VX_CHECK(rng::any_of(l.begin(), l.end(), is_even));
    VX_CHECK(!rng::all_of(l.begin(), l.end(), is_even));
    VX_CHECK(!rng::none_of(a, 4, is_even));
    VX_CHECK(rng::adjacent_find(a, 4) == a + 1);
    VX_CHECK(rng::adjacent_find(a, 4, same) == a + 1);
    VX_CHECK(*rng::adjacent_find(l.begin(), l.end(), same) == 2);

    VX_CHECK(rng::search(a, 4, needle, 2, same) == a + 2);
    VX_CHECK(rng::search(a, 1, needle, 2, same) == a + 1); // needle too long
    VX_CHECK(rng::search(a, 1, needle, 2) == a + 1);
    VX_CHECK(*rng::search(l.begin(), l.end(), n.begin(), n.end(), same) == 2);
    VX_CHECK(rng::find_end(a, 4, needle, 2, same) == a + 2);
    VX_CHECK(rng::find_end(a, 1, needle, 2, same) == a + 1);
    VX_CHECK(*rng::find_end(l.begin(), l.end(), n.begin(), n.end(), same) == 2);
    VX_CHECK(rng::find_end(l.begin(), l.end(), n.begin(), n.begin(), same) == l.end());
    VX_CHECK(rng::find_first_of(a, 4, needle, 2, same) == a + 1);
    VX_CHECK(*rng::find_first_of(l.begin(), l.end(), n.begin(), n.end()) == 2);
    VX_CHECK(*rng::find_first_of(l.begin(), l.end(), n.begin(), n.end(), same) == 2);
}

VX_TEST_CASE(test_minmax_overloads)
{
    const int a[] = { 3, 1, 4 };
    const auto greater = [](int x, int y)
    { return x > y; };

    VX_CHECK(rng::min(a, 3, greater) == a + 2);
    VX_CHECK(rng::max(a, 3, greater) == a + 1);
    VX_CHECK(rng::minmax(a, 3).min == a + 1);
    VX_CHECK(rng::minmax(a, 3).max == a + 2);
    VX_CHECK(rng::minmax(a, 3, greater).min == a + 2);
    VX_CHECK(rng::minmax(a, 0).min == a);
    VX_CHECK(vx::min_by(3, 1, greater) == 3);
    VX_CHECK(vx::max_by(3, 1, greater) == 1);
    VX_CHECK(vx::minmax(3, 1, greater).min == 3);
    VX_CHECK(vx::clamp(5, 4, 1, greater) == 4);
}

VX_TEST_CASE(test_numeric_overloads)
{
    const int a[] = { 1, 2, 3 };
    VX_CHECK(rng::inner_product(a, a + 3, a, 1, vx::multiplies<>{}, vx::plus<>{}) == 48);

    int out = -1;
    VX_CHECK(rng::partial_sum(a, a, &out) == &out);
    VX_CHECK(rng::partial_sum(a, a, &out, vx::multiplies<>{}) == &out);
    VX_CHECK(out == -1);
}

VX_TEST_CASE(test_partition_and_permutation_overloads)
{
    int a[] = { 1, 2, 3, 4, 5 };
    int* mid = rng::partition(a, 5, is_even);
    VX_CHECK(mid == a + 2);
    VX_CHECK(rng::is_partitioned(a, a + 5, is_even));

    int b[] = { 1, 2, 3, 4, 5 };
    VX_CHECK(rng::stable_partition(b, 5, is_even) == b + 2);
    VX_CHECK(ints(b, b + 5) == ints({ 2, 4, 1, 3, 5 }));

    // the no-memory fallback, called directly since allocation can't be failed here
    int c[] = { 1, 2, 3, 4, 5 };
    VX_CHECK(rng::detail::stable_partition_inplace(c, c + 5, 5, is_even) == c + 2);
    VX_CHECK(ints(c, c + 5) == ints({ 2, 4, 1, 3, 5 }));

    const int x[] = { 1, 2, 3 };
    const int y[] = { 3, 1, 2 };
    const auto same = [](int l, int r)
    { return l == r; };
    VX_CHECK(rng::is_permutation(x, x + 3, y, same));
    VX_CHECK(rng::is_permutation(x, x + 3, y, y + 3, same));
    VX_CHECK(!rng::is_permutation(x, x + 3, y, y + 2, same));
}

VX_TEST_CASE(test_remove_overloads)
{
    const auto same = [](int x, int y)
    { return x == y; };

    int a[] = { 1, 2, 1, 3 };
    VX_CHECK(rng::remove(a, 4, 1) == a + 2);
    VX_CHECK(a[0] == 2 && a[1] == 3);

    int b[] = { 1, 2, 3, 4 };
    VX_CHECK(rng::remove_if(b, 4, is_odd) == b + 2);
    VX_CHECK(b[0] == 2 && b[1] == 4);
    VX_CHECK(rng::remove_if(b, 2, is_odd) == b + 2);

    int c[] = { 1, 1, 2, 2, 3 };
    VX_CHECK(rng::unique(c, 5) == c + 3);
    VX_CHECK(ints(c, c + 3) == ints({ 1, 2, 3 }));
    VX_CHECK(rng::unique(c, 3) == c + 3);

    int d[] = { 1, 1, 2, 2, 3 };
    VX_CHECK(rng::unique(d, 5, same) == d + 3);
    VX_CHECK(rng::unique(d, 3, same) == d + 3);

    int e[] = { 1, 1, 2, 2, 3 };
    VX_CHECK(rng::unique(e, e + 5, same) == e + 3);
    VX_CHECK(rng::unique(e, e + 3, same) == e + 3);

    const int src[] = { 1, 1, 2, 1 };
    int out[4] = {};
    VX_CHECK(rng::remove_copy(out, src, 4, 1) == out + 1);
    VX_CHECK(out[0] == 2);
    VX_CHECK(rng::remove_copy_if(out, src, 4, is_even) == out + 3);
    VX_CHECK(rng::unique_copy(out, src, 4) == out + 3);
    VX_CHECK(rng::unique_copy(out, src, 0) == out);
    VX_CHECK(rng::unique_copy(out, src, 4, same) == out + 3);
    VX_CHECK(rng::unique_copy(out, src, 0, same) == out);
    VX_CHECK(rng::unique_copy(out, src, src + 4, same) == out + 3);
    VX_CHECK(rng::unique_copy(out, src, src, same) == out);
}

VX_TEST_CASE(test_reorder_overloads)
{
    int a[] = { 1, 2, 3 };
    rng::reverse(a, 3);
    VX_CHECK(ints(a, a + 3) == ints({ 3, 2, 1 }));

    int out[3] = {};
    VX_CHECK(rng::reverse_copy(out, a, 3) == out + 3);
    VX_CHECK(ints(out, out + 3) == ints({ 1, 2, 3 }));

    const std::list<int> l(out, out + 3);
    ints v(3);
    VX_CHECK(rng::rotate_copy(v.begin(), l.begin(), std::next(l.begin()), l.end()) == v.end());
    VX_CHECK(v == ints({ 2, 3, 1 }));

    std::list<int> x = { 1, 2 };
    std::list<int> y = { 3, 4 };
    VX_CHECK(rng::swap(x.begin(), x.end(), y.begin()) == x.end());
    VX_CHECK(x.front() == 3 && y.back() == 2);

    ints p = { 1, 2 };
    ints q = { 3, 4 };
    rng::swap(p.begin(), p.end(), q.begin()); // contiguous path
    VX_CHECK(p == ints({ 3, 4 }) && q == ints({ 1, 2 }));
}

// both sides exceed the 512 byte stack buffer, so rotate falls back to reversals
VX_TEST_CASE(test_rotate_large)
{
    ints v(1000);
    rng::iota(v.begin(), v.end(), 0);
    VX_CHECK(rng::rotate(v.data(), v.size(), 400) == v.data() + 600);
    VX_CHECK(v[0] == 400 && v[599] == 999 && v[600] == 0 && v[999] == 399);
}

VX_TEST_CASE(test_sort_overloads)
{
    const auto greater = [](int x, int y)
    { return x > y; };

    int a[] = { 3, 1, 2 };
    VX_CHECK(!rng::is_sorted(a, 3));
    rng::sort(a, 3);
    VX_CHECK(rng::is_sorted(a, 3));
    rng::sort(a, 3, greater);
    VX_CHECK(rng::is_sorted(a, 3, greater));
    rng::stable_sort(a, 3);
    VX_CHECK(rng::is_sorted(a, 3));
    rng::stable_sort(a, 3, greater);
    VX_CHECK(rng::is_sorted(a, 3, greater));

    // a depth limit of zero forces the heap sort fallback
    ints v(100);
    rng::iota(v.begin(), v.end(), 0);
    rng::reverse(v.begin(), v.end());
    rng::detail::introsort_loop(v.begin(), v.end(), 0, vx::less<>{});
    VX_CHECK(rng::is_sorted(v.begin(), v.end()));
}

// a zero capacity buffer forces the merge to work without extra memory
VX_TEST_CASE(test_stable_sort_without_buffer)
{
    std::vector<keyed> v;
    for (int i = 0; i < 200; ++i)
    {
        v.push_back({ (i * 37) % 10, i });
    }

    keyed* no_buffer = nullptr;
    rng::detail::stable_sort_rec(v.begin(), v.end(), no_buffer, 0, vx::less<>{});

    bool stable = true;
    for (size_t i = 1; i < v.size(); ++i)
    {
        stable = stable && (v[i - 1].key < v[i].key || (v[i - 1].key == v[i].key && v[i - 1].id < v[i].id));
    }
    VX_CHECK(stable);
}

VX_TEST_CASE(test_transform_overloads)
{
    int a[] = { 1, 2, 1 };
    rng::replace(a, 3, 1, 5);
    VX_CHECK(ints(a, a + 3) == ints({ 5, 2, 5 }));

    int sum = 0;
    rng::for_each(a, 3, [&sum](int x) { sum += x; });
    VX_CHECK(sum == 12);

    int out[3] = {};
    VX_CHECK(rng::transform(out, a, 3, [](int x) { return x * 2; }) == out + 3);
    VX_CHECK(ints(out, out + 3) == ints({ 10, 4, 10 }));

    std::list<int> l = { 1, 2, 3 };
    rng::replace_if(l.begin(), l.end(), is_odd, 0);
    VX_CHECK(l.front() == 0 && l.back() == 0);
    VX_CHECK(rng::transform(out, l.begin(), l.end(), l.begin(), vx::plus<>{}) == out + 3);
    VX_CHECK(ints(out, out + 3) == ints({ 0, 4, 0 }));
}

//=============================================================================
// random input, compared with std
//=============================================================================

// Many sizes, because tails and short ranges take different paths.
template <typename T>
void check_against_std(std::mt19937& gen)
{
    const auto value = [&](unsigned range)
    { return static_cast<T>(static_cast<int>(gen() % range) - static_cast<int>(range / 2)); };

    for (size_t round = 0; round < 1500; ++round)
    {
        const size_t n = round % 5 == 0 ? gen() % 1500 : gen() % 150;
        const unsigned range = round % 3 == 0 ? 3 : (round % 3 == 1 ? 20 : 250);
        const size_t k = n == 0 ? 0 : gen() % n;

        std::vector<T> a(n + 1); // one more: data() is never null
        for (T& x : a)
        {
            x = value(range);
        }

        const T v = value(range);
        const T* const f = a.data();
        const T* const l = f + n;
        const std::list<T> list(f, l);
        const auto at = [&](typename std::list<T>::const_iterator it)
        { return f + std::distance(list.begin(), it); };

        const auto greater_than_v = [&](const T& x)
        { return v < x; };

        // find
        VX_CHECK(rng::find(f, l, v) == std::find(f, l, v));
        VX_CHECK(rng::find(f, n, v) == std::find(f, l, v));
        VX_CHECK(at(rng::find(list.begin(), list.end(), v)) == std::find(f, l, v));
        VX_CHECK(rng::adjacent_find(f, l) == std::adjacent_find(f, l));
        VX_CHECK(rng::adjacent_find(f, l, vx::less<>{}) == std::adjacent_find(f, l, std::less<>{}));
        VX_CHECK(rng::adjacent_find(f, l, vx::greater<>{}) == std::adjacent_find(f, l, std::greater<>{}));
        VX_CHECK(at(rng::adjacent_find(list.begin(), list.end())) == std::adjacent_find(f, l));

        // ranges in ranges: a piece of the range itself, so that there are matches
        const size_t length = (gen() % 40) < n - k ? gen() % 40 % (n - k + 1) : n - k;
        const T* const f2 = f + k;
        const T* const l2 = f2 + length;
        VX_CHECK(rng::search(f, l, f2, l2) == std::search(f, l, f2, l2));
        VX_CHECK(rng::find_end(f, l, f2, l2) == std::find_end(f, l, f2, l2));
        VX_CHECK(rng::find_first_of(f, l, f2, l2) == std::find_first_of(f, l, f2, l2));
        VX_CHECK(at(rng::find_end(list.begin(), list.end(), f2, l2)) == std::find_end(f, l, f2, l2));
        VX_CHECK(rng::lexicographical_compare(f, l, f2, l2) == std::lexicographical_compare(f, l, f2, l2));
        VX_CHECK(rng::lexicographical_compare(f2, l2, f, l) == std::lexicographical_compare(f2, l2, f, l));

        // smallest and largest: the first one of equal elements
        VX_CHECK(rng::min(f, l) == std::min_element(f, l));
        VX_CHECK(rng::max(f, l) == std::max_element(f, l));
        VX_CHECK(rng::min(f, l, vx::greater<>{}) == std::min_element(f, l, std::greater<>{}));
        VX_CHECK(at(rng::max(list.begin(), list.end())) == std::max_element(f, l));

        const auto mm = rng::minmax(f, l);
        const auto std_mm = std::minmax_element(f, l); // the last one for the largest
        VX_CHECK(mm.min == std_mm.first && mm.max == std_mm.second);

        // from and to the elements of containers, which are iterators and not pointers
        {
            const vx::basic_vector<T, vx::mem::default_allocator<T>> from(f, l);
            vx::basic_vector<T, vx::mem::default_allocator<T>> to(n + 1, T{});
            std::vector<T> expected(n + 1);
            const auto half = [](const T& e)
            { return static_cast<T>(e / 2); };
            const auto larger = [](const T& x1, const T& x2)
            { return x1 < x2 ? x2 : x1; };
            const auto keep = [&](auto end, auto std_end)
            { return end - to.begin() == std_end - expected.begin() && std::equal(to.begin(), to.end(), expected.begin()); };

            VX_CHECK(keep(rng::transform(to.begin(), from.begin(), from.end(), half), std::transform(f, l, expected.begin(), half)));
            VX_CHECK(keep(rng::reverse_copy(to.begin(), from.begin(), from.end()), std::reverse_copy(f, l, expected.begin())));
            VX_CHECK(keep(rng::partial_sum(from.begin(), from.end(), to.begin(), larger), std::partial_sum(f, l, expected.begin(), larger)));
            VX_CHECK(rng::min(from.begin(), from.end()) - from.begin() == std::min_element(f, l) - f);
            VX_CHECK(rng::max(from.begin(), from.end()) - from.begin() == std::max_element(f, l) - f);
        }

        // order, with one element out of place half of the time
        std::vector<T> s(f, l);
        std::sort(s.begin(), s.end());
        if (n > 0 && round % 2 == 0)
        {
            s[k] = v;
        }
        s.push_back(T{});
        VX_CHECK(rng::is_sorted(s.data(), s.data() + n) == std::is_sorted(s.data(), s.data() + n));
        VX_CHECK(rng::is_sorted(s.data(), n) == std::is_sorted(s.data(), s.data() + n));
        VX_CHECK(rng::is_sorted(s.data(), s.data() + n, vx::greater<>{}) == std::is_sorted(s.data(), s.data() + n, std::greater<>{}));
        VX_CHECK(rng::is_permutation(s.data(), s.data() + n, f) == std::is_permutation(s.data(), s.data() + n, f));

        // two sorted ranges into a third
        {
            std::vector<T> s1(f, f + k);
            std::vector<T> s2(f + k, l);
            std::sort(s1.begin(), s1.end());
            std::sort(s2.begin(), s2.end());
            const vx::basic_vector<T, vx::mem::default_allocator<T>> v1(s1.begin(), s1.end());
            const vx::basic_vector<T, vx::mem::default_allocator<T>> v2(s2.begin(), s2.end());
            vx::basic_vector<T, vx::mem::default_allocator<T>> to(n + 1, T{});
            std::vector<T> expected(n + 1);
            const auto same = [&](auto end, auto std_end)
            { return end - to.begin() == std_end - expected.begin() && std::equal(to.begin(), to.end(), expected.begin()); };

            VX_CHECK(same(rng::merge(to.begin(), v1.begin(), v1.end(), v2.begin(), v2.end()), std::merge(s1.begin(), s1.end(), s2.begin(), s2.end(), expected.begin())));
            VX_CHECK(same(rng::set_union(to.begin(), v1.begin(), v1.end(), v2.begin(), v2.end()), std::set_union(s1.begin(), s1.end(), s2.begin(), s2.end(), expected.begin())));
            VX_CHECK(same(rng::set_intersection(to.begin(), v1.begin(), v1.end(), v2.begin(), v2.end()), std::set_intersection(s1.begin(), s1.end(), s2.begin(), s2.end(), expected.begin())));
            VX_CHECK(same(rng::set_difference(to.begin(), v1.begin(), v1.end(), v2.begin(), v2.end()), std::set_difference(s1.begin(), s1.end(), s2.begin(), s2.end(), expected.begin())));

            std::vector<T> h(f, l);
            rng::make_heap(h.data(), h.data() + n);
            VX_CHECK(std::is_heap(h.begin(), h.end()));
            rng::sort_heap(h.data(), h.data() + n);
            VX_CHECK(std::is_sorted(h.begin(), h.end()) && std::is_permutation(h.begin(), h.end(), f));
        }

        // in place. The element past the end must not change.
        std::vector<T> x;
        std::vector<T> y;
        const auto same_end = [&](const T* p, const T* q)
        {
            const std::ptrdiff_t size = p - x.data();
            return size == q - y.data() && std::equal(x.data(), x.data() + size, y.data()) && x[n] == a[n];
        };
        const auto reset = [&]
        { x = a; y = a; };

        reset();
        VX_CHECK(same_end(rng::remove(x.data(), x.data() + n, v), std::remove(y.data(), y.data() + n, v)));
        reset();
        VX_CHECK(same_end(rng::remove_if(x.data(), x.data() + n, greater_than_v), std::remove_if(y.data(), y.data() + n, greater_than_v)));
        reset();
        VX_CHECK(same_end(rng::unique(x.data(), x.data() + n), std::unique(y.data(), y.data() + n)));
        reset();
        rng::reverse(x.data(), x.data() + n);
        std::reverse(y.data(), y.data() + n);
        VX_CHECK(x == y);
        reset();
        VX_CHECK(rng::rotate(x.data(), x.data() + k, x.data() + n) - x.data() == std::rotate(y.data(), y.data() + k, y.data() + n) - y.data());
        VX_CHECK(x == y);
        reset();
        rng::swap(x.data(), x.data() + n / 2, n / 2);
        std::swap_ranges(y.data(), y.data() + n / 2, y.data() + n / 2);
        VX_CHECK(x == y);
        reset();
        VX_CHECK(rng::fill(x.data(), n, x[k]) == x.data() + n); // a value from the range
        std::fill(y.data(), y.data() + n, a[k]);
        VX_CHECK(x == y);
    }
}

VX_TEST_CASE(test_against_std)
{
    std::mt19937 gen(12345);

    check_against_std<signed char>(gen);
    check_against_std<unsigned char>(gen);
    check_against_std<short>(gen);
    check_against_std<int>(gen);
    check_against_std<unsigned>(gen);
    check_against_std<long long>(gen);
    check_against_std<float>(gen);
    check_against_std<double>(gen);
}

VX_TEST_CASE(test_nan)
{
    const double nan = std::numeric_limits<double>::quiet_NaN();
    std::vector<double> a(200, nan);

    VX_CHECK(rng::find(a.data(), a.size(), nan) == a.data() + a.size());
    VX_CHECK(rng::adjacent_find(a.data(), a.data() + a.size()) == a.data() + a.size());
    VX_CHECK(rng::is_sorted(a.data(), a.size()));
    a[150] = 1.0;
    a[151] = 0.0;
    VX_CHECK(!rng::is_sorted(a.data(), a.size()));
    VX_CHECK(rng::find(a.data(), a.size(), -0.0) == a.data() + 151);
}

VX_TEST_CASE(test_is_permutation_different_signs)
{
    const signed char a[] = { -1, 2 };
    const unsigned char b[] = { 2, 255 };
    VX_CHECK(!rng::is_permutation(a, a + 2, b)); // -1 is not 255
    VX_CHECK(!std::is_permutation(a, a + 2, b));
}

namespace own_swap {

// can only be swapped by its own function
struct item
{
    explicit item(int v) : value(v)
    {}
    item(const item&) = delete;
    item& operator=(const item&) = delete;

    int value;
};

void swap(item& a, item& b)
{
    const int v = a.value;
    a.value = b.value;
    b.value = v;
}

} // namespace own_swap

VX_TEST_CASE(test_types_with_their_own_swap)
{
    own_swap::item a[3] = { own_swap::item(1), own_swap::item(2), own_swap::item(3) };
    own_swap::item b[3] = { own_swap::item(4), own_swap::item(5), own_swap::item(6) };

    rng::swap(a, b, 3);
    VX_CHECK(a[0].value == 4 && a[2].value == 6 && b[0].value == 1);
    rng::swap(a, a + 3, b);
    VX_CHECK(a[0].value == 1 && b[2].value == 6);
    rng::reverse(a, 3);
    VX_CHECK(a[0].value == 3 && a[2].value == 1);
    rng::reverse(a, a + 3);
    VX_CHECK(a[0].value == 1 && a[2].value == 3);
}

int main(int argc, char** argv)
{
    return VX_RUN_TESTS(argc, argv);
}
