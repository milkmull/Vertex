#include <cstddef>
#include <cstdint>
#include <cstring>
#include <type_traits>
#include <utility>

#include "vertex/base/error/error_code.hpp"
#include "vertex/base/error/error_result.hpp"
#include "vertex/base/error/expected.hpp"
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

// Objects alive = everything constructed minus everything destroyed.
// Only meaningful after reset() and once every tracked object has gone out of scope.
int live()
{
    return g_counts.ctor + g_counts.copy + g_counts.move - g_counts.dtor;
}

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

// can be moved with memcpy, but not copied
struct trivial_move_only
{
    int value;
    explicit trivial_move_only(const int v) : value(v)
    {}
    trivial_move_only(trivial_move_only&&) = default;
    trivial_move_only& operator=(trivial_move_only&&) = default;
};

// trivially copyable, but can't be assigned. expected assigns by constructing, so it can
struct const_member
{
    const int value;
};

struct bytes65
{
    char c[65];
};

struct empty
{};

struct two_ints
{
    int a;
    int b;
    two_ints(const int a_, const int b_) : a(a_), b(b_)
    {}
};

using ok_t = expected<int, short>; // trivial value and error
using same_t = expected<int, int>; // T == E
using val_tracked = expected<tracked, int>;
using err_tracked = expected<int, tracked>;
using both_tracked = expected<tracked, tracked>;
using ref_t = expected<int&, short>;
using mo_t = expected<move_only, int>;

//=========================================================================
// compile-time checks
//=========================================================================

// is_unexpected
VX_STATIC_CHECK((detail::is_unexpected<vx::unexpected<int>>::value));
VX_STATIC_CHECK((!detail::is_unexpected<int>::value));
VX_STATIC_CHECK((!detail::is_unexpected<const vx::unexpected<int>>::value)); // exact match only

// make_unexpected decays
VX_STATIC_CHECK((std::is_same<decltype(make_unexpected(3)), vx::unexpected<int>>::value));
VX_STATIC_CHECK((std::is_same<decltype(make_unexpected(std::declval<int&>())), vx::unexpected<int>>::value));
VX_STATIC_CHECK((std::is_same<decltype(make_unexpected(std::declval<const int&>())), vx::unexpected<int>>::value));

// storage_traits: what is stored
VX_STATIC_CHECK((std::is_same<detail::storage_traits<int>::stored_type, int>::value));
VX_STATIC_CHECK((std::is_same<detail::storage_traits<tracked>::stored_type, tracked>::value));
VX_STATIC_CHECK((std::is_same<detail::storage_traits<int&>::stored_type, int*>::value));
VX_STATIC_CHECK((std::is_same<detail::storage_traits<const int&>::stored_type, const int*>::value));

// expected_storage: trivially copyable if both stored types are, a variant of them if not
VX_STATIC_CHECK((std::is_same<detail::expected_storage<int, short>::type, detail::trivial_expected_storage<int, short>>::value));
VX_STATIC_CHECK((std::is_same<detail::expected_storage<int&, short>::type, detail::trivial_expected_storage<int*, short>>::value));
VX_STATIC_CHECK((std::is_same<detail::expected_storage<tracked, short>::type, mem::variant_storage<tracked, short>>::value));
VX_STATIC_CHECK((std::is_same<detail::expected_storage<int&, tracked>::type, mem::variant_storage<int*, tracked>>::value));

// is_trivial selects the destructor strategy
VX_STATIC_CHECK((detail::expected_storage_traits<int, short>::is_trivial));
VX_STATIC_CHECK((detail::expected_storage_traits<int&, short>::is_trivial));
VX_STATIC_CHECK((!detail::expected_storage_traits<tracked, int>::is_trivial));
VX_STATIC_CHECK((!detail::expected_storage_traits<int, tracked>::is_trivial));

// destructor triviality propagates all the way to expected
VX_STATIC_CHECK((std::is_trivially_destructible<ok_t>::value));
VX_STATIC_CHECK((std::is_trivially_destructible<same_t>::value));
VX_STATIC_CHECK((std::is_trivially_destructible<ref_t>::value));
VX_STATIC_CHECK((!std::is_trivially_destructible<val_tracked>::value));
VX_STATIC_CHECK((!std::is_trivially_destructible<err_tracked>::value));
VX_STATIC_CHECK((!std::is_trivially_destructible<both_tracked>::value));

// special members
VX_STATIC_CHECK((!std::is_default_constructible<ok_t>::value));
VX_STATIC_CHECK((std::is_nothrow_copy_constructible<ok_t>::value));
VX_STATIC_CHECK((std::is_nothrow_move_constructible<ok_t>::value));
VX_STATIC_CHECK((std::is_nothrow_copy_assignable<ok_t>::value));
VX_STATIC_CHECK((std::is_nothrow_move_assignable<ok_t>::value));

// implicit construction from a value or an unexpected, never from a bare error
VX_STATIC_CHECK((std::is_convertible<int, ok_t>::value));
VX_STATIC_CHECK((std::is_convertible<vx::unexpected<short>, ok_t>::value));
VX_STATIC_CHECK((std::is_convertible<const vx::unexpected<short>&, ok_t>::value));
VX_STATIC_CHECK((!std::is_constructible<ok_t, const char*>::value));       // not constructible into int
VX_STATIC_CHECK((!std::is_constructible<ok_t, vx::unexpected<char*>>::value)); // wrong error type

// the value constructor must not hijack copies or unexpected
VX_STATIC_CHECK((std::is_constructible<ok_t, ok_t&>::value));
VX_STATIC_CHECK((std::is_constructible<ok_t, const ok_t&>::value));

// reference T binds only to lvalues
VX_STATIC_CHECK((std::is_constructible<ref_t, int&>::value));
VX_STATIC_CHECK((!std::is_constructible<ref_t, int>::value));
VX_STATIC_CHECK((!std::is_constructible<ref_t, const int&>::value));

// bool conversion is explicit
VX_STATIC_CHECK((std::is_constructible<bool, ok_t>::value));
VX_STATIC_CHECK((!std::is_convertible<ok_t, bool>::value));
VX_STATIC_CHECK(noexcept(static_cast<bool>(std::declval<const ok_t&>())));
VX_STATIC_CHECK(noexcept(std::declval<const ok_t&>().has_value()));

// accessor return types
VX_STATIC_CHECK((std::is_same<decltype(std::declval<ok_t&>().value()), int&>::value));
VX_STATIC_CHECK((std::is_same<decltype(std::declval<const ok_t&>().value()), const int&>::value));
VX_STATIC_CHECK((std::is_same<decltype(std::declval<ok_t&&>().value()), int&&>::value));
VX_STATIC_CHECK((std::is_same<decltype(std::declval<ok_t&>().error()), short&>::value));
VX_STATIC_CHECK((std::is_same<decltype(std::declval<const ok_t&>().error()), const short&>::value));

VX_STATIC_CHECK((std::is_same<decltype(std::declval<ref_t&>().value()), int&>::value));
VX_STATIC_CHECK((std::is_same<decltype(std::declval<const ref_t&>().value()), int&>::value)); // constness is shallow
VX_STATIC_CHECK((std::is_same<decltype(std::declval<ref_t&&>().value()), int&>::value));

VX_STATIC_CHECK((std::is_same<decltype(std::declval<const ok_t&>().value_or(1)), int>::value));
VX_STATIC_CHECK((std::is_same<decltype(std::declval<const ok_t&>().error_or(1)), short>::value));

VX_STATIC_CHECK(noexcept(std::declval<ok_t&>().value()));
VX_STATIC_CHECK(noexcept(std::declval<const ok_t&>().value()));
VX_STATIC_CHECK(noexcept(std::declval<ok_t&&>().value()));
VX_STATIC_CHECK(noexcept(std::declval<ok_t&>().error()));
VX_STATIC_CHECK(noexcept(std::declval<const ok_t&>().error()));

//=========================================================================
// triviality
//=========================================================================

template <typename X>
struct all_trivial
{
    static constexpr bool value = std::is_trivially_copyable<X>::value &&
        std::is_trivially_copy_constructible<X>::value &&
        std::is_trivially_move_constructible<X>::value &&
        std::is_trivially_copy_assignable<X>::value &&
        std::is_trivially_move_assignable<X>::value &&
        std::is_trivially_destructible<X>::value;
};

// trivial contents, trivial expected
VX_STATIC_CHECK((all_trivial<ok_t>::value));
VX_STATIC_CHECK((all_trivial<same_t>::value));
VX_STATIC_CHECK((all_trivial<ref_t>::value));
VX_STATIC_CHECK((all_trivial<expected<int, int&>>::value));
VX_STATIC_CHECK((all_trivial<expected<two_ints, int>>::value));
VX_STATIC_CHECK((all_trivial<expected<void*, error>>::value));
VX_STATIC_CHECK((all_trivial<expected<size_t, error>>::value));
VX_STATIC_CHECK((all_trivial<expected<bytes65, error>>::value));
VX_STATIC_CHECK((all_trivial<expected<empty, empty>>::value));

// one non-trivial alternative is enough to lose it
VX_STATIC_CHECK((!std::is_trivially_copyable<val_tracked>::value));
VX_STATIC_CHECK((!std::is_trivially_copyable<err_tracked>::value));
VX_STATIC_CHECK((!std::is_trivially_copyable<both_tracked>::value));
VX_STATIC_CHECK((!std::is_trivially_copyable<mo_t>::value));

// the copy is gone if an alternative has none, and the move stays
VX_STATIC_CHECK((!std::is_copy_constructible<mo_t>::value));
VX_STATIC_CHECK((!std::is_copy_assignable<mo_t>::value));
VX_STATIC_CHECK((std::is_nothrow_move_constructible<mo_t>::value));
VX_STATIC_CHECK((std::is_nothrow_move_assignable<mo_t>::value));
VX_STATIC_CHECK((!std::is_copy_constructible<expected<int, move_only>>::value));

using tmo_t = expected<trivial_move_only, int>;
VX_STATIC_CHECK((!std::is_copy_constructible<tmo_t>::value));
VX_STATIC_CHECK((!std::is_copy_assignable<tmo_t>::value));
VX_STATIC_CHECK((std::is_trivially_move_constructible<tmo_t>::value));
VX_STATIC_CHECK((std::is_trivially_move_assignable<tmo_t>::value));
VX_STATIC_CHECK((std::is_trivially_copyable<tmo_t>::value));

// assignment only needs construction
using const_t = expected<const_member, int>;
VX_STATIC_CHECK((std::is_nothrow_copy_constructible<const_t>::value));
VX_STATIC_CHECK((std::is_nothrow_copy_assignable<const_t>::value));

//=========================================================================
// size: the larger alternative and a flag, nothing else
//=========================================================================

VX_WARNING_PUSH()
VX_WARNING_DISABLE_MSVC(4324) // padding added from explicit alignment

template <typename T, typename E>
struct smallest
{
    union
    {
        alignas(T) unsigned char t[sizeof(T)];
        alignas(E) unsigned char e[sizeof(E)];
    } storage;
    bool flag;
};

VX_WARNING_POP()

template <typename T, typename E>
struct is_smallest
{
    static constexpr bool value = sizeof(expected<T, E>) == sizeof(smallest<T, E>) &&
        alignof(expected<T, E>) == alignof(smallest<T, E>);
};

VX_STATIC_CHECK((is_smallest<char, char>::value));
VX_STATIC_CHECK((is_smallest<int, short>::value));
VX_STATIC_CHECK((is_smallest<char, int>::value));
VX_STATIC_CHECK((is_smallest<double, error>::value));
VX_STATIC_CHECK((is_smallest<void*, error>::value));
VX_STATIC_CHECK((is_smallest<bytes65, char>::value));
VX_STATIC_CHECK((is_smallest<bytes65, double>::value));
VX_STATIC_CHECK((is_smallest<empty, empty>::value));
VX_STATIC_CHECK((is_smallest<tracked, int>::value));
VX_STATIC_CHECK((is_smallest<move_only, char>::value)); // the base that removes the copy is free
VX_STATIC_CHECK((sizeof(expected<int&, error>) == sizeof(expected<int*, error>)));

VX_STATIC_CHECK((sizeof(expected<char, char>) == 2));
VX_STATIC_CHECK((sizeof(expected<bool, error>) == 8));
VX_STATIC_CHECK((sizeof(expected<int, error>) == 8));

} // namespace

//=========================================================================
// unexpected
//=========================================================================

VX_TEST_CASE(expected_unexpected)
{
    VX_SECTION("aggregate");
    {
        const vx::unexpected<int> u{ 5 };
        VX_CHECK(u.error == 5);
    }

    VX_SECTION("make_unexpected from rvalue, lvalue and const lvalue");
    {
        int x = 3;
        const int c = 4;

        VX_CHECK(make_unexpected(1).error == 1);
        VX_CHECK(make_unexpected(x).error == 3);
        VX_CHECK(make_unexpected(c).error == 4);
    }

    VX_SECTION("make_unexpected moves an rvalue");
    {
        g_counts.reset();
        {
            const vx::unexpected<tracked> u = make_unexpected(tracked(9));
            VX_CHECK(u.error.value == 9);
            VX_CHECK(g_counts.copy == 0);
        }
        VX_CHECK(live() == 0);
    }

    VX_SECTION("make_unexpected copies an lvalue");
    {
        g_counts.reset();
        {
            tracked t(2);
            const vx::unexpected<tracked> u = make_unexpected(t);
            VX_CHECK(g_counts.copy == 1);
            VX_CHECK(t.value == 2);
            VX_CHECK(u.error.value == 2);
        }
        VX_CHECK(live() == 0);
    }
}

//=========================================================================
// construction
//=========================================================================

VX_TEST_CASE(expected_construct_value)
{
    VX_SECTION("from a value");
    {
        const ok_t e(5);
        VX_CHECK(e.has_value());
        VX_CHECK(e);
        VX_CHECK(e.value() == 5);
    }

    VX_SECTION("implicit from a value");
    {
        const ok_t e = 7;
        VX_CHECK(e.has_value());
        VX_CHECK(e.value() == 7);
    }

    VX_SECTION("from a convertible type");
    {
        const expected<double, int> e(3); // int -> double
        VX_CHECK(e.has_value());
        VX_CHECK(e.value() == 3.0);
    }

    VX_SECTION("an error type convertible to T is taken as a value");
    {
        // short converts to int, so the value constructor wins. Wrap it in
        // unexpected to make an error.
        const ok_t e(static_cast<short>(3));
        VX_CHECK(e.has_value());
        VX_CHECK(e.value() == 3);
    }

    VX_SECTION("non-trivial, from a T rvalue");
    {
        g_counts.reset();
        {
            val_tracked e(tracked(5));
            VX_CHECK(e.has_value());
            VX_CHECK(e.value().value == 5);
            VX_CHECK(g_counts.copy == 0);
        }
        VX_CHECK(live() == 0);
    }

    VX_SECTION("non-trivial, from a T lvalue is copied");
    {
        tracked src(4);

        g_counts.reset();
        {
            val_tracked e(src);
            VX_CHECK(g_counts.copy == 1);
            VX_CHECK(g_counts.move == 0);
            VX_CHECK(e.value().value == 4);
            VX_CHECK(src.value == 4);
        }
        VX_CHECK(g_counts.dtor == 1);
    }

    VX_SECTION("constructed in place from arguments T is constructible from");
    {
        g_counts.reset();
        {
            val_tracked e(5); // int -> tracked(int), no temporary
            VX_CHECK(e.value().value == 5);
            VX_CHECK(g_counts.ctor == 1);
            VX_CHECK(g_counts.copy == 0);
            VX_CHECK(g_counts.move == 0);
        }
        VX_CHECK(g_counts.dtor == 1);
    }

    VX_SECTION("move-only value");
    {
        mo_t e(move_only(8));
        VX_CHECK(e.has_value());
        VX_CHECK(e.value().value == 8);
    }
}

VX_TEST_CASE(expected_construct_error)
{
    VX_SECTION("from unexpected rvalue");
    {
        const ok_t e(vx::unexpected<short>{ 4 });
        VX_CHECK(!e.has_value());
        VX_CHECK(!e);
        VX_CHECK(e.error() == 4);
    }

    VX_SECTION("from unexpected lvalue");
    {
        const vx::unexpected<short> u{ 6 };
        const ok_t e(u);
        VX_CHECK(!e.has_value());
        VX_CHECK(e.error() == 6);
        VX_CHECK(u.error == 6);
    }

    VX_SECTION("implicit from make_unexpected");
    {
        const ok_t e = make_unexpected(static_cast<short>(2));
        VX_CHECK(!e.has_value());
        VX_CHECK(e.error() == 2);
    }

    VX_SECTION("T == E: value and error stay distinct");
    {
        const same_t v(1);
        const same_t e(vx::unexpected<int>{ 2 });

        VX_CHECK(v.has_value());
        VX_CHECK(v.value() == 1);
        VX_CHECK(!e.has_value());
        VX_CHECK(e.error() == 2);
    }

    VX_SECTION("non-trivial error, from rvalue is moved");
    {
        g_counts.reset();
        {
            err_tracked e(make_unexpected(tracked(7)));
            VX_CHECK(!e.has_value());
            VX_CHECK(e.error().value == 7);
            VX_CHECK(g_counts.copy == 0);
        }
        VX_CHECK(live() == 0);
    }

    VX_SECTION("non-trivial error, from lvalue unexpected is copied");
    {
        const vx::unexpected<tracked> u{ tracked(3) };

        g_counts.reset();
        {
            err_tracked e(u);
            VX_CHECK(g_counts.copy == 1);
            VX_CHECK(e.error().value == 3);
            VX_CHECK(u.error.value == 3);
        }
        VX_CHECK(g_counts.dtor == 1);
    }

    VX_SECTION("both alternatives non-trivial");
    {
        g_counts.reset();
        {
            both_tracked v(tracked(1));
            both_tracked e(make_unexpected(tracked(2)));
            VX_CHECK(v.has_value());
            VX_CHECK(v.value().value == 1);
            VX_CHECK(!e.has_value());
            VX_CHECK(e.error().value == 2);
        }
        VX_CHECK(live() == 0);
    }
}

//=========================================================================
// copy / move construction
//=========================================================================

VX_TEST_CASE(expected_copy_move_construct)
{
    VX_SECTION("copy, trivial value");
    {
        const ok_t a(5);
        const ok_t b(a);
        VX_CHECK(b.has_value());
        VX_CHECK(b.value() == 5);
        VX_CHECK(a.value() == 5);
    }

    VX_SECTION("copy, trivial error");
    {
        const ok_t a(vx::unexpected<short>{ 9 });
        const ok_t b(a);
        VX_CHECK(!b.has_value());
        VX_CHECK(b.error() == 9);
    }

    VX_SECTION("copy of a non-const lvalue is a copy, not a value construction");
    {
        ok_t a(5);
        ok_t b(a);
        VX_CHECK(b.has_value());
        VX_CHECK(b.value() == 5);
    }

    VX_SECTION("copy, non-trivial value");
    {
        g_counts.reset();
        {
            const val_tracked a(5);
            const val_tracked b(a);
            VX_CHECK(g_counts.copy == 1);
            VX_CHECK(b.value().value == 5);
            VX_CHECK(a.value().value == 5);
        }
        VX_CHECK(live() == 0);
    }

    VX_SECTION("copy, non-trivial error");
    {
        g_counts.reset();
        {
            const err_tracked a(make_unexpected(tracked(6)));
            const err_tracked b(a);
            VX_CHECK(!b.has_value());
            VX_CHECK(b.error().value == 6);
            VX_CHECK(a.error().value == 6);
        }
        VX_CHECK(live() == 0);
    }

    VX_SECTION("move, non-trivial value");
    {
        g_counts.reset();
        {
            val_tracked a(5);
            val_tracked b(std::move(a));
            VX_CHECK(g_counts.move == 1);
            VX_CHECK(g_counts.copy == 0);
            VX_CHECK(b.value().value == 5);

            // moved-from still holds a (moved-from) value
            VX_CHECK(a.has_value());
            VX_CHECK(a.value().value == -2);
        }
        VX_CHECK(live() == 0);
    }

    VX_SECTION("move, non-trivial error");
    {
        g_counts.reset();
        {
            err_tracked a(make_unexpected(tracked(8)));
            const int moves_before = g_counts.move;
            err_tracked b(std::move(a));
            VX_CHECK(g_counts.move == moves_before + 1);
            VX_CHECK(g_counts.copy == 0);
            VX_CHECK(!b.has_value());
            VX_CHECK(b.error().value == 8);
            VX_CHECK(!a.has_value());
            VX_CHECK(a.error().value == -2);
        }
        VX_CHECK(live() == 0);
    }

    VX_SECTION("move-only value");
    {
        mo_t a(move_only(3));
        mo_t b(std::move(a));
        VX_CHECK(b.has_value());
        VX_CHECK(b.value().value == 3);
        VX_CHECK(a.value().value == -1);
    }
}

//=========================================================================
// assignment
//=========================================================================

VX_TEST_CASE(expected_assignment)
{
    VX_SECTION("copy assign, value to value");
    {
        ok_t a(1);
        const ok_t b(2);
        a = b;
        VX_CHECK(a.has_value());
        VX_CHECK(a.value() == 2);
        VX_CHECK(b.value() == 2);
    }

    VX_SECTION("copy assign, value to error");
    {
        ok_t a(1);
        const ok_t b(vx::unexpected<short>{ 7 });
        a = b;
        VX_CHECK(!a.has_value());
        VX_CHECK(a.error() == 7);
    }

    VX_SECTION("copy assign, error to value");
    {
        ok_t a(vx::unexpected<short>{ 7 });
        const ok_t b(3);
        a = b;
        VX_CHECK(a.has_value());
        VX_CHECK(a.value() == 3);
    }

    VX_SECTION("move assign, all four transitions");
    {
        ok_t v1(1), v2(2);
        ok_t e1(vx::unexpected<short>{ 1 }), e2(vx::unexpected<short>{ 2 });

        ok_t a(10);
        a = std::move(v1); // value -> value
        VX_CHECK(a.has_value() && a.value() == 1);
        a = std::move(e1); // value -> error
        VX_CHECK(!a.has_value() && a.error() == 1);
        a = std::move(e2); // error -> error
        VX_CHECK(!a.has_value() && a.error() == 2);
        a = std::move(v2); // error -> value
        VX_CHECK(a.has_value() && a.value() == 2);
    }

    VX_SECTION("assign from a value or an unexpected (via implicit conversion)");
    {
        ok_t a(1);
        a = 5;
        VX_CHECK(a.has_value());
        VX_CHECK(a.value() == 5);

        a = vx::unexpected<short>{ 3 };
        VX_CHECK(!a.has_value());
        VX_CHECK(a.error() == 3);

        a = 9;
        VX_CHECK(a.has_value());
        VX_CHECK(a.value() == 9);
    }

    VX_SECTION("self copy assign");
    {
        ok_t a(4);
        ok_t& ref = a;
        a = ref;
        VX_CHECK(a.has_value());
        VX_CHECK(a.value() == 4);
    }

    VX_SECTION("self move assign");
    {
        g_counts.reset();
        {
            val_tracked a(4);
            val_tracked& ref = a;
            a = std::move(ref);
            VX_CHECK(a.has_value());
            VX_CHECK(a.value().value == 4);
            VX_CHECK(g_counts.dtor == 0); // nothing was torn down
        }
        VX_CHECK(live() == 0);
    }

    VX_SECTION("non-trivial: old alternative is destroyed, counts balance");
    {
        g_counts.reset();
        {
            both_tracked a(tracked(1));
            const both_tracked b(make_unexpected(tracked(2)));

            a = b; // value -> error
            VX_CHECK(!a.has_value());
            VX_CHECK(a.error().value == 2);

            both_tracked c(tracked(3));
            a = c; // error -> value
            VX_CHECK(a.has_value());
            VX_CHECK(a.value().value == 3);
        }
        VX_CHECK(live() == 0);
    }

    VX_SECTION("non-trivial move assign");
    {
        g_counts.reset();
        {
            val_tracked a(1);
            val_tracked b(2);
            a = std::move(b);
            VX_CHECK(a.value().value == 2);
            VX_CHECK(b.value().value == -2);
            VX_CHECK(g_counts.copy == 0);
        }
        VX_CHECK(live() == 0);
    }

    VX_SECTION("non-trivial value to error across types");
    {
        g_counts.reset();
        {
            val_tracked a(1);
            const val_tracked b(vx::unexpected<int>{ 42 });
            a = b;
            VX_CHECK(!a.has_value());
            VX_CHECK(a.error() == 42);
            VX_CHECK(g_counts.dtor == 1); // a's old tracked value
        }
        VX_CHECK(live() == 0);
    }
}

//=========================================================================
// accessors
//=========================================================================

VX_TEST_CASE(expected_accessors)
{
    VX_SECTION("value is mutable through a non-const expected");
    {
        ok_t e(1);
        e.value() = 99;
        VX_CHECK(e.value() == 99);
    }

    VX_SECTION("error is mutable through a non-const expected");
    {
        ok_t e(vx::unexpected<short>{ 1 });
        e.error() = 55;
        VX_CHECK(e.error() == 55);
    }

    VX_SECTION("const accessors");
    {
        const ok_t v(3);
        const ok_t e(vx::unexpected<short>{ 4 });
        VX_CHECK(v.value() == 3);
        VX_CHECK(e.error() == 4);
    }

    VX_SECTION("rvalue value() allows moving out");
    {
        mo_t e(move_only(6));
        move_only m = std::move(e).value();
        VX_CHECK(m.value == 6);
        VX_CHECK(e.value().value == -1); // moved-from, still holds a value
    }

    VX_SECTION("value_or");
    {
        const ok_t v(1);
        const ok_t e(vx::unexpected<short>{ 2 });
        VX_CHECK(v.value_or(10) == 1);
        VX_CHECK(e.value_or(10) == 10);
    }

    VX_SECTION("value_or converts the default to T");
    {
        const expected<double, int> e(vx::unexpected<int>{ 1 });
        VX_CHECK(e.value_or(3) == 3.0);
    }

    VX_SECTION("value_or copies the value");
    {
        const val_tracked v(5);

        g_counts.reset();
        {
            const tracked r = v.value_or(tracked(0));
            VX_CHECK(r.value == 5);
        }
        VX_CHECK(g_counts.copy >= 1); // value_or copies the stored value out
    }

    VX_SECTION("error_or");
    {
        const ok_t v(1);
        const ok_t e(vx::unexpected<short>{ 2 });
        VX_CHECK(v.error_or(10) == 10);
        VX_CHECK(e.error_or(10) == 2);
    }

    VX_SECTION("has_value agrees with bool");
    {
        const ok_t v(1);
        const ok_t e(vx::unexpected<short>{ 1 });
        VX_CHECK(v.has_value() == static_cast<bool>(v));
        VX_CHECK(e.has_value() == static_cast<bool>(e));
        VX_CHECK(v.has_value() != e.has_value());
    }

    VX_SECTION("aggregate-like value type");
    {
        const expected<two_ints, int> e(two_ints(1, 2));
        VX_CHECK(e.value().a == 1);
        VX_CHECK(e.value().b == 2);
    }
}

//=========================================================================
// reference values
//=========================================================================

VX_TEST_CASE(expected_reference)
{
    VX_SECTION("binds to the referent");
    {
        int x = 5;
        ref_t e(x);
        VX_CHECK(e.has_value());
        VX_CHECK(&e.value() == &x);
        VX_CHECK(e.value() == 5);
    }

    VX_SECTION("writes go through to the referent");
    {
        int x = 1;
        ref_t e(x);
        e.value() = 42;
        VX_CHECK(x == 42);

        x = 7;
        VX_CHECK(e.value() == 7);
    }

    VX_SECTION("const expected still yields a mutable reference");
    {
        int x = 1;
        const ref_t e(x);
        e.value() = 3;
        VX_CHECK(x == 3);
        VX_CHECK(&e.value() == &x);
    }

    VX_SECTION("copy keeps aliasing the same object");
    {
        int x = 2;
        const ref_t a(x);
        const ref_t b(a);
        VX_CHECK(&b.value() == &x);
    }

    VX_SECTION("move keeps aliasing the same object");
    {
        int x = 2;
        ref_t a(x);
        ref_t b(std::move(a));
        VX_CHECK(&b.value() == &x);
        VX_CHECK(&std::move(b).value() == &x);
    }

    VX_SECTION("assignment rebinds, it does not assign through");
    {
        int x = 1;
        int y = 2;
        ref_t a(x);
        const ref_t b(y);

        a = b;
        VX_CHECK(&a.value() == &y);
        VX_CHECK(x == 1);
        VX_CHECK(y == 2);
    }

    VX_SECTION("reference to error and back");
    {
        int x = 1;
        ref_t a(x);
        a = vx::unexpected<short>{ 6 };
        VX_CHECK(!a.has_value());
        VX_CHECK(a.error() == 6);

        a = ref_t(x);
        VX_CHECK(a.has_value());
        VX_CHECK(&a.value() == &x);
    }

    VX_SECTION("reference to const");
    {
        const int x = 9;
        expected<const int&, short> e(x);
        VX_CHECK(&e.value() == &x);
        VX_CHECK(e.value() == 9);
    }

    VX_SECTION("reference error type, copy path");
    {
        int code = 3;
        const vx::unexpected<int&> u{ code };
        expected<int, int&> e(u);

        VX_CHECK(!e.has_value());
        VX_CHECK(&e.error() == &code);

        expected<int, int&> copy(e);
        VX_CHECK(&copy.error() == &code);
    }

    VX_SECTION("value_or with a reference");
    {
        int x = 1;
        int fallback = 2;
        const ref_t v(x);
        const ref_t e(vx::unexpected<short>{ 1 });

        VX_CHECK(&v.value_or(fallback) == &x);
        VX_CHECK(&e.value_or(fallback) == &fallback);
    }
}

//=========================================================================
// lifetime
//=========================================================================

VX_TEST_CASE(expected_lifetime)
{
    VX_SECTION("value destructor runs once");
    {
        g_counts.reset();
        {
            val_tracked e(1);
            VX_CHECK(g_counts.dtor == 0);
        }
        VX_CHECK(g_counts.dtor == 1);
    }

    VX_SECTION("error destructor runs once");
    {
        g_counts.reset();
        {
            err_tracked e(make_unexpected(tracked(1)));
            const int dtors_before = g_counts.dtor; // the temporary may already be gone
            (void)dtors_before;
        }
        VX_CHECK(live() == 0);
    }

    VX_SECTION("the inactive alternative is never destroyed");
    {
        // err_tracked holding a value (int) must not run ~tracked
        g_counts.reset();
        {
            err_tracked e(5);
            VX_CHECK(e.has_value());
        }
        VX_CHECK(g_counts.dtor == 0);
        VX_CHECK(g_counts.ctor == 0);
    }

    VX_SECTION("array of expected");
    {
        g_counts.reset();
        {
            val_tracked arr[3] = { val_tracked(1), val_tracked(2), val_tracked(3) };
            for (int i = 0; i < 3; ++i)
            {
                VX_SOFT_CHECK(arr[i].value().value == i + 1);
            }
        }
        VX_CHECK(live() == 0);
    }
}

//=========================================================================
// triviality
//=========================================================================

VX_TEST_CASE(expected_triviality)
{
    VX_SECTION("memcpy of a value");
    {
        const ok_t a(5);
        ok_t b(vx::unexpected<short>{ 1 });
        std::memcpy(static_cast<void*>(&b), &a, sizeof(a));
        VX_CHECK(b.has_value());
        VX_CHECK(b.value() == 5);
    }

    VX_SECTION("memcpy of an error");
    {
        const ok_t a(vx::unexpected<short>{ 9 });
        ok_t b(1);
        std::memcpy(static_cast<void*>(&b), &a, sizeof(a));
        VX_CHECK(!b.has_value());
        VX_CHECK(b.error() == 9);
    }

    VX_SECTION("array assignment, mixed values and errors");
    {
        ok_t a[3] = { ok_t(1), ok_t(vx::unexpected<short>{ 2 }), ok_t(3) };
        ok_t b[3] = { ok_t(vx::unexpected<short>{ 0 }), ok_t(0), ok_t(0) };
        for (int i = 0; i < 3; ++i)
        {
            b[i] = a[i];
        }
        VX_CHECK(b[0].has_value() && b[0].value() == 1);
        VX_CHECK(!b[1].has_value() && b[1].error() == 2);
        VX_CHECK(b[2].has_value() && b[2].value() == 3);
    }

    VX_SECTION("self assignment");
    {
        ok_t a(4);
        ok_t& alias = a;
        a = alias;
        VX_CHECK(a.has_value() && a.value() == 4);

        val_tracked t(5);
        val_tracked& t_alias = t;
        t = t_alias;
        VX_CHECK(t.has_value() && t.value().value == 5);
    }

    VX_SECTION("trivially movable, not copyable");
    {
        tmo_t a(trivial_move_only(6));
        tmo_t b(std::move(a));
        VX_CHECK(b.has_value() && b.value().value == 6);
        b = tmo_t(vx::unexpected<int>{ 7 });
        VX_CHECK(!b.has_value() && b.error() == 7);
    }

    VX_SECTION("value that can't be assigned");
    {
        const_t a(const_member{ 1 });
        const const_t b(const_member{ 2 });
        a = b;
        VX_CHECK(a.has_value() && a.value().value == 2);
    }

    VX_SECTION("move of a reference error");
    {
        int code = 3;
        expected<int, int&> a(vx::unexpected<int&>{ code });
        const expected<int, int&> b(std::move(a));
        VX_CHECK(!b.has_value());
        VX_CHECK(&b.error() == &code);
    }
}

//=============================================================================
// error_result
//=============================================================================

struct says_yes_or_no
{
    bool ok;

    constexpr explicit operator bool() const { return ok; }
};

VX_TEST_CASE(test_error_result)
{
    namespace err = vx::err;

    VX_STATIC_CHECK(err::is_error_result<bool>::value);
    VX_STATIC_CHECK(err::is_error_result<err::code>::value);
    VX_STATIC_CHECK(err::is_error_result<vx::error>::value);
    VX_STATIC_CHECK(err::is_error_result<vx::success>::value);
    VX_STATIC_CHECK((err::is_error_result<vx::expected<int, vx::error>>::value));
    VX_STATIC_CHECK((err::is_error_result<vx::expected<int, const char*>>::value));
    VX_STATIC_CHECK(err::is_error_result<says_yes_or_no>::value);

    VX_STATIC_CHECK(!err::is_error_result<void>::value);
    VX_STATIC_CHECK(!err::is_error_result<int>::value);
    VX_STATIC_CHECK(!err::is_error_result<int*>::value);
    VX_STATIC_CHECK(!err::is_error_result<bool&>::value); // an element, not a result

    // error and success are opposites as a bool, and the same here
    VX_STATIC_CHECK(err::to_error(vx::error(err::none)) == err::none);
    VX_STATIC_CHECK(err::to_error(vx::error(err::size_error)) == err::size_error);
    VX_STATIC_CHECK(err::to_error(vx::success(err::none)) == err::none);
    VX_STATIC_CHECK(err::to_error(vx::success(err::size_error)) == err::size_error);
    VX_STATIC_CHECK(err::to_error(err::none) == err::none);
    VX_STATIC_CHECK(err::to_error(err::size_error) == err::size_error);
    VX_STATIC_CHECK(err::to_error(true) == err::none);
    VX_STATIC_CHECK(err::to_error(false) == err::out_of_memory);
    VX_STATIC_CHECK(err::to_error(says_yes_or_no{ true }) == err::none);
    VX_STATIC_CHECK(err::to_error(says_yes_or_no{ false }) == err::out_of_memory);

    using result = vx::expected<int, vx::error>;
    VX_CHECK(err::to_error(result(1)) == err::none);
    VX_CHECK(err::to_error(result(vx::make_unexpected(vx::error(err::size_error)))) == err::size_error);

    using other = vx::expected<int, const char*>;
    VX_CHECK(err::to_error(other(1)) == err::none);
    VX_CHECK(err::to_error(other(vx::make_unexpected("full"))) == err::out_of_memory);
}

int main(int argc, char** argv)
{
    return VX_RUN_TESTS(argc, argv);
}
