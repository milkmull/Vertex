#include "vertex/core/container/array.hpp"
#include "vertex_test/test.hpp"
#include <algorithm>

using vx::array;

struct item
{
    int key;
    friend constexpr bool operator==(const item& a, const item& b) { return a.key == b.key; }
    friend constexpr bool operator<(const item& a, const item& b) { return a.key < b.key; }
};

//=============================================================================

VX_TEST_CASE(test_initialization_and_copy)
{
    array<int, 4> partial{ { 1, 2 } };
    VX_CHECK(partial[0] == 1 && partial[1] == 2 && partial[2] == 0 && partial[3] == 0);

    array<int, 4> copy = partial;
    copy[0] = 9;
    VX_CHECK(partial[0] == 1 && copy[0] == 9);
    copy = partial;
    VX_CHECK(copy == partial);
}

VX_TEST_CASE(test_element_access)
{
    array<int, 3> a{ { 10, 20, 30 } };
    const array<int, 3>& c = a;

    VX_CHECK(&a.front() == a.data() && &a.back() == a.data() + 2);
    VX_CHECK(&c.front() == c.data() && &c.back() == c.data() + 2);
    a.front() = 11;
    a[1] = 21;
    a.back() = 31;
    VX_CHECK(c[0] == 11 && c[1] == 21 && c[2] == 31);
}

VX_TEST_CASE(test_at)
{
    array<int, 3> a{ { 1, 2, 3 } };
    const array<int, 3>& c = a;

    for (size_t i = 0; i < a.size(); ++i)
    {
        VX_CHECK(&a.at(i).value() == &a[i]);
        VX_CHECK(&c.at(i).value() == &c[i]);
    }
    a.at(1).value() = 5;
    VX_CHECK(a[1] == 5);
    VX_CHECK(!a.at(3).has_value() && !c.at(3).has_value());
    VX_CHECK(!a.at(static_cast<size_t>(-1)).has_value());
}

VX_TEST_CASE(test_iterators)
{
    array<int, 4> a{ { 1, 2, 3, 4 } };
    const array<int, 4>& c = a;

    VX_CHECK(a.end() - a.begin() == 4);
    VX_CHECK(c.cend() - c.cbegin() == 4);
    VX_CHECK(a.begin()[2] == 3 && *(a.begin() + 3) == 4 && a.begin() < a.end());

    for (int& v : a)
    {
        v *= 10;
    }

    int sum = 0;
    for (const int v : c)
    {
        sum += v;
    }
    VX_CHECK(sum == 100);

    int expected = 40;
    for (auto it = a.rbegin(); it != a.rend(); ++it, expected -= 10)
    {
        VX_CHECK(*it == expected);
    }
    VX_CHECK(expected == 0);
    VX_CHECK(*c.rbegin() == 40 && *c.crbegin() == 40);
    VX_CHECK(c.crend() - c.crbegin() == 4);

    // reverse iterators: distance and ordering run backwards through memory
    VX_CHECK(a.rend() - a.rbegin() == 4);
    VX_CHECK(a.rbegin() < a.rend() && a.rend() > a.rbegin());
    VX_CHECK(a.rbegin() <= a.rbegin() && a.rend() >= a.rbegin());
    VX_CHECK(!(a.rend() < a.rbegin()) && !(a.rbegin() > a.rend()));
    std::sort(a.rbegin(), a.rend()); // ascending in reverse is descending in memory
    VX_CHECK(std::is_sorted(a.begin(), a.end(), [](int x, int y) { return y < x; }));
}

VX_TEST_CASE(test_fill_and_swap)
{
    array<int, 3> a{ { 1, 2, 3 } };
    array<int, 3> b{ { 4, 5, 6 } };
    a.swap(b);
    VX_CHECK((a == array<int, 3>{ { 4, 5, 6 } }));
    VX_CHECK((b == array<int, 3>{ { 1, 2, 3 } }));
    a.swap(a);
    VX_CHECK((a == array<int, 3>{ { 4, 5, 6 } }));
    a.fill(-1);
    VX_CHECK((a == array<int, 3>{ { -1, -1, -1 } }));

    array<item, 2> x{ { { 1 }, { 2 } } };
    array<item, 2> y{ { { 3 }, { 4 } } };
    x.swap(y);
    VX_CHECK(x[0].key == 3 && y[1].key == 2);
    x.fill(item{ 7 });
    VX_CHECK(x[0].key == 7 && x[1].key == 7);
}

VX_TEST_CASE(test_size_queries)
{
    VX_STATIC_CHECK(array<int, 5>::size() == 5);
    VX_STATIC_CHECK(!array<int, 5>::empty());
    VX_STATIC_CHECK(array<int, 5>::size_bytes() == 5 * sizeof(int));
    VX_STATIC_CHECK(array<int, 5>::max_size() >= 5);
    VX_STATIC_CHECK(sizeof(array<int, 5>) == sizeof(int) * 5);
}

template <typename A>
static void check_order(const A& lo, const A& hi)
{
    VX_CHECK(lo < hi && lo <= hi && hi > lo && hi >= lo && lo != hi);
    VX_CHECK(!(hi < lo) && !(hi <= lo) && !(lo > hi) && !(lo >= hi) && !(lo == hi));
    VX_CHECK(lo == lo && lo <= lo && lo >= lo && !(lo < lo) && !(lo > lo));
}

VX_TEST_CASE(test_comparisons)
{
    check_order(array<int, 3>{ { 1, 2, 3 } }, array<int, 3>{ { 1, 2, 4 } });
    check_order(array<int, 2>{ { -1, 0 } }, array<int, 2>{ { 1, 0 } });
    check_order(array<unsigned, 1>{ { 0x00FFu } }, array<unsigned, 1>{ { 0x0100u } });
    check_order(array<unsigned char, 2>{ { 1, 200 } }, array<unsigned char, 2>{ { 2, 0 } });
    check_order(array<item, 2>{ { { 1 }, { 9 } } }, array<item, 2>{ { { 2 }, { 0 } } });
}

VX_TEST_CASE(test_zero_size)
{
    array<int, 0> a{};
    array<int, 0> b{};
    const array<int, 0>& c = a;
    a.swap(b);
    a.fill(1);

    VX_CHECK(a.empty() && a.size() == 0 && a.size_bytes() == 0);
    VX_CHECK(a.data() == nullptr && c.data() == nullptr);
    VX_CHECK(a.begin() == a.end() && c.begin() == c.end() && c.cbegin() == c.cend());
    VX_CHECK(a.rbegin() == a.rend() && c.crbegin() == c.crend());
    VX_CHECK(!a.at(0).has_value() && !c.at(0).has_value());
    VX_CHECK(a == b && a <= b && a >= b && !(a != b) && !(a < b) && !(a > b));
}

static constexpr bool constexpr_array()
{
    array<int, 3> a{ { 1, 2, 3 } };
    array<int, 3> b{ { 4, 5, 6 } };
    a.swap(b);
    const bool swapped = a[0] == 4 && b[2] == 3;
    a.fill(7);
    a.front() = 1;
    return swapped && a.back() == 7 && a[0] == 1 && a.data()[1] == 7 && a != b && b < a;
}

VX_TEST_CASE(test_constexpr)
{
    VX_STATIC_CHECK(constexpr_array());
}

int main()
{
    VX_RUN_TESTS();
    return 0;
}
