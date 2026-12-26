#include <cstddef>
#include <functional>
#include <type_traits>
#include <utility>

#include "vertex/core/functional/reference.hpp"
#include "vertex_test/test.hpp"

namespace {

//=============================================================================
// helpers
//=============================================================================

struct incomplete;

// operator& is hijacked; the wrapper must store the real address.
struct evil
{
    int value = 0;

    evil* operator&()
    {
        return nullptr;
    }

    const evil* operator&() const
    {
        return nullptr;
    }
};

struct base
{
    int value = 10;

    int get() const
    {
        return value;
    }

    int add(int n)
    {
        value += n;
        return value;
    }
};

struct derived : base
{};

int free_negate(int x)
{
    return -x;
}

int free_add(int a, int b)
{
    return a + b;
}

void take_ref(int& x)
{
    x = 99;
}

int read_value(int x)
{
    return x;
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

struct ref_functor
{
    int& operator()(int& x) const
    {
        return x;
    }
};

struct noexcept_functor
{
    int operator()() const noexcept
    {
        return 1;
    }
};

struct throwing_functor
{
    int operator()() const
    {
        return 1;
    }
};

// Distinguishes how arguments reach the wrapped callable.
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
};

//=============================================================================
// SFINAE detection
//=============================================================================

template <typename...>
struct make_void
{
    using type = void;
};

template <typename T, typename = void>
struct can_ref : std::false_type
{};

template <typename T>
struct can_ref<T, typename make_void<decltype(vx::ref(std::declval<T>()))>::type> : std::true_type
{};

template <typename T, typename = void>
struct can_cref : std::false_type
{};

template <typename T>
struct can_cref<T, typename make_void<decltype(vx::cref(std::declval<T>()))>::type> : std::true_type
{};

template <typename Void, typename Wrapper, typename... Args>
struct can_call_impl : std::false_type
{};

template <typename Wrapper, typename... Args>
struct can_call_impl<typename make_void<decltype(std::declval<Wrapper>()(std::declval<Args>()...))>::type, Wrapper, Args...> : std::true_type
{};

template <typename Wrapper, typename... Args>
using can_call = can_call_impl<void, Wrapper, Args...>;

} // namespace

//=============================================================================
// construction / binding
//=============================================================================

VX_TEST_CASE(test_reference_wrapper_construct_and_get)
{
    VX_SECTION("int");
    {
        int x = 5;
        vx::reference_wrapper<int> rw(x);
        VX_CHECK(&rw.get() == &x);
        VX_CHECK(rw.get() == 5);
    }

    VX_SECTION("const int");
    {
        const int x = 7;
        vx::reference_wrapper<const int> rw(x);
        VX_CHECK(&rw.get() == &x);
    }

    VX_SECTION("non-const binds to const wrapper");
    {
        int x = 3;
        vx::reference_wrapper<const int> rw(x);
        VX_CHECK(&rw.get() == &x);
        x = 4;
        VX_CHECK(rw.get() == 4);
    }

    VX_SECTION("derived binds to base wrapper");
    {
        derived d;
        vx::reference_wrapper<base> rw(d);
        VX_CHECK(&rw.get() == static_cast<base*>(&d));
    }

    VX_SECTION("function type");
    {
        vx::reference_wrapper<int(int)> rw(free_negate);
        VX_CHECK(&rw.get() == &free_negate);
        VX_CHECK(rw(3) == -3);
    }
}

VX_TEST_CASE(test_reference_wrapper_type_alias_and_layout)
{
    VX_STATIC_CHECK((std::is_same<vx::reference_wrapper<int>::type, int>::value));
    VX_STATIC_CHECK((std::is_same<vx::reference_wrapper<const int>::type, const int>::value));

    VX_STATIC_CHECK((std::is_same<decltype(std::declval<vx::reference_wrapper<int>>().get()), int&>::value));
    VX_STATIC_CHECK(
        (std::is_same<decltype(std::declval<vx::reference_wrapper<const int>>().get()), const int&>::value));

    VX_STATIC_CHECK(sizeof(vx::reference_wrapper<int>) == sizeof(void*));
}

VX_TEST_CASE(test_reference_wrapper_incomplete_type)
{
    // Instantiating the class with an incomplete T must be fine.
    VX_STATIC_CHECK(sizeof(vx::reference_wrapper<incomplete>) == sizeof(void*));
    VX_STATIC_CHECK((std::is_same<vx::reference_wrapper<incomplete>::type, incomplete>::value));
}

VX_TEST_CASE(test_reference_wrapper_uses_addressof)
{
    VX_SECTION("non-const");
    {
        evil e;
        VX_CHECK(&e == nullptr); // sanity
        vx::reference_wrapper<evil> rw(e);
        VX_CHECK(static_cast<void*>(&rw.get().value) == static_cast<void*>(&e.value));
        VX_CHECK(rw.get().value == 0);
        rw.get().value = 5;
        VX_CHECK(e.value == 5);
    }

    VX_SECTION("const");
    {
        const evil e{};
        VX_CHECK(&e == nullptr);
        vx::reference_wrapper<const evil> rw(e);
        VX_CHECK(static_cast<const void*>(&rw.get().value) == static_cast<const void*>(&e.value));
    }
}

VX_TEST_CASE(test_reference_wrapper_rejects_temporaries)
{
    // lvalues
    VX_STATIC_CHECK((std::is_constructible<vx::reference_wrapper<int>, int&>::value));
    VX_STATIC_CHECK((std::is_constructible<vx::reference_wrapper<const int>, int&>::value));
    VX_STATIC_CHECK((std::is_constructible<vx::reference_wrapper<const int>, const int&>::value));

    // rvalues
    VX_STATIC_CHECK((!std::is_constructible<vx::reference_wrapper<int>, int>::value));
    VX_STATIC_CHECK((!std::is_constructible<vx::reference_wrapper<int>, int&&>::value));
    VX_STATIC_CHECK((!std::is_constructible<vx::reference_wrapper<const int>, int>::value));
    VX_STATIC_CHECK((!std::is_constructible<vx::reference_wrapper<const int>, int&&>::value));
    VX_STATIC_CHECK((!std::is_constructible<vx::reference_wrapper<const int>, const int>::value));
    VX_STATIC_CHECK((!std::is_constructible<vx::reference_wrapper<const int>, const int&&>::value));

    // const lvalue cannot bind to a non-const wrapper
    VX_STATIC_CHECK((!std::is_constructible<vx::reference_wrapper<int>, const int&>::value));
}

//=============================================================================
// copy / assign / conversion
//=============================================================================

VX_TEST_CASE(test_reference_wrapper_copy_and_rebind)
{
    int a = 1;
    int b = 2;

    vx::reference_wrapper<int> ra(a);
    vx::reference_wrapper<int> rb(b);

    VX_SECTION("copy construct refers to the same object");
    {
        vx::reference_wrapper<int> copy(ra);
        VX_CHECK(&copy.get() == &a);
    }

    VX_SECTION("assignment rebinds, does not assign through");
    {
        ra = rb;
        VX_CHECK(&ra.get() == &b);
        VX_CHECK(a == 1);
        VX_CHECK(b == 2);
    }

    VX_SECTION("self assignment");
    {
        vx::reference_wrapper<int>& alias = ra;
        ra = alias;
        VX_CHECK(&ra.get() == &b);
    }

    VX_SECTION("traits");
    {
        using rw = vx::reference_wrapper<int>;
        VX_STATIC_CHECK(std::is_copy_constructible<rw>::value);
        VX_STATIC_CHECK(std::is_copy_assignable<rw>::value);
        VX_STATIC_CHECK(std::is_nothrow_copy_constructible<rw>::value);
        VX_STATIC_CHECK(std::is_nothrow_copy_assignable<rw>::value);
        VX_STATIC_CHECK((std::is_nothrow_constructible<rw, int&>::value));
        VX_STATIC_CHECK(!std::is_default_constructible<rw>::value);
    }
}

VX_TEST_CASE(test_reference_wrapper_const_is_shallow)
{
    int x = 1;
    const vx::reference_wrapper<int> rw(x);

    rw.get() = 42; // constness of the wrapper does not propagate to the referent
    VX_CHECK(x == 42);

    int& r = rw;
    r = 43;
    VX_CHECK(x == 43);
}

VX_TEST_CASE(test_reference_wrapper_implicit_conversion)
{
    int x = 5;
    vx::reference_wrapper<int> rw(x);

    VX_SECTION("to T&");
    {
        int& r = rw;
        VX_CHECK(&r == &x);
    }

    VX_SECTION("to value");
    {
        int v = rw;
        VX_CHECK(v == 5);
    }

    VX_SECTION("to function parameter");
    {
        take_ref(rw);
        VX_CHECK(x == 99);
        VX_CHECK(read_value(rw) == 99);
    }

    VX_SECTION("const wrapper of const int");
    {
        const int c = 8;
        vx::reference_wrapper<const int> crw(c);
        const int& r = crw;
        VX_CHECK(&r == &c);
    }

    VX_SECTION("conversion is implicit and noexcept");
    {
        VX_STATIC_CHECK((std::is_convertible<vx::reference_wrapper<int>, int&>::value));
        VX_STATIC_CHECK((std::is_convertible<vx::reference_wrapper<const int>, const int&>::value));
        VX_STATIC_CHECK(noexcept(static_cast<int&>(rw)));
        VX_STATIC_CHECK(noexcept(rw.get()));
    }
}

VX_TEST_CASE(test_reference_wrapper_in_array)
{
    int a = 1;
    int b = 2;
    int c = 3;

    vx::reference_wrapper<int> arr[] = { vx::ref(a), vx::ref(b), vx::ref(c) };

    for (auto& w : arr)
    {
        w.get() *= 2;
    }

    VX_CHECK(a == 2);
    VX_CHECK(b == 4);
    VX_CHECK(c == 6);
}

//=============================================================================
// operator()
//=============================================================================

VX_TEST_CASE(test_reference_wrapper_call)
{
    VX_SECTION("function");
    {
        vx::reference_wrapper<int(int, int)> rw(free_add);
        VX_CHECK(rw(1, 2) == 3);
    }

    VX_SECTION("const functor");
    {
        adder a;
        vx::reference_wrapper<adder> rw(a);
        VX_CHECK(rw(2, 3) == 5);
    }

    VX_SECTION("stateful functor is called on the original object");
    {
        counter c;
        vx::reference_wrapper<counter> rw(c);
        VX_CHECK(rw() == 1);
        VX_CHECK(rw() == 2);
        VX_CHECK(c.n == 2);
    }

    VX_SECTION("callable through a const wrapper");
    {
        counter c;
        const vx::reference_wrapper<counter> rw(c);
        VX_CHECK(rw() == 1);
        VX_CHECK(c.n == 1);
    }

    VX_SECTION("lambda");
    {
        int offset = 10;
        auto l = [&offset](int x)
        { return x + offset; };
        vx::reference_wrapper<decltype(l)> rw(l);
        VX_CHECK(rw(5) == 15);
        offset = 20;
        VX_CHECK(rw(5) == 25);
    }

    VX_SECTION("pointer to member function is invoked on its first argument");
    {
        int (base::*mp)() const = &base::get;
        vx::reference_wrapper<decltype(mp)> rw(mp);
        base b;
        VX_CHECK(rw(b) == 10);
        VX_CHECK(rw(&b) == 10);
    }

    VX_SECTION("pointer to data member");
    {
        int base::* mp = &base::value;
        vx::reference_wrapper<decltype(mp)> rw(mp);
        base b;
        VX_CHECK(rw(b) == 10);
        rw(b) = 3;
        VX_CHECK(b.value == 3);
    }

    VX_SECTION("wrapped std::function");
    {
        std::function<int(int)> f = free_negate;
        vx::reference_wrapper<std::function<int(int)>> rw(f);
        VX_CHECK(rw(4) == -4);
    }
}

VX_TEST_CASE(test_reference_wrapper_call_forwarding)
{
    arg_categorizer f;
    vx::reference_wrapper<arg_categorizer> rw(f);

    int x = 0;
    const int cx = 0;

    VX_CHECK(rw(x) == 1);
    VX_CHECK(rw(cx) == 2);
    VX_CHECK(rw(std::move(x)) == 3);
    VX_CHECK(rw(5) == 3);
}

VX_TEST_CASE(test_reference_wrapper_call_return_types)
{
    VX_STATIC_CHECK(
        (std::is_same<decltype(std::declval<vx::reference_wrapper<adder>>()(1, 2)), int>::value));
    VX_STATIC_CHECK(
        (std::is_same<decltype(std::declval<vx::reference_wrapper<ref_functor>>()(std::declval<int&>())), int&>::value));

    ref_functor rf;
    vx::reference_wrapper<ref_functor> rw(rf);
    int x = 1;
    int& r = rw(x);
    VX_CHECK(&r == &x);
}

VX_TEST_CASE(test_reference_wrapper_call_noexcept)
{
    VX_STATIC_CHECK(noexcept(std::declval<vx::reference_wrapper<noexcept_functor>>()()));
    VX_STATIC_CHECK(!noexcept(std::declval<vx::reference_wrapper<throwing_functor>>()()));
    VX_STATIC_CHECK(!noexcept(std::declval<vx::reference_wrapper<adder>>()(1, 2)));
}

VX_TEST_CASE(test_reference_wrapper_call_sfinae)
{
    using adder_rw = vx::reference_wrapper<adder>;
    using int_rw = vx::reference_wrapper<int>;

    VX_STATIC_CHECK((can_call<adder_rw, int, int>::value));
    VX_STATIC_CHECK((can_call<adder_rw&, int, int>::value));
    VX_STATIC_CHECK((can_call<const adder_rw&, int, int>::value));

    // wrong arity / types
    VX_STATIC_CHECK((!can_call<adder_rw>::value));
    VX_STATIC_CHECK((!can_call<adder_rw, int>::value));
    VX_STATIC_CHECK((!can_call<adder_rw, int, int, int>::value));
    VX_STATIC_CHECK((!can_call<adder_rw, base, base>::value));

    // wrapped type is not callable
    VX_STATIC_CHECK((!can_call<int_rw>::value));
    VX_STATIC_CHECK((!can_call<int_rw, int>::value));
}

//=============================================================================
// ref / cref
//=============================================================================

VX_TEST_CASE(test_ref)
{
    VX_SECTION("non-const lvalue");
    {
        int x = 1;
        auto r = vx::ref(x);
        VX_STATIC_CHECK((std::is_same<decltype(r), vx::reference_wrapper<int>>::value));
        VX_CHECK(&r.get() == &x);
    }

    VX_SECTION("const lvalue");
    {
        const int x = 1;
        auto r = vx::ref(x);
        VX_STATIC_CHECK((std::is_same<decltype(r), vx::reference_wrapper<const int>>::value));
        VX_CHECK(&r.get() == &x);
    }

    VX_SECTION("function");
    {
        auto r = vx::ref(free_negate);
        VX_STATIC_CHECK((std::is_same<decltype(r), vx::reference_wrapper<int(int)>>::value));
        VX_CHECK(r(2) == -2);
    }

    VX_SECTION("evil operator&");
    {
        evil e;
        auto r = vx::ref(e);
        VX_CHECK(static_cast<void*>(&r.get().value) == static_cast<void*>(&e.value));
    }

    VX_SECTION("noexcept");
    {
        int x = 0;
        VX_STATIC_CHECK(noexcept(vx::ref(x)));
    }
}

VX_TEST_CASE(test_ref_does_not_nest)
{
    int x = 1;

    VX_SECTION("lvalue wrapper");
    {
        auto r1 = vx::ref(x);
        auto r2 = vx::ref(r1);
        VX_STATIC_CHECK((std::is_same<decltype(r2), vx::reference_wrapper<int>>::value));
        VX_CHECK(&r2.get() == &x);
    }

    VX_SECTION("const lvalue wrapper");
    {
        const auto r1 = vx::ref(x);
        auto r2 = vx::ref(r1);
        VX_STATIC_CHECK((std::is_same<decltype(r2), vx::reference_wrapper<int>>::value));
        VX_CHECK(&r2.get() == &x);
    }

    VX_SECTION("rvalue wrapper");
    {
        auto r = vx::ref(vx::ref(x));
        VX_STATIC_CHECK((std::is_same<decltype(r), vx::reference_wrapper<int>>::value));
        VX_CHECK(&r.get() == &x);
    }

    VX_SECTION("wrapper of const");
    {
        auto r1 = vx::cref(x);
        auto r2 = vx::ref(r1);
        VX_STATIC_CHECK((std::is_same<decltype(r2), vx::reference_wrapper<const int>>::value));
        VX_CHECK(&r2.get() == &x);
    }
}

VX_TEST_CASE(test_ref_rejects_rvalues)
{
    VX_STATIC_CHECK((can_ref<int&>::value));
    VX_STATIC_CHECK((can_ref<const int&>::value));

    VX_STATIC_CHECK((!can_ref<int>::value));
    VX_STATIC_CHECK((!can_ref<int&&>::value));
    VX_STATIC_CHECK((!can_ref<const int>::value));
    VX_STATIC_CHECK((!can_ref<const int&&>::value));
    VX_STATIC_CHECK((!can_ref<base>::value));
}

VX_TEST_CASE(test_cref)
{
    VX_SECTION("non-const lvalue");
    {
        int x = 1;
        auto r = vx::cref(x);
        VX_STATIC_CHECK((std::is_same<decltype(r), vx::reference_wrapper<const int>>::value));
        VX_CHECK(&r.get() == &x);
        x = 2;
        VX_CHECK(r.get() == 2);
    }

    VX_SECTION("const lvalue");
    {
        const int x = 1;
        auto r = vx::cref(x);
        VX_STATIC_CHECK((std::is_same<decltype(r), vx::reference_wrapper<const int>>::value));
        VX_CHECK(&r.get() == &x);
    }

    VX_SECTION("evil operator&");
    {
        evil e;
        auto r = vx::cref(e);
        VX_CHECK(static_cast<const void*>(&r.get().value) == static_cast<const void*>(&e.value));
    }

    VX_SECTION("noexcept");
    {
        int x = 0;
        VX_STATIC_CHECK(noexcept(vx::cref(x)));
    }
}

VX_TEST_CASE(test_cref_from_wrapper)
{
    int x = 1;

    VX_SECTION("from reference_wrapper<T>");
    {
        auto rw = vx::ref(x);
        auto r = vx::cref(rw);
        VX_STATIC_CHECK((std::is_same<decltype(r), vx::reference_wrapper<const int>>::value));
        VX_CHECK(&r.get() == &x);
    }

    VX_SECTION("from rvalue reference_wrapper<T>");
    {
        auto r = vx::cref(vx::ref(x));
        VX_STATIC_CHECK((std::is_same<decltype(r), vx::reference_wrapper<const int>>::value));
        VX_CHECK(&r.get() == &x);
    }

    VX_SECTION("from reference_wrapper<const T> stays const, does not nest");
    {
        auto r1 = vx::cref(x);
        auto r2 = vx::cref(r1);
        VX_STATIC_CHECK((std::is_same<decltype(r2), vx::reference_wrapper<const int>>::value));
        VX_CHECK(&r2.get() == &x);
    }
}

VX_TEST_CASE(test_cref_rejects_rvalues)
{
    VX_STATIC_CHECK((can_cref<int&>::value));
    VX_STATIC_CHECK((can_cref<const int&>::value));

    VX_STATIC_CHECK((!can_cref<int>::value));
    VX_STATIC_CHECK((!can_cref<int&&>::value));
    VX_STATIC_CHECK((!can_cref<const int>::value));
    VX_STATIC_CHECK((!can_cref<const int&&>::value));
    VX_STATIC_CHECK((!can_cref<base>::value));
}

//=============================================================================
// traits
//=============================================================================

VX_TEST_CASE(test_is_reference_wrapper)
{
    namespace t = vx::traits;

    VX_STATIC_CHECK((t::is_reference_wrapper<vx::reference_wrapper<int>>::value));
    VX_STATIC_CHECK((t::is_reference_wrapper<vx::reference_wrapper<const int>>::value));
    VX_STATIC_CHECK((t::is_reference_wrapper<vx::reference_wrapper<base>>::value));
    VX_STATIC_CHECK((t::is_reference_wrapper<vx::reference_wrapper<int(int)>>::value));
    VX_STATIC_CHECK((t::is_reference_wrapper<vx::reference_wrapper<incomplete>>::value));

    VX_STATIC_CHECK((!t::is_reference_wrapper<int>::value));
    VX_STATIC_CHECK((!t::is_reference_wrapper<int&>::value));
    VX_STATIC_CHECK((!t::is_reference_wrapper<base>::value));
    VX_STATIC_CHECK((!t::is_reference_wrapper<std::reference_wrapper<int>>::value));

    // No cv/ref stripping: callers are expected to decay first.
    VX_STATIC_CHECK((!t::is_reference_wrapper<vx::reference_wrapper<int>&>::value));
    VX_STATIC_CHECK((!t::is_reference_wrapper<const vx::reference_wrapper<int>>::value));
}

VX_TEST_CASE(test_unwrap_reference)
{
    namespace t = vx::traits;

    VX_STATIC_CHECK((std::is_same<t::unwrap_reference<vx::reference_wrapper<int>>::type, int&>::value));
    VX_STATIC_CHECK((std::is_same<t::unwrap_reference<vx::reference_wrapper<const int>>::type, const int&>::value));
    VX_STATIC_CHECK((std::is_same<t::unwrap_reference<vx::reference_wrapper<base>>::type, base&>::value));

    VX_STATIC_CHECK((std::is_same<t::unwrap_reference<int>::type, int>::value));
    VX_STATIC_CHECK((std::is_same<t::unwrap_reference<int&>::type, int&>::value));
    VX_STATIC_CHECK((std::is_same<t::unwrap_reference<const int>::type, const int>::value));

    // no cv/ref stripping before matching
    VX_STATIC_CHECK(
        (std::is_same<t::unwrap_reference<vx::reference_wrapper<int>&>::type, vx::reference_wrapper<int>&>::value));
    VX_STATIC_CHECK((std::is_same<t::unwrap_reference<const vx::reference_wrapper<int>>::type,
        const vx::reference_wrapper<int>>::value));

    // alias
    VX_STATIC_CHECK((std::is_same<t::unwrap_reference_t<vx::reference_wrapper<int>>, int&>::value));
    VX_STATIC_CHECK((std::is_same<t::unwrap_reference_t<int>, int>::value));
}

VX_TEST_CASE(test_unwrap_ref_decay)
{
    namespace t = vx::traits;

    // wrappers (any cv/ref) -> T&
    VX_STATIC_CHECK((std::is_same<t::unwrap_ref_decay_t<vx::reference_wrapper<int>>, int&>::value));
    VX_STATIC_CHECK((std::is_same<t::unwrap_ref_decay_t<vx::reference_wrapper<int>&>, int&>::value));
    VX_STATIC_CHECK((std::is_same<t::unwrap_ref_decay_t<const vx::reference_wrapper<int>&>, int&>::value));
    VX_STATIC_CHECK((std::is_same<t::unwrap_ref_decay_t<vx::reference_wrapper<int>&&>, int&>::value));
    VX_STATIC_CHECK((std::is_same<t::unwrap_ref_decay_t<vx::reference_wrapper<const int>>, const int&>::value));

    // everything else decays
    VX_STATIC_CHECK((std::is_same<t::unwrap_ref_decay_t<int>, int>::value));
    VX_STATIC_CHECK((std::is_same<t::unwrap_ref_decay_t<int&>, int>::value));
    VX_STATIC_CHECK((std::is_same<t::unwrap_ref_decay_t<const int&>, int>::value));
    VX_STATIC_CHECK((std::is_same<t::unwrap_ref_decay_t<int[3]>, int*>::value));
    VX_STATIC_CHECK((std::is_same<t::unwrap_ref_decay_t<int(int)>, int (*)(int)>::value));
    VX_STATIC_CHECK((std::is_same<t::unwrap_ref_decay_t<std::reference_wrapper<int>>, std::reference_wrapper<int>>::value));
}

int main(int argc, char** argv)
{
    return VX_RUN_TESTS(argc, argv);
}
