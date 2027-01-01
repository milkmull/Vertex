#include <initializer_list>
#include <iterator>
#include <list>
#include <type_traits>

#include "vertex/core/container/static_vector.hpp"
#include "vertex_test/test.hpp"

namespace vx {
namespace test {

//=========================================================================
// helpers
//=========================================================================

// Counts live objects and notices use of a destroyed or never constructed one.
struct tracked
{
    static int live;
    static int bad;
    static constexpr int alive_tag = 0x5afe;

    int value = 0;
    int tag = alive_tag;

    tracked() noexcept
    {
        ++live;
    }
    tracked(int v) noexcept
        : value(v)
    {
        ++live;
    }
    tracked(const tracked& o) noexcept
        : value(o.value)
    {
        o.check();
        ++live;
    }
    tracked(tracked&& o) noexcept
        : value(o.value)
    {
        o.check();
        o.value = -1;
        ++live;
    }

    tracked& operator=(const tracked& o) noexcept
    {
        check();
        o.check();
        value = o.value;
        return *this;
    }

    tracked& operator=(tracked&& o) noexcept
    {
        check();
        o.check();
        value = o.value;
        if (this != &o)
        {
            o.value = -1;
        }
        return *this;
    }

    ~tracked()
    {
        check();
        tag = 0;
        --live;
    }

    void check() const noexcept
    {
        bad += (tag != alive_tag);
    }

    bool operator==(const tracked& o) const noexcept
    {
        return value == o.value;
    }
};

int tracked::live = 0;
int tracked::bad = 0;

// size and every element match the expected values
template <typename V>
static bool is(const V& v, std::initializer_list<int> expected)
{
    if (v.size() != expected.size())
    {
        return false;
    }
    size_t i = 0;
    for (const int x : expected)
    {
        if (!(v[i++] == typename V::value_type(x)))
        {
            return false;
        }
    }
    return true;
}

//=========================================================================
// type properties
//=========================================================================

static_assert(std::is_trivially_copyable<static_vector<int, 4>>::value, "");
static_assert(std::is_trivially_destructible<static_vector<int, 4>>::value, "");
static_assert(!std::is_trivially_copyable<static_vector<tracked, 4>>::value, "");
static_assert(!std::is_trivially_destructible<static_vector<tracked, 4>>::value, "");

// the size member is only as wide as the capacity needs
static_assert(sizeof(static_vector<char, 15>) == 16, "");
static_assert(sizeof(static_vector<char, 300>) == 302, "");
static_assert(sizeof(static_vector<int, 4>) == 5 * sizeof(int), "");

//=========================================================================
// construction
//=========================================================================

VX_TEST_CASE(static_vector_construct)
{
    static_vector<int, 8> empty;
    VX_CHECK(empty.empty() && !empty.full());
    VX_CHECK(empty.capacity() == 8 && empty.max_size() == 8);
    VX_CHECK(empty.begin() == empty.end());

    static_vector<int, 8> sized(5);
    VX_CHECK(sized.size() == 5);

    static_vector<int, 8> filled(4, 7);
    VX_CHECK(is(filled, { 7, 7, 7, 7 }));

    static_vector<int, 8> init{ 1, 2, 3 };
    VX_CHECK(is(init, { 1, 2, 3 }));

    const std::list<int> list{ 4, 5, 6 };
    static_vector<int, 8> range(list.begin(), list.end());
    VX_CHECK(is(range, { 4, 5, 6 }));

    static_vector<int, 16> wider(init);
    VX_CHECK(is(wider, { 1, 2, 3 }));

    static_vector<int, 2> exact{ 1, 2 };
    VX_CHECK(exact.full());

    VX_CHECK((!static_vector<int, 2>::create({ 1, 2, 3 })));
    VX_CHECK((!static_vector<int, 2>::create(size_t(3))));
    VX_CHECK((!static_vector<int, 2>::create(size_t(3), 0)));
    VX_CHECK((!static_vector<int, 2>::create(list.begin(), list.end())));

    auto made = static_vector<int, 4>::create({ 8, 9 });
    VX_CHECK(made && is(made.value(), { 8, 9 }));
}

// only live elements are constructed, not the whole capacity
VX_TEST_CASE(static_vector_storage_is_uninitialized)
{
    {
        static_vector<tracked, 8> v;
        VX_CHECK(tracked::live == 0);
        v.push_back(tracked(1));
        VX_CHECK(tracked::live == 1);
        v.resize(3);
        VX_CHECK(tracked::live == 3);
        v.pop_back();
        VX_CHECK(tracked::live == 2);
        v.clear();
        VX_CHECK(tracked::live == 0);
        v.resize(4);
    }
    VX_CHECK(tracked::live == 0);
    VX_CHECK(tracked::bad == 0);
}

//=========================================================================
// copy, move, swap
//=========================================================================

template <typename T>
static void test_copy_and_move()
{
    using V = static_vector<T, 8>;
    const V small{ T(1), T(2) };
    const V large{ T(3), T(4), T(5), T(6) };

    V copy(large);
    VX_CHECK(is(copy, { 3, 4, 5, 6 }));

    V a = small;
    a = large; // growing
    VX_CHECK(is(a, { 3, 4, 5, 6 }));
    a = small; // shrinking
    VX_CHECK(is(a, { 1, 2 }));

    V& self = a;
    a = self;
    VX_CHECK(is(a, { 1, 2 }));

    V b(vx::move(copy));
    VX_CHECK(is(b, { 3, 4, 5, 6 }));
    b = V(small);
    VX_CHECK(is(b, { 1, 2 }));

    V x(small);
    V y(large);
    swap(x, y);
    VX_CHECK(is(x, { 3, 4, 5, 6 }));
    VX_CHECK(is(y, { 1, 2 }));
    swap(x, y);
    VX_CHECK(is(x, { 1, 2 }));
    VX_CHECK(is(y, { 3, 4, 5, 6 }));
}

VX_TEST_CASE(static_vector_copy_and_move)
{
    VX_SECTION("int");
    test_copy_and_move<int>();
    VX_SECTION("tracked");
    test_copy_and_move<tracked>();
    VX_CHECK(tracked::live == 0);
    VX_CHECK(tracked::bad == 0);
}

//=========================================================================
// assign and resize
//=========================================================================

VX_TEST_CASE(static_vector_assign)
{
    static_vector<tracked, 6> v{ 1, 2, 3 };

    VX_CHECK(v.assign(size_t(5), tracked(9)));
    VX_CHECK(is(v, { 9, 9, 9, 9, 9 }));
    VX_CHECK(v.assign(size_t(2), tracked(8)));
    VX_CHECK(is(v, { 8, 8 }));
    VX_CHECK(v.assign({ 4, 5, 6 }));
    VX_CHECK(is(v, { 4, 5, 6 }));

    const std::list<tracked> list{ 1, 2, 3, 4 };
    VX_CHECK(v.assign(list.begin(), list.end()));
    VX_CHECK(is(v, { 1, 2, 3, 4 }));

    v = { 7 };
    VX_CHECK(is(v, { 7 }));

    VX_CHECK(!v.assign(size_t(7), tracked(0)));
    VX_CHECK(is(v, { 7 }));
}

VX_TEST_CASE(static_vector_resize)
{
    static_vector<int, 6> v{ 1, 2 };
    VX_CHECK(v.resize(4));
    VX_CHECK(v.size() == 4 && v[0] == 1 && v[1] == 2);
    VX_CHECK(v.resize(1));
    VX_CHECK(is(v, { 1 }));
    VX_CHECK(v.resize(3, 5));
    VX_CHECK(is(v, { 1, 5, 5 }));
    VX_CHECK(!v.resize(7));
    VX_CHECK(!v.resize(7, 0));
    VX_CHECK(is(v, { 1, 5, 5 }));

    VX_CHECK(v.reserve(6));
    VX_CHECK(!v.reserve(7));
    VX_CHECK(v.shrink_to_fit());
    VX_CHECK(v.capacity() == 6);
}

//=========================================================================
// insert and erase
//=========================================================================

template <typename T>
static void test_insert()
{
    using V = static_vector<T, 8>;
    const T extra[] = { T(7), T(8) };
    const std::list<T> list{ T(7), T(8) };
    const auto start = []()
    { return V{ T(1), T(2), T(3), T(4), T(5) }; };

    {
        V v = start();
        VX_CHECK(v.insert(size_t(0), T(9)));
        VX_CHECK(is(v, { 9, 1, 2, 3, 4, 5 }));
    }
    {
        V v = start();
        VX_CHECK(v.insert(size_t(2), T(9)));
        VX_CHECK(is(v, { 1, 2, 9, 3, 4, 5 }));
    }
    {
        V v = start();
        VX_CHECK(v.insert(size_t(5), T(9)));
        VX_CHECK(is(v, { 1, 2, 3, 4, 5, 9 }));
    }
    { // fewer than the tail
        V v = start();
        VX_CHECK(v.insert(size_t(1), size_t(2), T(9)));
        VX_CHECK(is(v, { 1, 9, 9, 2, 3, 4, 5 }));
    }
    { // more than the tail
        V v = start();
        VX_CHECK(v.insert(size_t(4), size_t(3), T(9)));
        VX_CHECK(is(v, { 1, 2, 3, 4, 9, 9, 9, 5 }));
    }
    {
        V v = start();
        VX_CHECK(v.insert(size_t(1), extra, extra + 2));
        VX_CHECK(is(v, { 1, 7, 8, 2, 3, 4, 5 }));
    }
    {
        V v = start();
        v.insert(v.begin() + 3, list.begin(), list.end());
        VX_CHECK(is(v, { 1, 2, 3, 7, 8, 4, 5 }));
    }
    {
        V v = start();
        VX_CHECK(v.insert(size_t(2), { T(7), T(8), T(9) }));
        VX_CHECK(is(v, { 1, 2, 7, 8, 9, 3, 4, 5 }));
    }
    {
        V v = start();
        VX_CHECK(v.emplace(size_t(1), 9));
        VX_CHECK(is(v, { 1, 9, 2, 3, 4, 5 }));
        v.emplace(v.end(), 6);
        VX_CHECK(is(v, { 1, 9, 2, 3, 4, 5, 6 }));
    }
}

VX_TEST_CASE(static_vector_insert)
{
    VX_SECTION("int");
    test_insert<int>();
    VX_SECTION("char");
    test_insert<char>();
    VX_SECTION("tracked");
    test_insert<tracked>();
    VX_CHECK(tracked::live == 0);
    VX_CHECK(tracked::bad == 0);
}

template <typename T>
static void test_erase()
{
    using V = static_vector<T, 8>;
    const auto start = []()
    { return V{ T(1), T(2), T(3), T(4), T(5) }; };

    {
        V v = start();
        VX_CHECK(v.erase(size_t(0)));
        VX_CHECK(is(v, { 2, 3, 4, 5 }));
    }
    {
        V v = start();
        VX_CHECK(v.erase(size_t(1), size_t(2)));
        VX_CHECK(is(v, { 1, 4, 5 }));
    }
    {
        V v = start();
        VX_CHECK(v.erase(size_t(0), size_t(5)));
        VX_CHECK(v.empty());
    }
    {
        V v = start();
        v.erase(v.begin() + 2);
        VX_CHECK(is(v, { 1, 2, 4, 5 }));
        v.erase(v.begin() + 1, v.begin() + 3);
        VX_CHECK(is(v, { 1, 5 }));
        v.pop_back();
        VX_CHECK(is(v, { 1 }));
        v.pop_back();
        v.pop_back(); // no-op when empty
        VX_CHECK(v.empty());
    }
}

VX_TEST_CASE(static_vector_erase)
{
    VX_SECTION("int");
    test_erase<int>();
    VX_SECTION("tracked");
    test_erase<tracked>();
    VX_CHECK(tracked::live == 0);
    VX_CHECK(tracked::bad == 0);
}

// an iterator that can only be read once, so the count isn't known up front
struct countdown
{
    using iterator_category = std::input_iterator_tag;
    using value_type = int;
    using difference_type = ptrdiff_t;
    using pointer = const int*;
    using reference = int;

    int value;

    int operator*() const
    {
        return value;
    }
    countdown& operator++()
    {
        --value;
        return *this;
    }
    bool operator==(const countdown& o) const
    {
        return value == o.value;
    }
    bool operator!=(const countdown& o) const
    {
        return value != o.value;
    }
};

VX_TEST_CASE(static_vector_single_pass_iterators)
{
    static_vector<int, 8> v(countdown{ 3 }, countdown{ 0 });
    VX_CHECK(is(v, { 3, 2, 1 }));
    VX_CHECK(v.insert(size_t(1), countdown{ 9 }, countdown{ 7 }));
    VX_CHECK(is(v, { 3, 9, 8, 2, 1 }));

    // nothing is inserted if it doesn't all fit
    VX_CHECK(!v.insert(size_t(1), countdown{ 4 }, countdown{ 0 }));
    VX_CHECK(is(v, { 3, 9, 8, 2, 1 }));

    VX_CHECK(v.assign(countdown{ 2 }, countdown{ 0 }));
    VX_CHECK(is(v, { 2, 1 }));

    // assign can't undo, it keeps what fit
    VX_CHECK(!v.assign(countdown{ 10 }, countdown{ 0 }));
    VX_CHECK(is(v, { 10, 9, 8, 7, 6, 5, 4, 3 }));
}

//=========================================================================
// running out of room
//=========================================================================

template <typename T>
static void test_full()
{
    static_vector<T, 4> v{ T(1), T(2), T(3) };
    const std::list<T> two{ T(7), T(8) };
    const T extra[] = { T(7), T(8) };

    VX_CHECK(!v.insert(size_t(0), size_t(2), T(9)));
    VX_CHECK(!v.insert(size_t(0), extra, extra + 2));
    VX_CHECK(!v.insert(size_t(0), two.begin(), two.end()));
    VX_CHECK(is(v, { 1, 2, 3 }));

    v = { T(1), T(2), T(3), T(4) };
    VX_CHECK(v.full());
    VX_CHECK(!v.push_back(T(5)));
    VX_CHECK(!v.emplace_back(5));
    VX_CHECK(!v.insert(size_t(0), T(5)));
    VX_CHECK(!v.emplace(size_t(4), 5));
    VX_CHECK(is(v, { 1, 2, 3, 4 }));
}

VX_TEST_CASE(static_vector_full)
{
    VX_SECTION("int");
    test_full<int>();
    VX_SECTION("tracked");
    test_full<tracked>();
    VX_CHECK(tracked::live == 0);
    VX_CHECK(tracked::bad == 0);
}

VX_TEST_CASE(static_vector_range_errors)
{
    static_vector<int, 4> v{ 1, 2, 3 };
    VX_CHECK(!v.insert(size_t(4), 0));
    VX_CHECK(!v.erase(size_t(3)));
    VX_CHECK(!v.erase(size_t(1), size_t(3)));
    VX_CHECK(v.at(2).value() == 3);
    VX_CHECK(v.at(3).error() == err::out_of_range);
    VX_CHECK(is(v, { 1, 2, 3 }));
}

//=========================================================================
// access, self reference, assume functions, comparison
//=========================================================================

VX_TEST_CASE(static_vector_access)
{
    static_vector<int, 4> v{ 1, 2, 3 };
    VX_CHECK(v.front() == 1 && v.back() == 3 && v[1] == 2);
    VX_CHECK(v.size_bytes() == 3 * sizeof(int));

    int expected = 1;
    for (const int x : v)
    {
        VX_CHECK(x == expected++);
    }
    for (auto it = v.rbegin(); it != v.rend(); ++it)
    {
        VX_CHECK(*it == --expected);
    }
}

// appending never moves elements, so an element may be its own source
VX_TEST_CASE(static_vector_append_own_element)
{
    static_vector<tracked, 4> v{ 1, 2 };
    v.push_back(v[0]);
    v.emplace_back(v.back());
    VX_CHECK(is(v, { 1, 2, 1, 1 }));
}

VX_TEST_CASE(static_vector_assume_functions)
{
    static_vector<int, 8> v;
    const int src[] = { 3, 4, 5 };

    v.push_back_assume_capacity(1);
    v.emplace_back_assume_capacity(2);
    v.append_assume_capacity(src, 3);
    v.insert_assume_capacity(0, 0);
    v.insert_assume_capacity(v.size(), 6);
    VX_CHECK(is(v, { 0, 1, 2, 3, 4, 5, 6 }));

    v.pop_back_assume_nonempty();
    v.erase_unordered_assume_in_range(0);
    VX_CHECK(is(v, { 5, 1, 2, 3, 4 }));
    v.set_size_assume_constructed(2);
    VX_CHECK(is(v, { 5, 1 }));
}

VX_TEST_CASE(static_vector_compare)
{
    const static_vector<int, 4> a{ 1, 2 };
    const static_vector<int, 8> b{ 1, 2 };
    const static_vector<int, 4> c{ 3 };

    VX_CHECK(a == b);
    VX_CHECK(a != c);
    VX_CHECK(a < c);
    VX_CHECK(c > b);
    VX_CHECK(a <= b);
    VX_CHECK(a >= b);
}

VX_TEST_CASE(static_vector_nested)
{
    static_vector<static_vector<tracked, 3>, 3> outer;
    outer.push_back({ 1, 2 });
    outer.push_back({ 3 });
    VX_CHECK(outer.insert(size_t(0), static_vector<tracked, 3>{ 4 }));
    VX_CHECK(outer.size() == 3);
    VX_CHECK(is(outer[0], { 4 }));
    VX_CHECK(is(outer[1], { 1, 2 }));
    VX_CHECK(is(outer[2], { 3 }));
    outer.clear();
    VX_CHECK(tracked::live == 0);
    VX_CHECK(tracked::bad == 0);
}

//=============================================================================
// aggregates
//=============================================================================

VX_TEST_CASE(static_vector_aggregate)
{
    struct pair
    {
        int a;
        int b;
    };

    static_vector<pair, 4> v;
    VX_CHECK(v.emplace_back(1, 2));
    VX_CHECK(v.emplace_back(5, 6));
    VX_CHECK(v.emplace(size_t(1), 3, 4)); // in the middle, so it is assigned and not constructed

    VX_CHECK(v.size() == 3);
    for (int i = 0; i < 3; ++i)
    {
        VX_CHECK(v[static_cast<size_t>(i)].a == 2 * i + 1);
        VX_CHECK(v[static_cast<size_t>(i)].b == 2 * i + 2);
    }
}

} // namespace test
} // namespace vx

int main()
{
    return VX_RUN_TESTS();
}
