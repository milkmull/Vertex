#include <cstddef>
#include <utility>

#include "vertex/core/memory/addressof.hpp" // adjust to the real header path
#include "vertex_test/test.hpp"      // adjust to the header that defines VX_TEST_CASE

namespace {

// Type whose operator& is overloaded and returns garbage; addressof must bypass it.
struct evil
{
    int value = 0;

    int* operator&()
    {
        return nullptr;
    }

    const int* operator&() const
    {
        return nullptr;
    }

    const volatile int* operator&() const volatile
    {
        return nullptr;
    }
};

struct plain
{
    int a;
    char b;
};

int free_function(int x)
{
    return x + 1;
}

void void_function()
{}

// Detects whether vx::mem::addressof(std::declval<T>()) is well-formed.
template <typename...>
struct make_void
{
    using type = void;
};

template <typename T, typename = void>
struct is_addressof_callable : std::false_type
{};

template <typename T>
struct is_addressof_callable<T, typename make_void<decltype(vx::mem::addressof(std::declval<T>()))>::type> : std::true_type
{};

// Constant-evaluation target (only used when addressof is constexpr).
constexpr int g_constexpr_value = 42;

} // namespace

VX_TEST_CASE(test_addressof_basic_object)
{
    VX_SECTION("int");
    {
        int x = 5;
        VX_CHECK(vx::mem::addressof(x) == &x);
    }

    VX_SECTION("struct");
    {
        plain p{ 1, 'a' };
        VX_CHECK(vx::mem::addressof(p) == &p);
        VX_CHECK(vx::mem::addressof(p.a) == &p.a);
        VX_CHECK(vx::mem::addressof(p.b) == &p.b);
    }

    VX_SECTION("pointer to pointer");
    {
        int x = 0;
        int* px = &x;
        int** ppx = vx::mem::addressof(px);
        VX_CHECK(ppx == &px);
        VX_CHECK(*ppx == &x);
    }
}

VX_TEST_CASE(test_addressof_cv_qualified)
{
    VX_SECTION("const");
    {
        const int x = 5;
        const int* p = vx::mem::addressof(x);
        VX_CHECK(p == &x);
    }

    VX_SECTION("volatile");
    {
        volatile int x = 5;
        volatile int* p = vx::mem::addressof(x);
        VX_CHECK(p == &x);
    }

    VX_SECTION("const volatile");
    {
        const volatile int x = 5;
        const volatile int* p = vx::mem::addressof(x);
        VX_CHECK(p == &x);
    }

    VX_SECTION("const struct");
    {
        const plain p{ 1, 'a' };
        VX_CHECK(vx::mem::addressof(p) == &p);
    }
}

VX_TEST_CASE(test_addressof_overloaded_operator_amp)
{
    VX_SECTION("non-const");
    {
        evil e;
        VX_CHECK(&e == nullptr); // sanity: operator& really is hijacked
        evil* p = vx::mem::addressof(e);
        VX_CHECK(p != nullptr);
        VX_CHECK(static_cast<void*>(p) == static_cast<void*>(&e.value));
    }

    VX_SECTION("const");
    {
        const evil e{};
        VX_CHECK(&e == nullptr);
        const evil* p = vx::mem::addressof(e);
        VX_CHECK(p != nullptr);
        VX_CHECK(static_cast<const void*>(p) == static_cast<const void*>(&e.value));
    }

    VX_SECTION("volatile");
    {
        volatile evil e{};
        VX_CHECK(&e == nullptr);
        volatile evil* p = vx::mem::addressof(e);
        VX_CHECK(p != nullptr);
    }

    VX_SECTION("const volatile");
    {
        const volatile evil e{};
        VX_CHECK(&e == nullptr);
        const volatile evil* p = vx::mem::addressof(e);
        VX_CHECK(p != nullptr);
    }

    VX_SECTION("array of evil");
    {
        evil arr[3];
        VX_CHECK(vx::mem::addressof(arr[0]) != nullptr);
        VX_CHECK(vx::mem::addressof(arr[1]) == vx::mem::addressof(arr[0]) + 1);
        VX_CHECK(vx::mem::addressof(arr[2]) == vx::mem::addressof(arr[0]) + 2);
    }
}

VX_TEST_CASE(test_addressof_functions)
{
    VX_SECTION("function with args");
    {
        auto* p = vx::mem::addressof(free_function);
        VX_CHECK(p == &free_function);
        VX_CHECK(p(1) == 2);
    }

    VX_SECTION("void function");
    {
        auto* p = vx::mem::addressof(void_function);
        VX_CHECK(p == &void_function);
        p();
    }

    VX_SECTION("function reference");
    {
        int (&ref)(int) = free_function;
        VX_CHECK(vx::mem::addressof(ref) == &free_function);
    }
}

VX_TEST_CASE(test_addressof_arrays)
{
    VX_SECTION("array of int");
    {
        int arr[4] = { 1, 2, 3, 4 };
        int (*p)[4] = vx::mem::addressof(arr);
        VX_CHECK(p == &arr);
        VX_CHECK(static_cast<void*>(p) == static_cast<void*>(&arr[0]));
    }

    VX_SECTION("const array");
    {
        const int arr[3] = { 1, 2, 3 };
        const int (*p)[3] = vx::mem::addressof(arr);
        VX_CHECK(p == &arr);
    }

    VX_SECTION("array element");
    {
        int arr[3] = { 1, 2, 3 };
        VX_CHECK(vx::mem::addressof(arr[1]) == &arr[1]);
    }
}

VX_TEST_CASE(test_addressof_returns_same_for_aliases)
{
    int x = 7;
    int& r = x;
    VX_CHECK(vx::mem::addressof(r) == vx::mem::addressof(x));
    VX_CHECK(vx::mem::addressof(r) == &x);
}

VX_TEST_CASE(test_addressof_noexcept)
{
    int x = 0;
    VX_STATIC_CHECK(noexcept(vx::mem::addressof(x)));
    VX_STATIC_CHECK(noexcept(vx::mem::addressof(free_function)));
    (void)x;
}

VX_TEST_CASE(test_addressof_return_types)
{
    VX_STATIC_CHECK((std::is_same<decltype(vx::mem::addressof(std::declval<int&>())), int*>::value));
    VX_STATIC_CHECK((std::is_same<decltype(vx::mem::addressof(std::declval<const int&>())), const int*>::value));
    VX_STATIC_CHECK(
        (std::is_same<decltype(vx::mem::addressof(std::declval<volatile int&>())), volatile int*>::value));
    VX_STATIC_CHECK((std::is_same<decltype(vx::mem::addressof(std::declval<int (&)(int)>())), int (*)(int)>::value));
    VX_STATIC_CHECK((std::is_same<decltype(vx::mem::addressof(std::declval<int (&)[4]>())), int (*)[4]>::value));
}

VX_TEST_CASE(test_addressof_rvalue_deleted)
{
    // Lvalues are accepted.
    VX_STATIC_CHECK((is_addressof_callable<int&>::value));
    VX_STATIC_CHECK((is_addressof_callable<const int&>::value));

    // Rvalues (temporaries) must be rejected via the deleted overload.
    VX_STATIC_CHECK((!is_addressof_callable<int>::value));
    VX_STATIC_CHECK((!is_addressof_callable<const int>::value));
    VX_STATIC_CHECK((!is_addressof_callable<int&&>::value));
    VX_STATIC_CHECK((!is_addressof_callable<const int&&>::value));
    VX_STATIC_CHECK((!is_addressof_callable<plain>::value));
    VX_STATIC_CHECK((!is_addressof_callable<evil>::value));
}

#if VX_DETAIL_MEM_HAVE_BUILTIN_ADDRESSOF

VX_TEST_CASE(test_addressof_constexpr)
{
    constexpr const int* p = vx::mem::addressof(g_constexpr_value);
    VX_STATIC_CHECK(p == &g_constexpr_value);
    VX_CHECK(*p == 42);
}

#endif

int main(int argc, char** argv)
{
    return VX_RUN_TESTS(argc, argv);
}
