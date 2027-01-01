#include <cstddef>
#include <functional>
#include <memory>
#include <type_traits>
#include <utility>

#include "vertex/core/functional/invoke.hpp"
#include "vertex_test/test.hpp"

// some of these are only used in decltype and noexcept
VX_WARNING_DISABLE_CLANG("-Wunneeded-internal-declaration")

namespace {

//=============================================================================
// helpers
//=============================================================================

int free_add(int a, int b)
{
    return a + b;
}

int free_negate(int a)
{
    return -a;
}

int g_void_calls = 0;

void free_void()
{
    ++g_void_calls;
}

void free_void_arg(int n)
{
    g_void_calls += n;
}

int& free_ref(int& x)
{
    return x;
}

const int& free_cref(const int& x)
{
    return x;
}

void free_noexcept() noexcept
{}

int free_noexcept_int() noexcept
{
    return 7;
}

void free_may_throw()
{}

int free_may_throw_int()
{
    return 7;
}

std::unique_ptr<int> take_and_return(std::unique_ptr<int> p)
{
    return p;
}

int sum_unique(std::unique_ptr<int> a, std::unique_ptr<int> b)
{
    return *a + *b;
}

struct adder
{
    int operator()(int a, int b) const
    {
        return a + b;
    }
};

struct counter
{
    int n = 0;

    int operator()()
    {
        return ++n;
    }
};

// Distinguishes the value category / cv of the callable itself.
struct callable_qualifiers
{
    int operator()() &
    {
        return 1;
    }

    int operator()() &&
    {
        return 2;
    }

    int operator()() const&
    {
        return 3;
    }

    int operator()() const&&
    {
        return 4;
    }
};

// Distinguishes the value category / cv of the arguments.
struct arg_categorizer
{
    int operator()(int&) const
    {
        return 1;
    }

    int operator()(const int&) const
    {
        return 2;
    }

    int operator()(int&&) const
    {
        return 3;
    }

    int operator()(const int&&) const
    {
        return 4;
    }
};

struct base
{
    int value = 10;

    virtual ~base() = default;

    int get() const
    {
        return value;
    }

    int add(int n)
    {
        value += n;
        return value;
    }

    virtual int virt() const
    {
        return 1;
    }
};

struct derived : base
{
    int virt() const override
    {
        return 2;
    }
};

struct qualifiers
{
    int lref() &
    {
        return 1;
    }

    int rref() &&
    {
        return 2;
    }

    int cref() const&
    {
        return 3;
    }

    int vol() volatile
    {
        return 4;
    }

    int cv() const volatile
    {
        return 5;
    }
};

// Pointer-like type (not a base, not a reference_wrapper): invoke must go through operator*.
struct ptr_like
{
    base* p;

    base& operator*() const
    {
        return *p;
    }
};

struct wrapper
{
    int v;

    wrapper(int x) : v(x)
    {}
};

struct throwing_wrapper
{
    int v;

    throwing_wrapper(int x) : v(x) // not noexcept
    {}
};

constexpr int cx_add(int a, int b)
{
    return a + b;
}

struct cx_struct
{
    int v;

    constexpr int get() const
    {
        return v;
    }
};

constexpr cx_struct g_cx{ 5 };

//=============================================================================
// SFINAE detection
//=============================================================================

template <typename...>
struct make_void
{
    using type = void;
};

template <typename Void, typename Fn, typename... Args>
struct can_invoke_impl : std::false_type
{};

template <typename Fn, typename... Args>
struct can_invoke_impl<typename make_void<decltype(vx::invoke(std::declval<Fn>(), std::declval<Args>()...))>::type,
    Fn,
    Args...> : std::true_type
{};

template <typename Fn, typename... Args>
using can_invoke = can_invoke_impl<void, Fn, Args...>;

// Whether the compiler itself accepts (obj.*fn)().
template <typename Void, typename Fn, typename Obj>
struct can_dot_star_impl : std::false_type
{};

template <typename Fn, typename Obj>
struct can_dot_star_impl<typename make_void<decltype((std::declval<Obj>().*std::declval<Fn>())())>::type, Fn, Obj> : std::true_type
{};

template <typename Fn, typename Obj>
using can_dot_star = can_dot_star_impl<void, Fn, Obj>;

template <typename Void, typename Ret, typename Fn, typename... Args>
struct can_invoke_r_impl : std::false_type
{};

template <typename Ret, typename Fn, typename... Args>
struct can_invoke_r_impl<
    typename make_void<decltype(vx::invoke_r<Ret>(std::declval<Fn>(), std::declval<Args>()...))>::type,
    Ret,
    Fn,
    Args...> : std::true_type
{};

template <typename Ret, typename Fn, typename... Args>
using can_invoke_r = can_invoke_r_impl<void, Ret, Fn, Args...>;

} // namespace

//=============================================================================
// invoke: callables
//=============================================================================

VX_TEST_CASE(test_invoke_free_function)
{
    VX_SECTION("function name");
    VX_CHECK(vx::invoke(free_add, 1, 2) == 3);

    VX_SECTION("function pointer");
    {
        int (*fp)(int, int) = &free_add;
        VX_CHECK(vx::invoke(fp, 4, 5) == 9);
    }

    VX_SECTION("function reference");
    {
        int (&fr)(int) = free_negate;
        VX_CHECK(vx::invoke(fr, 3) == -3);
    }

    VX_SECTION("address-of function");
    VX_CHECK(vx::invoke(&free_negate, 8) == -8);

    VX_SECTION("void function");
    {
        g_void_calls = 0;
        vx::invoke(free_void);
        VX_CHECK(g_void_calls == 1);
        vx::invoke(free_void_arg, 4);
        VX_CHECK(g_void_calls == 5);
    }
}

VX_TEST_CASE(test_invoke_functor_and_lambda)
{
    VX_SECTION("const functor");
    VX_CHECK(vx::invoke(adder{}, 2, 3) == 5);

    VX_SECTION("stateful functor mutates the original when passed as lvalue");
    {
        counter c;
        VX_CHECK(vx::invoke(c) == 1);
        VX_CHECK(vx::invoke(c) == 2);
        VX_CHECK(c.n == 2);
    }

    VX_SECTION("lambda");
    {
        int offset = 10;
        auto l = [offset](int x)
        { return x + offset; };
        VX_CHECK(vx::invoke(l, 5) == 15);
    }

    VX_SECTION("mutable lambda via lvalue");
    {
        int calls = 0;
        auto l = [&calls]() mutable
        { return ++calls; };
        VX_CHECK(vx::invoke(l) == 1);
        VX_CHECK(vx::invoke(l) == 2);
        VX_CHECK(calls == 2);
    }

    VX_SECTION("std::function");
    {
        std::function<int(int, int)> f = free_add;
        VX_CHECK(vx::invoke(f, 6, 7) == 13);
    }

    VX_SECTION("captureless lambda converted to function pointer");
    {
        int (*fp)(int) = [](int x)
        { return x * 2; };
        VX_CHECK(vx::invoke(fp, 21) == 42);
    }
}

VX_TEST_CASE(test_invoke_forwards_callable_category)
{
    callable_qualifiers c;
    const callable_qualifiers cc{};

    VX_CHECK(vx::invoke(c) == 1);
    VX_CHECK(vx::invoke(std::move(c)) == 2);
    VX_CHECK(vx::invoke(cc) == 3);
    VX_CHECK(vx::invoke(std::move(cc)) == 4);
    VX_CHECK(vx::invoke(callable_qualifiers{}) == 2);
}

VX_TEST_CASE(test_invoke_forwards_argument_category)
{
    arg_categorizer f;
    int x = 0;
    const int cx = 0;

    VX_CHECK(vx::invoke(f, x) == 1);
    VX_CHECK(vx::invoke(f, cx) == 2);
    VX_CHECK(vx::invoke(f, std::move(x)) == 3);
    VX_CHECK(vx::invoke(f, std::move(cx)) == 4);
    VX_CHECK(vx::invoke(f, 5) == 3);
}

//=============================================================================
// invoke: pointers to member functions
//=============================================================================

VX_TEST_CASE(test_invoke_member_function_pointer)
{
    VX_SECTION("object reference");
    {
        base b;
        VX_CHECK(vx::invoke(&base::get, b) == 10);
        VX_CHECK(vx::invoke(&base::add, b, 5) == 15);
        VX_CHECK(b.value == 15);
    }

    VX_SECTION("const object");
    {
        const base b{};
        VX_CHECK(vx::invoke(&base::get, b) == 10);
    }

    VX_SECTION("rvalue object");
    VX_CHECK(vx::invoke(&base::get, base{}) == 10);

    VX_SECTION("raw pointer");
    {
        base b;
        base* p = &b;
        const base* cp = &b;
        VX_CHECK(vx::invoke(&base::add, p, 1) == 11);
        VX_CHECK(vx::invoke(&base::get, cp) == 11);
    }

    VX_SECTION("smart pointer");
    {
        std::unique_ptr<base> up(new base);
        std::shared_ptr<base> sp = std::make_shared<base>();
        VX_CHECK(vx::invoke(&base::add, up, 2) == 12);
        VX_CHECK(vx::invoke(&base::get, sp) == 10);
    }

    VX_SECTION("std::reference_wrapper");
    {
        base b;
        std::reference_wrapper<base> rw(b);
        VX_CHECK(vx::invoke(&base::add, rw, 3) == 13);
        VX_CHECK(b.value == 13);
    }

    VX_SECTION("custom pointer-like");
    {
        base b;
        ptr_like pl{ &b };
        VX_CHECK(vx::invoke(&base::add, pl, 4) == 14);
        VX_CHECK(b.value == 14);
    }

    VX_SECTION("derived object through base member pointer");
    {
        derived d;
        VX_CHECK(vx::invoke(&base::get, d) == 10);
        VX_CHECK(vx::invoke(&base::add, &d, 1) == 11);
    }

    VX_SECTION("virtual dispatch");
    {
        derived d;
        base& br = d;
        VX_CHECK(vx::invoke(&base::virt, br) == 2);
        VX_CHECK(vx::invoke(&base::virt, &d) == 2);
        VX_CHECK(vx::invoke(&derived::virt, d) == 2);
    }
}

VX_TEST_CASE(test_invoke_member_function_qualifiers)
{
    qualifiers q;
    const qualifiers cq{};
    volatile qualifiers vq{};
    const volatile qualifiers cvq{};

    VX_CHECK(vx::invoke(&qualifiers::lref, q) == 1);
    VX_CHECK(vx::invoke(&qualifiers::rref, qualifiers{}) == 2);
    VX_CHECK(vx::invoke(&qualifiers::rref, std::move(q)) == 2);
    VX_CHECK(vx::invoke(&qualifiers::cref, q) == 3);
    VX_CHECK(vx::invoke(&qualifiers::cref, cq) == 3);
    // Calling a const& member function on an rvalue through .* is only valid
    // since C++20, and some compilers allow it earlier, so match the compiler.
    VX_STATIC_CHECK((can_invoke<decltype(&qualifiers::cref), qualifiers>::value ==
        can_dot_star<decltype(&qualifiers::cref), qualifiers>::value));
    VX_STATIC_CHECK((can_invoke<decltype(&qualifiers::cref), const qualifiers&>::value));
    VX_CHECK(vx::invoke(&qualifiers::vol, vq) == 4);
    VX_CHECK(vx::invoke(&qualifiers::vol, q) == 4);
    VX_CHECK(vx::invoke(&qualifiers::cv, cvq) == 5);
    VX_CHECK(vx::invoke(&qualifiers::cv, q) == 5);
}

//=============================================================================
// invoke: pointers to data members
//=============================================================================

VX_TEST_CASE(test_invoke_member_data_pointer)
{
    VX_SECTION("lvalue object");
    {
        base b;
        VX_CHECK(vx::invoke(&base::value, b) == 10);
        vx::invoke(&base::value, b) = 99;
        VX_CHECK(b.value == 99);
    }

    VX_SECTION("returns a reference to the member");
    {
        base b;
        VX_CHECK(&vx::invoke(&base::value, b) == &b.value);
    }

    VX_SECTION("const object");
    {
        const base b{};
        VX_CHECK(vx::invoke(&base::value, b) == 10);
        VX_CHECK(&vx::invoke(&base::value, b) == &b.value);
    }

    VX_SECTION("rvalue object");
    VX_CHECK(vx::invoke(&base::value, base{}) == 10);

    VX_SECTION("pointer");
    {
        base b;
        base* p = &b;
        vx::invoke(&base::value, p) = 5;
        VX_CHECK(b.value == 5);
    }

    VX_SECTION("smart pointer");
    {
        std::unique_ptr<base> up(new base);
        vx::invoke(&base::value, up) = 6;
        VX_CHECK(up->value == 6);
    }

    VX_SECTION("std::reference_wrapper");
    {
        base b;
        std::reference_wrapper<base> rw(b);
        vx::invoke(&base::value, rw) = 7;
        VX_CHECK(b.value == 7);
    }

    VX_SECTION("custom pointer-like");
    {
        base b;
        ptr_like pl{ &b };
        vx::invoke(&base::value, pl) = 8;
        VX_CHECK(b.value == 8);
    }

    VX_SECTION("derived object");
    {
        derived d;
        VX_CHECK(&vx::invoke(&base::value, d) == &d.value);
    }
}

//=============================================================================
// invoke: return types / forwarding
//=============================================================================

VX_TEST_CASE(test_invoke_return_types)
{
    VX_STATIC_CHECK((std::is_same<decltype(vx::invoke(free_add, 1, 2)), int>::value));
    VX_STATIC_CHECK((std::is_same<decltype(vx::invoke(free_void)), void>::value));

    VX_STATIC_CHECK((std::is_same<decltype(vx::invoke(free_ref, std::declval<int&>())), int&>::value));
    VX_STATIC_CHECK((std::is_same<decltype(vx::invoke(free_cref, std::declval<int&>())), const int&>::value));

    VX_STATIC_CHECK((std::is_same<decltype(vx::invoke(&base::value, std::declval<base&>())), int&>::value));
    VX_STATIC_CHECK((std::is_same<decltype(vx::invoke(&base::value, std::declval<const base&>())), const int&>::value));
    VX_STATIC_CHECK((std::is_same<decltype(vx::invoke(&base::value, std::declval<base&&>())), int&&>::value));
    VX_STATIC_CHECK((std::is_same<decltype(vx::invoke(&base::value, std::declval<base*>())), int&>::value));

    VX_STATIC_CHECK((std::is_same<decltype(vx::invoke(&base::get, std::declval<base&>())), int>::value));
}

VX_TEST_CASE(test_invoke_preserves_reference_returns)
{
    int x = 3;

    int& r = vx::invoke(free_ref, x);
    VX_CHECK(&r == &x);

    r = 11;
    VX_CHECK(x == 11);

    const int& cr = vx::invoke(free_cref, x);
    VX_CHECK(&cr == &x);
}

VX_TEST_CASE(test_invoke_move_only)
{
    VX_SECTION("move-only argument and return");
    {
        std::unique_ptr<int> p(new int(5));
        int* raw = p.get();
        std::unique_ptr<int> r = vx::invoke(take_and_return, std::move(p));
        VX_CHECK(p == nullptr);
        VX_CHECK(r.get() == raw);
    }

    VX_SECTION("multiple move-only arguments");
    {
        std::unique_ptr<int> a(new int(2));
        std::unique_ptr<int> b(new int(3));
        VX_CHECK(vx::invoke(sum_unique, std::move(a), std::move(b)) == 5);
    }
}

//=============================================================================
// invoke: noexcept / constexpr / SFINAE
//=============================================================================

VX_TEST_CASE(test_invoke_noexcept)
{
    VX_STATIC_CHECK(noexcept(vx::invoke(free_noexcept)));
    VX_STATIC_CHECK(noexcept(vx::invoke(free_noexcept_int)));
    VX_STATIC_CHECK(!noexcept(vx::invoke(free_may_throw)));
    VX_STATIC_CHECK(!noexcept(vx::invoke(free_may_throw_int)));

    // adder::operator() is not noexcept.
    VX_STATIC_CHECK(!noexcept(vx::invoke(adder{}, 1, 2)));

    auto ne = []() noexcept
    { return 1; };
    VX_STATIC_CHECK(noexcept(vx::invoke(ne)));
}

VX_TEST_CASE(test_invoke_constexpr)
{
    VX_STATIC_CHECK(vx::invoke(cx_add, 1, 2) == 3);
    VX_STATIC_CHECK(vx::invoke(&cx_struct::get, g_cx) == 5);
    VX_STATIC_CHECK(vx::invoke(&cx_struct::v, g_cx) == 5);

    constexpr int r = vx::invoke(cx_add, 20, 22);
    VX_CHECK(r == 42);
}

VX_TEST_CASE(test_invoke_sfinae)
{
    VX_STATIC_CHECK((can_invoke<int (&)(int, int), int, int>::value));
    VX_STATIC_CHECK((can_invoke<decltype(&base::get), base&>::value));
    VX_STATIC_CHECK((can_invoke<decltype(&base::value), base&>::value));

    // wrong arity
    VX_STATIC_CHECK((!can_invoke<int (&)(int, int), int>::value));
    VX_STATIC_CHECK((!can_invoke<int (&)(int, int), int, int, int>::value));

    // wrong argument type
    VX_STATIC_CHECK((!can_invoke<int (&)(int), base>::value));

    // not callable
    VX_STATIC_CHECK((!can_invoke<int>::value));
    VX_STATIC_CHECK((!can_invoke<int, int>::value));

    // member pointer with unrelated object
    VX_STATIC_CHECK((!can_invoke<decltype(&base::get), int>::value));
    VX_STATIC_CHECK((!can_invoke<decltype(&base::get), qualifiers&>::value));

    // ref-qualified member function requires matching category
    VX_STATIC_CHECK((!can_invoke<decltype(&qualifiers::rref), qualifiers&>::value));
    VX_STATIC_CHECK((can_invoke<decltype(&qualifiers::rref), qualifiers>::value));
    VX_STATIC_CHECK((!can_invoke<decltype(&qualifiers::lref), qualifiers>::value));
}

//=============================================================================
// invoke_r
//=============================================================================

VX_TEST_CASE(test_invoke_r_same_type)
{
    VX_CHECK(vx::invoke_r<int>(free_add, 1, 2) == 3);
    VX_CHECK(vx::invoke_r<int>(adder{}, 3, 4) == 7);
    VX_CHECK(vx::invoke_r<int>(&base::get, base{}) == 10);
    VX_CHECK(vx::invoke_r<int>(&base::value, base{}) == 10);

    VX_STATIC_CHECK((std::is_same<decltype(vx::invoke_r<int>(free_add, 1, 2)), int>::value));
}

VX_TEST_CASE(test_invoke_r_conversions)
{
    VX_SECTION("widening");
    {
        auto r = vx::invoke_r<long long>(free_add, 1, 2);
        VX_STATIC_CHECK((std::is_same<decltype(r), long long>::value));
        VX_CHECK(r == 3);
    }

    VX_SECTION("int to double");
    {
        auto r = vx::invoke_r<double>(free_add, 1, 2);
        VX_STATIC_CHECK((std::is_same<decltype(r), double>::value));
        VX_CHECK(r == 3.0);
    }

    VX_SECTION("narrowing allowed by implicit conversion");
    {
        VX_WARNING_PUSH()
        VX_WARNING_DISABLE("-Wconversion", 4242 4244)

        auto r = vx::invoke_r<char>(free_add, 60, 5);

        VX_WARNING_POP()

        VX_STATIC_CHECK((std::is_same<decltype(r), char>::value));
        VX_CHECK(r == static_cast<char>(65));
    }

    VX_SECTION("to class type via converting constructor");
    {
        wrapper w = vx::invoke_r<wrapper>(free_add, 1, 2);
        VX_CHECK(w.v == 3);
    }

    VX_SECTION("data member");
    {
        base b;
        VX_CHECK(vx::invoke_r<long>(&base::value, b) == 10L);
    }
}

VX_TEST_CASE(test_invoke_r_void)
{
    VX_SECTION("discards a non-void result but still calls the function");
    {
        counter c;
        vx::invoke_r<void>(c);
        vx::invoke_r<void>(c);
        VX_CHECK(c.n == 2);
        VX_STATIC_CHECK((std::is_same<decltype(vx::invoke_r<void>(c)), void>::value));
    }

    VX_SECTION("void function to void");
    {
        g_void_calls = 0;
        vx::invoke_r<void>(free_void);
        VX_CHECK(g_void_calls == 1);
        VX_STATIC_CHECK((std::is_same<decltype(vx::invoke_r<void>(free_void)), void>::value));
    }

    VX_SECTION("discarding a move-only result");
    {
        std::unique_ptr<int> p(new int(1));
        vx::invoke_r<void>(take_and_return, std::move(p));
    }
}

VX_TEST_CASE(test_invoke_r_references)
{
    int x = 4;

    VX_SECTION("int& -> int&");
    {
        int& r = vx::invoke_r<int&>(free_ref, x);
        VX_CHECK(&r == &x);
        VX_STATIC_CHECK((std::is_same<decltype(vx::invoke_r<int&>(free_ref, x)), int&>::value));
    }

    VX_SECTION("int& -> const int&");
    {
        const int& r = vx::invoke_r<const int&>(free_ref, x);
        VX_CHECK(&r == &x);
    }

    VX_SECTION("returns a copy when Ret is a value type");
    {
        int r = vx::invoke_r<int>(free_ref, x);
        VX_CHECK(r == 4);
        r = 100;
        VX_CHECK(x == 4);
    }
}

VX_TEST_CASE(test_invoke_r_move_only)
{
    std::unique_ptr<int> p(new int(5));
    int* raw = p.get();
    std::unique_ptr<int> r = vx::invoke_r<std::unique_ptr<int>>(take_and_return, std::move(p));
    VX_CHECK(r.get() == raw);
}

VX_TEST_CASE(test_invoke_r_forwarding)
{
    VX_SECTION("callable category");
    {
        callable_qualifiers c;
        const callable_qualifiers cc{};
        VX_CHECK(vx::invoke_r<int>(c) == 1);
        VX_CHECK(vx::invoke_r<int>(std::move(c)) == 2);
        VX_CHECK(vx::invoke_r<int>(cc) == 3);
        VX_CHECK(vx::invoke_r<int>(std::move(cc)) == 4);
    }

    VX_SECTION("argument category");
    {
        arg_categorizer f;
        int x = 0;
        const int cx = 0;
        VX_CHECK(vx::invoke_r<int>(f, x) == 1);
        VX_CHECK(vx::invoke_r<int>(f, cx) == 2);
        VX_CHECK(vx::invoke_r<int>(f, std::move(x)) == 3);
        VX_CHECK(vx::invoke_r<int>(f, std::move(cx)) == 4);
    }
}

VX_TEST_CASE(test_invoke_r_noexcept)
{
    // Noexcept callable + noexcept conversion.
    VX_STATIC_CHECK(noexcept(vx::invoke_r<int>(free_noexcept_int)));
    VX_STATIC_CHECK(noexcept(vx::invoke_r<long>(free_noexcept_int)));
    VX_STATIC_CHECK(noexcept(vx::invoke_r<void>(free_noexcept_int)));
    VX_STATIC_CHECK(noexcept(vx::invoke_r<void>(free_noexcept)));

    // Throwing callable.
    VX_STATIC_CHECK(!noexcept(vx::invoke_r<int>(free_may_throw_int)));
    VX_STATIC_CHECK(!noexcept(vx::invoke_r<void>(free_may_throw)));

    // Noexcept callable but throwing conversion.
    VX_STATIC_CHECK(!noexcept(vx::invoke_r<throwing_wrapper>(free_noexcept_int)));
}

VX_TEST_CASE(test_invoke_r_constexpr)
{
    VX_STATIC_CHECK(vx::invoke_r<int>(cx_add, 1, 2) == 3);
    VX_STATIC_CHECK(vx::invoke_r<long>(cx_add, 1, 2) == 3L);
    VX_STATIC_CHECK(vx::invoke_r<int>(&cx_struct::get, g_cx) == 5);

    constexpr long r = vx::invoke_r<long>(cx_add, 20, 22);
    VX_CHECK(r == 42L);
}

VX_TEST_CASE(test_invoke_r_sfinae)
{
    // viable
    VX_STATIC_CHECK((can_invoke_r<int, int (&)(int, int), int, int>::value));
    VX_STATIC_CHECK((can_invoke_r<long, int (&)(int, int), int, int>::value));
    VX_STATIC_CHECK((can_invoke_r<void, int (&)(int, int), int, int>::value));
    VX_STATIC_CHECK((can_invoke_r<void, void (&)()>::value));
    VX_STATIC_CHECK((can_invoke_r<wrapper, int (&)(int, int), int, int>::value));
    VX_STATIC_CHECK((can_invoke_r<const int&, int& (&)(int&), int&>::value));

    // result not convertible to Ret
    VX_STATIC_CHECK((!can_invoke_r<int*, int (&)(int, int), int, int>::value));
    VX_STATIC_CHECK((!can_invoke_r<base, int (&)(int, int), int, int>::value));
    VX_STATIC_CHECK((!can_invoke_r<int, void (&)()>::value));

    // not invocable at all
    VX_STATIC_CHECK((!can_invoke_r<int, int (&)(int, int), int>::value));
    VX_STATIC_CHECK((!can_invoke_r<int, int>::value));
    VX_STATIC_CHECK((!can_invoke_r<void, int>::value));

    // binding a reference to a temporary is not allowed
    VX_STATIC_CHECK((!can_invoke_r<int&, int (&)(int, int), int, int>::value));
}

int main(int argc, char** argv)
{
    return VX_RUN_TESTS(argc, argv);
}
