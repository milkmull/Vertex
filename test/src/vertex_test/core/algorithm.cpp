#include <forward_list>
#include <iterator>
#include <list>
#include <map>
#include <random>
#include <string>
#include <utility>
#include <vector>

#include "vertex/core/algorithm.hpp"
#include "vertex_test/test.hpp"

namespace rng = vx::range;

namespace {

//=============================================================================
// helpers
//=============================================================================

using ints = std::vector<int>;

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

        VX_CHECK(rng::min(v.begin(), v.end()) == v.begin() + lo);
        VX_CHECK(rng::max(v.begin(), v.end()) == v.begin() + hi);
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

        VX_CHECK(rng::find(v.begin(), v.end(), 3) == v.begin() + three);
        VX_CHECK(rng::find(p, n, 3) == p + three);
        VX_CHECK(rng::find(p, n, -1) == p + n);
        VX_CHECK(rng::find_if(v.begin(), v.end(), is_even) == v.begin() + even);
        VX_CHECK(rng::find_if(p, n, is_even) == p + even);
        VX_CHECK(rng::find_if_not(v.begin(), v.end(), is_even) == v.begin() + odd);

        VX_CHECK(rng::count(p, n, 3) == ref::count(v, 3));
        VX_CHECK(rng::count_if(v.begin(), v.end(), is_odd) == n - evens);

        VX_CHECK(rng::any_of(p, n, is_even) == (evens != 0));
        VX_CHECK(rng::all_of(p, n, is_even) == (evens == n));
        VX_CHECK(rng::none_of(v.begin(), v.end(), is_even) == (evens == 0));

        VX_CHECK(rng::adjacent_find(v.begin(), v.end()) == v.begin() + ref::first_adjacent(v));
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

            VX_CHECK(rng::lower_bound(v.begin(), v.end(), x) == v.begin() + lo);
            VX_CHECK(rng::upper_bound(v.begin(), v.end(), x) == v.begin() + hi);
            VX_CHECK(rng::lower_bound(p, n, x) == p + lo);
            VX_CHECK(rng::upper_bound(p, n, x) == p + hi);
            VX_CHECK(rng::binary_search(p, n, x) == (lo != hi));

            const auto r = rng::equal_range(v.begin(), v.end(), x);
            VX_CHECK(r.lower_bound == v.begin() + lo);
            VX_CHECK(r.upper_bound == v.begin() + hi);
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
        VX_CHECK(mid == a.begin() + split);
        VX_CHECK(ref::count_where(ints(a.begin(), mid), is_odd) == 0);
        VX_CHECK(ref::count_where(ints(mid, a.end()), is_even) == 0);
        VX_CHECK(ref::tally(a) == ref::tally(v));
        VX_CHECK(rng::is_partitioned(a.begin(), a.end(), is_even));
        VX_CHECK(rng::partition_point(a.begin(), a.end(), is_even) == mid);

        ints expected = evens;
        expected.insert(expected.end(), odds.begin(), odds.end());

        ints b = v;
        const auto got = rng::stable_partition(b.begin(), b.end(), is_even);
        VX_CHECK(b == expected);
        VX_CHECK(got == b.begin() + split);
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
        {
            ints e(n, value);
            e.push_back(-1);
            return e;
        };

        ints v(n + 1, -1);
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

        ints out(n);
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
            rng::rotate(f.begin(), std::next(f.begin(), mid), f.end());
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
            rng::partial_sort(a.begin(), a.begin() + k, a.end());
            VX_CHECK(ints(a.begin(), a.begin() + k) == ints(e.begin(), e.begin() + k));
            VX_CHECK(ref::sorted(a) == e); // nothing lost or duplicated

            if (k < n)
            {
                a = v;
                rng::nth_element(a.begin(), a.begin() + k, a.end());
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

        rng::inplace_merge(joined.begin(), joined.begin() + a.size(), joined.end());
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

int main(int argc, char** argv)
{
    return VX_RUN_TESTS(argc, argv);
}
