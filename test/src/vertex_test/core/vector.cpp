#include <cstdlib>
#include <initializer_list>
#include <list>

#include "vertex/core/container/vector.hpp"
#include "vertex/core/memory/default_allocator.hpp"
#include "vertex_test/test.hpp"

namespace vx {
namespace test {

//=========================================================================
// helpers
//=========================================================================

template <typename T>
using vec = basic_vector<T, mem::default_allocator<T>>;

// Counts live objects and notices use of a destroyed or never constructed one.
struct tracked
{
    static int live;
    static int bad;
    static constexpr int alive_tag = 0x5afe;

    int value = 0;
    int tag = alive_tag;

    tracked() noexcept { ++live; }
    tracked(int v) noexcept : value(v) { ++live; }
    tracked(const tracked& o) noexcept : value(o.value) { o.check(); ++live; }
    tracked(tracked&& o) noexcept : value(o.value) { o.check(); o.value = -1; ++live; }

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

    void check() const noexcept { bad += (tag != alive_tag); }

    bool operator==(const tracked& o) const noexcept { return value == o.value; }
};

int tracked::live = 0;
int tracked::bad = 0;

// Fails every allocation once the budget is used up.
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

// size and every element match the expected values
template <typename V>
static bool is(const V& v, std::initializer_list<int> expected)
{
    if (v.size() != expected.size() || v.capacity() < v.size())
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
// construction and assignment
//=========================================================================

VX_TEST_CASE(vector_construct)
{
    vec<int> empty;
    VX_CHECK(empty.empty());
    VX_CHECK(empty.capacity() == 0);
    VX_CHECK(empty.data() == nullptr);
    VX_CHECK(empty.begin() == empty.end());

    vec<int> sized(5);
    VX_CHECK(sized.size() == 5);
    VX_CHECK(sized.capacity() == 5);

    vec<int> filled(4, 7);
    VX_CHECK(is(filled, { 7, 7, 7, 7 }));
    VX_CHECK(filled.capacity() == 4);

    vec<int> init{ 1, 2, 3 };
    VX_CHECK(is(init, { 1, 2, 3 }));

    const std::list<int> list{ 4, 5, 6 };
    vec<int> range(list.begin(), list.end());
    VX_CHECK(is(range, { 4, 5, 6 }));

    vec<int> copy(init);
    VX_CHECK(is(copy, { 1, 2, 3 }));
    VX_CHECK(copy.data() != init.data());

    const int* const buffer = copy.data();
    vec<int> moved(vx::move(copy));
    VX_CHECK(moved.data() == buffer);
    VX_CHECK(copy.empty());
    VX_CHECK(copy.capacity() == 0);
}

VX_TEST_CASE(vector_assign)
{
    vec<tracked> v{ 1, 2, 3 };

    // grow, shrink, and same size
    VX_CHECK(v.assign(5, tracked(9)));
    VX_CHECK(is(v, { 9, 9, 9, 9, 9 }));
    VX_CHECK(v.assign(2, tracked(8)));
    VX_CHECK(is(v, { 8, 8 }));
    VX_CHECK(v.assign({ 4, 5 }));
    VX_CHECK(is(v, { 4, 5 }));

    const std::list<tracked> list{ 1, 2, 3, 4 };
    VX_CHECK(v.assign(list.begin(), list.end()));
    VX_CHECK(is(v, { 1, 2, 3, 4 }));

    const vec<tracked> other{ 6 };
    v = other;
    VX_CHECK(is(v, { 6 }));

    vec<tracked> source{ 7, 8 };
    v = vx::move(source);
    VX_CHECK(is(v, { 7, 8 }));
    VX_CHECK(source.empty());

    vec<tracked>& self = v;
    v = self;
    VX_CHECK(is(v, { 7, 8 }));
}

//=========================================================================
// capacity
//=========================================================================

VX_TEST_CASE(vector_capacity)
{
    vec<int> v;
    VX_CHECK(v.reserve(10));
    VX_CHECK(v.capacity() == 10);
    VX_CHECK(v.empty());

    VX_CHECK(v.reserve(3)); // never shrinks
    VX_CHECK(v.capacity() == 10);

    v.push_back(1);
    v.push_back(2);
    VX_CHECK(v.shrink_to_fit());
    VX_CHECK(v.capacity() == 2);
    VX_CHECK(is(v, { 1, 2 }));

    v.clear();
    VX_CHECK(v.empty());
    VX_CHECK(v.capacity() == 2);
    VX_CHECK(v.shrink_to_fit());
    VX_CHECK(v.capacity() == 0);
    VX_CHECK(v.data() == nullptr);
}

VX_TEST_CASE(vector_resize)
{
    // trivial elements added by resize(n) are left uninitialized on purpose
    vec<int> v{ 1, 2 };
    VX_CHECK(v.resize(6));
    VX_CHECK(v.size() == 6);
    VX_CHECK(v.capacity() == 6);
    VX_CHECK(v[0] == 1 && v[1] == 2);

    VX_CHECK(v.resize(1));
    VX_CHECK(is(v, { 1 }));

    VX_CHECK(v.resize(3, 5));
    VX_CHECK(is(v, { 1, 5, 5 }));

    vec<tracked> t;
    VX_CHECK(t.resize(3));
    VX_CHECK(is(t, { 0, 0, 0 }));
    VX_CHECK(tracked::live >= 3);
}

VX_TEST_CASE(vector_growth_keeps_elements)
{
    vec<tracked> v;
    for (int i = 0; i < 1000; ++i)
    {
        VX_CHECK(v.push_back(tracked(i)));
    }
    VX_CHECK(v.size() == 1000);
    for (int i = 0; i < 1000; ++i)
    {
        VX_CHECK(v[static_cast<size_t>(i)].value == i);
    }
}

//=========================================================================
// element access
//=========================================================================

VX_TEST_CASE(vector_access)
{
    vec<int> v{ 1, 2, 3 };
    VX_CHECK(v.front() == 1);
    VX_CHECK(v.back() == 3);
    VX_CHECK(v.at(1).value() == 2);
    VX_CHECK(v.at(3).error() == err::out_of_range);
    VX_CHECK(v.size_bytes() == 3 * sizeof(int));

    int expected = 1;
    for (const int x : v)
    {
        VX_CHECK(x == expected++);
    }
    VX_CHECK(expected == 4);

    for (auto it = v.rbegin(); it != v.rend(); ++it)
    {
        VX_CHECK(*it == --expected);
    }
    VX_CHECK(expected == 1);
}

//=========================================================================
// modifiers
//=========================================================================

// runs each case on { 1, 2, 3, 4, 5 }, both reallocating and in place
template <typename T>
static void test_insert()
{
    const T extra[] = { T(7), T(8) };
    const std::list<T> list{ T(7), T(8) };

    for (const size_t capacity : { size_t(5), size_t(16) })
    {
        const auto start = [capacity]()
        {
            vec<T> v{ T(1), T(2), T(3), T(4), T(5) };
            v.reserve(capacity);
            return v;
        };

        {
            vec<T> v = start();
            VX_CHECK(v.insert(size_t(0), T(9)));
            VX_CHECK(is(v, { 9, 1, 2, 3, 4, 5 }));
        }
        {
            vec<T> v = start();
            VX_CHECK(v.insert(size_t(2), T(9)));
            VX_CHECK(is(v, { 1, 2, 9, 3, 4, 5 }));
        }
        {
            vec<T> v = start();
            VX_CHECK(v.insert(size_t(5), T(9)));
            VX_CHECK(is(v, { 1, 2, 3, 4, 5, 9 }));
        }
        {
            vec<T> v = start();
            VX_CHECK(v.insert(size_t(2), size_t(3), T(9)));
            VX_CHECK(is(v, { 1, 2, 9, 9, 9, 3, 4, 5 }));
        }
        {
            vec<T> v = start();
            VX_CHECK(v.insert(size_t(4), size_t(3), T(9)));
            VX_CHECK(is(v, { 1, 2, 3, 4, 9, 9, 9, 5 }));
        }
        {
            vec<T> v = start();
            VX_CHECK(v.insert(size_t(1), extra, extra + 2));
            VX_CHECK(is(v, { 1, 7, 8, 2, 3, 4, 5 }));
        }
        {
            vec<T> v = start();
            VX_CHECK(v.insert(size_t(2), { T(7), T(8), T(9) }));
            VX_CHECK(is(v, { 1, 2, 7, 8, 9, 3, 4, 5 }));
        }
        {
            vec<T> v = start();
            VX_CHECK(v.emplace(size_t(1), 9));
            VX_CHECK(is(v, { 1, 9, 2, 3, 4, 5 }));
        }
        {
            vec<T> v = start();
            VX_CHECK(v.emplace_back(9));
            VX_CHECK(is(v, { 1, 2, 3, 4, 5, 9 }));
        }
        {
            vec<T> v = start();
            VX_CHECK(v.push_back(T(9)));
            VX_CHECK(is(v, { 1, 2, 3, 4, 5, 9 }));
        }
        {
            vec<T> v = start();
            v.insert(v.begin() + 3, list.begin(), list.end());
            VX_CHECK(is(v, { 1, 2, 3, 7, 8, 4, 5 }));
        }
    }
}

template <typename T>
static void test_erase()
{
    {
        vec<T> v{ T(1), T(2), T(3), T(4), T(5) };
        v.erase(size_t(0));
        VX_CHECK(is(v, { 2, 3, 4, 5 }));
    }
    {
        vec<T> v{ T(1), T(2), T(3), T(4), T(5) };
        v.erase(size_t(4));
        VX_CHECK(is(v, { 1, 2, 3, 4 }));
    }
    {
        vec<T> v{ T(1), T(2), T(3), T(4), T(5) };
        v.erase(size_t(1), size_t(2));
        VX_CHECK(is(v, { 1, 4, 5 }));
    }
    {
        vec<T> v{ T(1), T(2), T(3), T(4), T(5) };
        v.erase(size_t(0), size_t(5));
        VX_CHECK(is(v, {}));
    }
    {
        vec<T> v{ T(1), T(2), T(3), T(4), T(5) };
        v.erase(v.begin() + 2);
        VX_CHECK(is(v, { 1, 2, 4, 5 }));
    }
    {
        vec<T> v{ T(1), T(2), T(3), T(4), T(5) };
        v.erase(v.begin() + 1, v.begin() + 4);
        VX_CHECK(is(v, { 1, 5 }));
    }
    {
        vec<T> v{ T(1), T(2), T(3), T(4), T(5) };
        v.pop_back();
        VX_CHECK(is(v, { 1, 2, 3, 4 }));
    }
}

VX_TEST_CASE(vector_insert)
{
    VX_SECTION("int");
    test_insert<int>();
    VX_SECTION("char");
    test_insert<char>();
    VX_SECTION("tracked");
    test_insert<tracked>();
}

VX_TEST_CASE(vector_erase)
{
    VX_SECTION("int");
    test_erase<int>();
    VX_SECTION("char");
    test_erase<char>();
    VX_SECTION("tracked");
    test_erase<tracked>();
}

VX_TEST_CASE(vector_insert_and_erase_errors)
{
    vec<int> v{ 1, 2, 3 };

    VX_CHECK(!v.insert(size_t(4), 0));
    VX_CHECK(!v.erase(size_t(3)));
    VX_CHECK(!v.erase(size_t(1), size_t(3)));
    VX_CHECK(is(v, { 1, 2, 3 }));

    // zero counts change nothing, including on a vector with no buffer
    vec<int> empty;
    VX_CHECK(empty.erase(size_t(0), size_t(0)));
    VX_CHECK(empty.insert(size_t(0), size_t(0), 1));
    empty.pop_back();
    VX_CHECK(empty.empty());
}

VX_TEST_CASE(vector_assume_functions)
{
    vec<int> v;
    VX_CHECK(v.reserve(16));
    const int src[] = { 3, 4, 5 };

    v.push_back_assume_capacity(1);
    v.emplace_back_assume_capacity(2);
    v.append_assume_capacity(src, 3);
    v.insert_assume_capacity(0, 0);
    v.insert_assume_capacity(v.size(), 6);
    VX_CHECK(is(v, { 0, 1, 2, 3, 4, 5, 6 }));

    v.pop_back_assume_nonempty();
    v.erase_unordered_assume_in_range(0); // last element takes its place
    VX_CHECK(is(v, { 5, 1, 2, 3, 4 }));
    v.erase_unordered_assume_in_range(4);
    VX_CHECK(is(v, { 5, 1, 2, 3 }));
}

VX_TEST_CASE(vector_release_and_acquire)
{
    vec<int> v{ 1, 2, 3 };
    int* const buffer = v.release();
    VX_CHECK(v.empty());
    VX_CHECK(v.capacity() == 0);
    VX_CHECK(buffer[2] == 3);

    vec<int> w{ 9 };
    VX_CHECK(w.acquire(buffer, 3));
    VX_CHECK(w.data() == buffer);
    VX_CHECK(is(w, { 1, 2, 3 }));
}

VX_TEST_CASE(vector_swap_and_compare)
{
    vec<int> a{ 1, 2 };
    vec<int> b{ 3 };
    swap(a, b);
    VX_CHECK(is(a, { 3 }));
    VX_CHECK(is(b, { 1, 2 }));

    VX_CHECK(b == (vec<int>{ 1, 2 }));
    VX_CHECK(b != a);
    VX_CHECK(b < a);
    VX_CHECK(a > b);
    VX_CHECK(b <= b);
    VX_CHECK(b >= b);
}

//=========================================================================
// allocation failure
//=========================================================================

VX_TEST_CASE(vector_allocation_failure)
{
    using V = basic_vector<int, limited_allocator<int>>;

    g_allocations_left = 0;
    VX_CHECK(!V::create(size_t(4)));

    g_allocations_left = 1;
    auto made = V::create({ 1, 2, 3 });
    VX_CHECK(made);
    V v = vx::move(made.value());

    // a failed operation leaves the contents alone
    g_allocations_left = 0;
    VX_CHECK(!v.push_back(4));
    VX_CHECK(!v.reserve(100));
    VX_CHECK(!v.resize(100));
    VX_CHECK(!v.assign(size_t(100), 0));
    VX_CHECK(!v.insert(size_t(1), size_t(100), 0));
    VX_CHECK(is(v, { 1, 2, 3 }));
}

//=========================================================================
// object lifetimes
//=========================================================================

// must run after the tests that use tracked
VX_TEST_CASE(vector_object_lifetimes)
{
    {
        vec<tracked> v;
        for (int i = 0; i < 100; ++i)
        {
            v.push_back(tracked(i));
        }
        VX_CHECK(tracked::live >= 100);
        v.erase(size_t(10), size_t(20));
        vec<tracked> copy(v);
        v.resize(5);
    }
    VX_CHECK(tracked::live == 0);
    VX_CHECK(tracked::bad == 0);
}

//=============================================================================
// aggregates
//=============================================================================

VX_TEST_CASE(vector_aggregate)
{
    struct pair
    {
        int a;
        int b;
    };

    vec<pair> v;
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
