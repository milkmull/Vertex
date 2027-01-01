#include <cstddef>
#include <cstdint>
#include <cstring>
#include <type_traits>
#include <vector>

#include "vertex/core/memory/object_lifetime.hpp"
#include "vertex_test/test.hpp"

namespace {

using namespace vx;

//=========================================================================
// helpers
//=========================================================================

struct counters
{
    int ctor = 0;
    int copy = 0;
    int move = 0;
    int dtor = 0;

    void reset()
    {
        *this = counters();
    }
};

counters g_counts;

struct tracked
{
    int value;

    tracked() : value(-1)
    { ++g_counts.ctor; }
    explicit tracked(const int v) : value(v)
    { ++g_counts.ctor; }
    tracked(const tracked& o) : value(o.value)
    { ++g_counts.copy; }
    tracked(tracked&& o) noexcept : value(o.value)
    {
        o.value = -2;
        ++g_counts.move;
    }
    ~tracked()
    { ++g_counts.dtor; }
};

struct three
{
    int a;
    double b;
    char c;
    three(const int a_, const double b_, const char c_) : a(a_), b(b_), c(c_)
    {}
};

// Records which constructor overload the arguments were forwarded to.
struct probe
{
    int which;
    probe(int&) : which(1)
    {}
    probe(const int&) : which(2)
    {}
    probe(int&&) : which(3)
    {}
};

struct move_only
{
    int value;
    explicit move_only(const int v) : value(v)
    {}
    move_only(move_only&& o) noexcept : value(o.value)
    { o.value = -1; }
    move_only(const move_only&) = delete;
    move_only& operator=(const move_only&) = delete;
};

// Not trivially default constructible (vptr) but with an implicit, non-user-provided
// constructor, so T() zero-initializes x while `new T` would not.
struct polymorphic
{
    int x;
    virtual ~polymorphic()
    {}
};

struct trivial_pair
{
    int a;
    int b;
};

VX_WARNING_PUSH()
VX_WARNING_DISABLE_MSVC(4324) // padding added from explicit alignment

struct alignas(64) over64
{
    int value;
    explicit over64(const int v) : value(v)
    {}
    ~over64()
    { ++g_counts.dtor; }
};

struct alignas(256) over256
{
    int value;
    over256() : value(7)
    {}
    ~over256()
    { ++g_counts.dtor; }
};

struct alignas(mem::max_align) at_max
{
    int value;
    explicit at_max(const int v) : value(v)
    {}
};

VX_WARNING_POP()

bool all_equal(const unsigned char* p, const size_t n, const unsigned char v)
{
    for (size_t i = 0; i < n; ++i)
    {
        if (p[i] != v)
        {
            return false;
        }
    }
    return true;
}

bool is_aligned(const void* p, const size_t alignment)
{
    return reinterpret_cast<std::uintptr_t>(p) % alignment == 0;
}

//=========================================================================
// compile-time checks
//=========================================================================

VX_STATIC_CHECK(alignof(over64) > mem::max_align);
VX_STATIC_CHECK(alignof(over256) > mem::max_align);
VX_STATIC_CHECK(alignof(at_max) == mem::max_align);

VX_STATIC_CHECK((std::is_same<decltype(mem::construct<int>(1)), int*>::value));
VX_STATIC_CHECK((std::is_same<decltype(mem::construct<tracked>()), tracked*>::value));
VX_STATIC_CHECK((std::is_same<decltype(mem::construct<const int>(1)), const int*>::value));

VX_STATIC_CHECK((std::is_same<decltype(mem::detail::voidify(static_cast<int*>(nullptr))), void*>::value));
VX_STATIC_CHECK((std::is_same<decltype(mem::detail::voidify(static_cast<const int*>(nullptr))), void*>::value));
VX_STATIC_CHECK(
    (std::is_same<decltype(mem::detail::voidify(static_cast<const volatile int*>(nullptr))), void*>::value));

} // namespace

//=========================================================================
// voidify
//=========================================================================

VX_TEST_CASE(mem_voidify)
{
    int x = 0;
    const int c = 1;
    volatile int v = 2;
    const volatile int cv = 3;

    VX_CHECK(mem::detail::voidify(&x) == &x);
    VX_CHECK(mem::detail::voidify(&c) == &c);
    VX_CHECK(mem::detail::voidify(&v) == &v);
    VX_CHECK(mem::detail::voidify(&cv) == &cv);
    VX_CHECK(mem::detail::voidify(static_cast<int*>(nullptr)) == nullptr);
}

//=========================================================================
// construct / destroy (heap)
//=========================================================================

VX_TEST_CASE(mem_construct)
{
    VX_SECTION("default constructs a non-trivial type");
    {
        g_counts.reset();
        tracked* const p = mem::construct<tracked>();
        VX_CHECK(p != nullptr);
        VX_CHECK(p->value == -1);
        VX_CHECK(g_counts.ctor == 1);
        VX_CHECK(g_counts.dtor == 0);

        mem::destroy(p);
        VX_CHECK(g_counts.dtor == 1);
    }

    VX_SECTION("constructor argument");
    {
        g_counts.reset();
        tracked* const p = mem::construct<tracked>(5);
        VX_CHECK(p != nullptr);
        VX_CHECK(p->value == 5);
        VX_CHECK(g_counts.ctor == 1);
        mem::destroy(p);
    }

    VX_SECTION("trivial types with a value");
    {
        int* const i = mem::construct<int>(5);
        VX_CHECK(i != nullptr);
        VX_CHECK(*i == 5);

        double* const d = mem::construct<double>(2.5);
        VX_CHECK(d != nullptr);
        VX_CHECK(*d == 2.5);

        mem::destroy(i);
        mem::destroy(d);
    }

    VX_SECTION("trivial type, no arguments");
    {
        // Value is indeterminate (default-initialized); only check the allocation.
        int* const p = mem::construct<int>();
        VX_CHECK(p != nullptr);
        VX_CHECK(is_aligned(p, alignof(int)));
        mem::destroy(p);
    }

    VX_SECTION("multiple arguments");
    {
        three* const p = mem::construct<three>(1, 2.5, 'z');
        VX_CHECK(p != nullptr);
        VX_CHECK(p->a == 1);
        VX_CHECK(p->b == 2.5);
        VX_CHECK(p->c == 'z');
        mem::destroy(p);
    }

    VX_SECTION("lvalue argument is copied");
    {
        tracked src(3);
        g_counts.reset();

        tracked* const p = mem::construct<tracked>(src);
        VX_CHECK(p != nullptr);
        VX_CHECK(p->value == 3);
        VX_CHECK(g_counts.copy == 1);
        VX_CHECK(g_counts.move == 0);
        VX_CHECK(src.value == 3);
        mem::destroy(p);
    }

    VX_SECTION("rvalue argument is moved");
    {
        tracked src(4);
        g_counts.reset();

        tracked* const p = mem::construct<tracked>(static_cast<tracked&&>(src));
        VX_CHECK(p != nullptr);
        VX_CHECK(p->value == 4);
        VX_CHECK(g_counts.move == 1);
        VX_CHECK(g_counts.copy == 0);
        VX_CHECK(src.value == -2); // moved-from
        mem::destroy(p);
    }

    VX_SECTION("move-only type");
    {
        move_only* const p = mem::construct<move_only>(move_only(9));
        VX_CHECK(p != nullptr);
        VX_CHECK(p->value == 9);
        mem::destroy(p);
    }

    VX_SECTION("argument value categories are preserved");
    {
        int lvalue = 1;
        const int const_lvalue = 2;

        probe* const a = mem::construct<probe>(lvalue);
        probe* const b = mem::construct<probe>(const_lvalue);
        probe* const c = mem::construct<probe>(3);
        VX_CHECK(a != nullptr);
        VX_CHECK(b != nullptr);
        VX_CHECK(c != nullptr);

        VX_SOFT_CHECK(a->which == 1);
        VX_SOFT_CHECK(b->which == 2);
        VX_SOFT_CHECK(c->which == 3);

        mem::destroy(a);
        mem::destroy(b);
        mem::destroy(c);
    }

    VX_SECTION("const and volatile types");
    {
        const int* const c = mem::construct<const int>(7);
        VX_CHECK(c != nullptr);
        VX_CHECK(*c == 7);
        mem::destroy(c);

        volatile int* const v = mem::construct<volatile int>(8);
        VX_CHECK(v != nullptr);
        VX_CHECK(*v == 8);
        mem::destroy(v);
    }

    VX_SECTION("live objects are distinct");
    {
        tracked* const a = mem::construct<tracked>(1);
        tracked* const b = mem::construct<tracked>(2);
        VX_CHECK(a != nullptr);
        VX_CHECK(b != nullptr);
        VX_CHECK(a != b);
        VX_SOFT_CHECK(a->value == 1);
        VX_SOFT_CHECK(b->value == 2);
        mem::destroy(a);
        mem::destroy(b);
    }

    VX_SECTION("type at max_align uses the normal path and is aligned");
    {
        at_max* const p = mem::construct<at_max>(5);
        VX_CHECK(p != nullptr);
        VX_CHECK(is_aligned(p, mem::max_align));
        VX_CHECK(p->value == 5);
        mem::destroy(p);
    }
}

//=========================================================================
// over-aligned types
//=========================================================================

VX_TEST_CASE(mem_construct_over_aligned)
{
    VX_SECTION("alignas(64)");
    {
        g_counts.reset();
        over64* const p = mem::construct<over64>(11);
        VX_CHECK(p != nullptr);
        VX_CHECK(is_aligned(p, 64));
        VX_CHECK(p->value == 11);

        mem::destroy(p);
        VX_CHECK(g_counts.dtor == 1);
    }

    VX_SECTION("alignas(256), default constructed");
    {
        g_counts.reset();
        over256* const p = mem::construct<over256>();
        VX_CHECK(p != nullptr);
        VX_CHECK(is_aligned(p, 256));
        VX_CHECK(p->value == 7);

        mem::destroy(p);
        VX_CHECK(g_counts.dtor == 1);
    }

    VX_SECTION("many live allocations stay aligned and distinct");
    {
        constexpr int n = 16;
        over64* ptrs[n] = {};

        for (int i = 0; i < n; ++i)
        {
            ptrs[i] = mem::construct<over64>(i);
            VX_CHECK(ptrs[i] != nullptr);
            VX_CHECK(is_aligned(ptrs[i], 64));
        }

        for (int i = 0; i < n; ++i)
        {
            VX_SOFT_CHECK(ptrs[i]->value == i);
            for (int j = i + 1; j < n; ++j)
            {
                VX_SOFT_CHECK(ptrs[i] != ptrs[j]);
            }
        }

        for (int i = 0; i < n; ++i)
        {
            mem::destroy(ptrs[i]);
        }
    }

    VX_SECTION("destroy_safe on an over-aligned object");
    {
        g_counts.reset();
        over64* p = mem::construct<over64>(1);
        VX_CHECK(p != nullptr);

        mem::destroy_safe(p);
        VX_CHECK(p == nullptr);
        VX_CHECK(g_counts.dtor == 1);
    }
}

//=========================================================================
// destroy / destroy_safe
//=========================================================================

VX_TEST_CASE(mem_destroy)
{
    VX_SECTION("destroy runs the destructor exactly once");
    {
        g_counts.reset();
        tracked* const p = mem::construct<tracked>(1);
        VX_CHECK(p != nullptr);
        VX_CHECK(g_counts.dtor == 0);

        mem::destroy(p);
        VX_CHECK(g_counts.dtor == 1);
    }

    VX_SECTION("destroy a trivially destructible type");
    {
        int* const p = mem::construct<int>(3);
        VX_CHECK(p != nullptr);
        mem::destroy(p);
    }

    VX_SECTION("destroy_safe nulls the pointer");
    {
        g_counts.reset();
        tracked* p = mem::construct<tracked>(1);
        VX_CHECK(p != nullptr);

        mem::destroy_safe(p);
        VX_CHECK(p == nullptr);
        VX_CHECK(g_counts.dtor == 1);
    }

    VX_SECTION("destroy_safe on null is a no-op");
    {
        g_counts.reset();
        tracked* p = nullptr;
        mem::destroy_safe(p);
        VX_CHECK(p == nullptr);
        VX_CHECK(g_counts.dtor == 0);
    }

    VX_SECTION("destroy_safe twice destroys once");
    {
        g_counts.reset();
        tracked* p = mem::construct<tracked>(1);
        VX_CHECK(p != nullptr);

        mem::destroy_safe(p);
        mem::destroy_safe(p);
        VX_CHECK(p == nullptr);
        VX_CHECK(g_counts.dtor == 1);
    }

    VX_SECTION("destroy_safe on a trivial type");
    {
        int* p = mem::construct<int>(1);
        VX_CHECK(p != nullptr);
        mem::destroy_safe(p);
        VX_CHECK(p == nullptr);
    }
}

//=========================================================================
// construct_in_place / destroy_in_place (caller-provided storage)
//=========================================================================

VX_TEST_CASE(mem_construct_in_place)
{
    VX_SECTION("constructs into caller storage without allocating");
    {
        alignas(tracked) unsigned char storage[sizeof(tracked)];
        tracked* const p = reinterpret_cast<tracked*>(storage);

        g_counts.reset();
        mem::construct_in_place(p, 12);
        VX_CHECK(g_counts.ctor == 1);
        VX_CHECK(p->value == 12);

        mem::destroy_in_place(p);
        VX_CHECK(g_counts.dtor == 1);
    }

    VX_SECTION("default construction of a non-trivial type");
    {
        alignas(tracked) unsigned char storage[sizeof(tracked)];
        tracked* const p = reinterpret_cast<tracked*>(storage);

        g_counts.reset();
        mem::construct_in_place(p);
        VX_CHECK(p->value == -1);
        mem::destroy_in_place(p);
    }

    VX_SECTION("multiple arguments");
    {
        alignas(three) unsigned char storage[sizeof(three)];
        three* const p = reinterpret_cast<three*>(storage);

        mem::construct_in_place(p, 4, 0.5, 'q');
        VX_CHECK(p->a == 4);
        VX_CHECK(p->b == 0.5);
        VX_CHECK(p->c == 'q');
        mem::destroy_in_place(p);
    }

    VX_SECTION("aggregate, all members");
    {
        trivial_pair p;
        mem::construct_in_place(&p, 1, 2);
        VX_CHECK(p.a == 1 && p.b == 2);
    }

    VX_SECTION("aggregate, copied from another one");
    {
        const trivial_pair src = { 3, 4 };
        trivial_pair p;
        mem::construct_in_place(&p, src);
        VX_CHECK(p.a == 3 && p.b == 4);
    }

    VX_SECTION("aggregate on the heap");
    {
        trivial_pair* const p = mem::construct<trivial_pair>(5, 6);
        VX_CHECK(p != nullptr);
        VX_CHECK(p->a == 5 && p->b == 6);
        mem::destroy(p);
    }

    VX_SECTION("other types never use braces");
    {
        // (3, 1) is three ones, { 3, 1 } would be a three and a one
        alignas(std::vector<int>) unsigned char storage[sizeof(std::vector<int>)];
        std::vector<int>* const p = reinterpret_cast<std::vector<int>*>(storage);

        mem::construct_in_place(p, static_cast<size_t>(3), 1);
        VX_CHECK(p->size() == 3);
        mem::destroy_in_place(p);
    }

    VX_SECTION("value-initializes when the type is not trivially default constructible");
    {
        alignas(polymorphic) unsigned char storage[sizeof(polymorphic)];
        mem::set(storage, 0xAB, sizeof(storage));

        polymorphic* const p = reinterpret_cast<polymorphic*>(storage);
        mem::construct_in_place(p);
        VX_CHECK(p->x == 0);
        mem::destroy_in_place(p);
    }

    VX_SECTION("default-initializes (no zeroing) when trivially default constructible");
    {
        alignas(int) unsigned char storage[sizeof(int)];
        mem::set(storage, 0xAB, sizeof(storage));

        mem::construct_in_place(reinterpret_cast<int*>(storage));

        // Practical check: the existing bytes are left untouched.
        VX_CHECK(all_equal(storage, sizeof(storage), 0xAB));
    }

    VX_SECTION("trivial struct is not zeroed either");
    {
        alignas(trivial_pair) unsigned char storage[sizeof(trivial_pair)];
        mem::set(storage, 0xCD, sizeof(storage));

        mem::construct_in_place(reinterpret_cast<trivial_pair*>(storage));
        VX_CHECK(all_equal(storage, sizeof(storage), 0xCD));
    }

    VX_SECTION("array of objects");
    {
        constexpr int n = 5;
        alignas(tracked) unsigned char storage[n * sizeof(tracked)];
        tracked* const arr = reinterpret_cast<tracked*>(storage);

        g_counts.reset();
        for (int i = 0; i < n; ++i)
        {
            mem::construct_in_place(arr + i, i * 10);
        }
        VX_CHECK(g_counts.ctor == n);

        for (int i = 0; i < n; ++i)
        {
            VX_SOFT_CHECK(arr[i].value == i * 10);
        }

        for (int i = 0; i < n; ++i)
        {
            mem::destroy_in_place(arr + i);
        }
        VX_CHECK(g_counts.dtor == n);
    }

    VX_SECTION("forwarding into storage");
    {
        alignas(tracked) unsigned char storage[sizeof(tracked)];
        tracked* const p = reinterpret_cast<tracked*>(storage);

        tracked src(6);
        g_counts.reset();

        mem::construct_in_place(p, static_cast<tracked&&>(src));
        VX_CHECK(g_counts.move == 1);
        VX_CHECK(p->value == 6);
        mem::destroy_in_place(p);
    }

    VX_SECTION("destroy_in_place on a trivial type leaves the bytes alone");
    {
        alignas(int) unsigned char storage[sizeof(int)];
        int* const p = reinterpret_cast<int*>(storage);

        mem::construct_in_place(p, 77);
        mem::destroy_in_place(p);

        const int expected = 77;
        VX_CHECK(std::memcmp(storage, &expected, sizeof(int)) == 0);
    }
}

struct pinned
{
    int value;
    explicit pinned(const int v) : value(v)
    {}
    pinned(const pinned&) = delete;
    pinned& operator=(const pinned&) = delete;
};

struct pinned_pair
{
    const int key;
    pinned value;
};

VX_TEST_CASE(mem_construct_in_place_with)
{
    VX_SECTION("nothing is copied or moved");
    {
        alignas(tracked) unsigned char storage[sizeof(tracked)];
        tracked* const p = reinterpret_cast<tracked*>(storage);

        g_counts.reset();
        mem::construct_in_place_with(p, [] { return tracked(3); });
        VX_CHECK(p->value == 3);
        VX_CHECK(g_counts.ctor == 1 && g_counts.copy == 0 && g_counts.move == 0 && g_counts.dtor == 0);
        mem::destroy_in_place(p);
        VX_CHECK(g_counts.dtor == 1);
    }

    VX_SECTION("aggregate with a member that can't be moved");
    {
        alignas(pinned_pair) unsigned char storage[sizeof(pinned_pair)];
        pinned_pair* const p = reinterpret_cast<pinned_pair*>(storage);

        mem::construct_in_place_with(p, [] { return pinned_pair{ 1, mem::make_value<pinned>(2) }; });
        VX_CHECK(p->key == 1 && p->value.value == 2);
        mem::destroy_in_place(p);
    }

    VX_SECTION("the function object is called once, with its value category");
    {
        struct maker
        {
            int operator()() &
            {
                return 1;
            }
            int operator()() &&
            {
                return 2;
            }
        };

        int value = 0;
        maker m;
        mem::construct_in_place_with(&value, m);
        VX_CHECK(value == 1);
        mem::construct_in_place_with(&value, maker());
        VX_CHECK(value == 2);
    }
}

int main(int argc, char** argv)
{
    return VX_RUN_TESTS(argc, argv);
}
