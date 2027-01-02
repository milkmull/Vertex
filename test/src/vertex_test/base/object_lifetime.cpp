#include <cstddef>
#include <cstring>
#include <type_traits>
#include <vector>

#include "vertex/base/memory/object_lifetime.hpp"
#include "vertex_test/base/object_lifetime_common.hpp"
#include "vertex_test/test.hpp"

namespace {

using namespace vx;

//=========================================================================
// helpers
//=========================================================================

// Not trivially default constructible (vptr) but with an implicit, non-user-provided
// constructor, so T() zero-initializes x while `new T` would not.
struct polymorphic
{
    int x;
    virtual ~polymorphic()
    {}
};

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

//=========================================================================
// compile-time checks
//=========================================================================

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
