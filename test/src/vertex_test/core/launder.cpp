#include <cstddef>
#include <new>
#include <type_traits>

#include "vertex/core/memory/launder.hpp"
#include "vertex_test/test.hpp"

namespace {

using namespace vx;

//=========================================================================
// helpers
//=========================================================================

// A const member is what makes laundering necessary: after replacing the
// object via placement new, the original pointer may not be used to read it.
struct with_const
{
    const int value;
    explicit with_const(const int v) : value(v)
    {}
};

struct plain
{
    int a;
    double b;
};

constexpr int k_global = 42;

//=========================================================================
// compile-time checks
//=========================================================================

VX_STATIC_CHECK((std::is_same<decltype(mem::launder(static_cast<int*>(nullptr))), int*>::value));
VX_STATIC_CHECK((std::is_same<decltype(mem::launder(static_cast<const int*>(nullptr))), const int*>::value));
VX_STATIC_CHECK((std::is_same<decltype(mem::launder(static_cast<volatile int*>(nullptr))), volatile int*>::value));
VX_STATIC_CHECK(
    (std::is_same<decltype(mem::launder(static_cast<const volatile plain*>(nullptr))), const volatile plain*>::value));
VX_STATIC_CHECK((std::is_same<decltype(mem::launder(static_cast<int**>(nullptr))), int**>::value));

VX_STATIC_CHECK(noexcept(mem::launder(static_cast<int*>(nullptr))));
VX_STATIC_CHECK(noexcept(mem::launder(static_cast<with_const*>(nullptr))));

// constexpr use (needs a constexpr-capable launder, which every supported
// builtin path provides, and the identity fallback trivially does)
constexpr const int* k_laundered = mem::launder(&k_global);
VX_STATIC_CHECK(k_laundered == &k_global);
VX_STATIC_CHECK(*k_laundered == 42);

} // namespace

//=========================================================================
// launder
//=========================================================================

VX_TEST_CASE(mem_launder)
{
    VX_SECTION("identity for an ordinary object");
    {
        int x = 5;
        int* const p = mem::launder(&x);
        VX_CHECK(p == &x);
        VX_CHECK(*p == 5);

        *p = 9;
        VX_CHECK(x == 9);
    }

    VX_SECTION("preserves cv-qualifiers");
    {
        const int c = 3;
        volatile int v = 4;
        const volatile int cv = 6;

        VX_CHECK(mem::launder(&c) == &c);
        VX_CHECK(mem::launder(&v) == &v);
        VX_CHECK(mem::launder(&cv) == &cv);
    }

    VX_SECTION("struct and members");
    {
        plain s{ 7, 2.5 };
        plain* const p = mem::launder(&s);
        VX_CHECK(p == &s);
        VX_CHECK(p->a == 7);
        VX_CHECK(p->b == 2.5);
    }

    VX_SECTION("array element");
    {
        int arr[4] = { 1, 2, 3, 4 };
        int* const p = mem::launder(&arr[2]);
        VX_CHECK(p == &arr[2]);
        VX_CHECK(*p == 3);
    }

    VX_SECTION("pointer to pointer");
    {
        int x = 1;
        int* ptr = &x;
        int** const pp = mem::launder(&ptr);
        VX_CHECK(pp == &ptr);
        VX_CHECK(**pp == 1);
    }

    VX_SECTION("idempotent");
    {
        int x = 11;
        VX_CHECK(mem::launder(mem::launder(&x)) == &x);
    }

    VX_SECTION("object replaced via placement new (const member)");
    {
        alignas(with_const) unsigned char storage[sizeof(with_const)];

        with_const* const first = ::new (static_cast<void*>(storage)) with_const(1);
        VX_CHECK(first->value == 1);

        first->~with_const();
        with_const* const second = ::new (static_cast<void*>(storage)) with_const(2);

        // Same address; only the laundered pointer is guaranteed to refer
        // to the new object.
        with_const* const reached = mem::launder(first);
        VX_CHECK(reached == second);
        VX_CHECK(reached->value == 2);

        second->~with_const();
    }

    VX_SECTION("object replaced via placement new (storage reinterpret)");
    {
        alignas(with_const) unsigned char storage[sizeof(with_const)];

        ::new (static_cast<void*>(storage)) with_const(10);
        with_const* const p = mem::launder(reinterpret_cast<with_const*>(storage));
        VX_CHECK(p->value == 10);
        p->~with_const();

        ::new (static_cast<void*>(storage)) with_const(20);
        with_const* const q = mem::launder(reinterpret_cast<with_const*>(storage));
        VX_CHECK(q->value == 20);
        q->~with_const();
    }
}

int main(int argc, char** argv)
{
    return VX_RUN_TESTS(argc, argv);
}
