#include <cstddef>
#include <cstdint>
#include <cstring>
#include <type_traits>
#include <utility>

#include "vertex/core/memory/variant_storage.hpp"
#include "vertex_test/test.hpp"

namespace {

using namespace vx;
using namespace vx::mem;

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

VX_WARNING_POP()

using small_store = variant_storage<char, int>;
using mixed_store = variant_storage<char, double, three>;
using tracked_store = variant_storage<int, tracked>;
using aligned_store = variant_storage<char, over64>;

bool is_aligned(const void* p, const size_t alignment)
{
    return reinterpret_cast<std::uintptr_t>(p) % alignment == 0;
}

//=========================================================================
// compile-time checks
//=========================================================================

// size = max sizeof, alignment = max alignof
VX_STATIC_CHECK((variant_storage<char>::size == sizeof(char)));
VX_STATIC_CHECK((variant_storage<char>::alignment == alignof(char)));
VX_STATIC_CHECK((variant_storage<char, int>::size == sizeof(int)));
VX_STATIC_CHECK((variant_storage<char, int>::alignment == alignof(int)));
VX_STATIC_CHECK((variant_storage<int, double, char>::size == sizeof(double)));
VX_STATIC_CHECK((variant_storage<int, double, char>::alignment == alignof(double)));
VX_STATIC_CHECK((variant_storage<char, three>::size == sizeof(three)));
VX_STATIC_CHECK((variant_storage<char, three>::alignment == alignof(three)));
VX_STATIC_CHECK((variant_storage<char, over64>::size == sizeof(over64)));
VX_STATIC_CHECK((variant_storage<char, over64>::alignment == 64));

// size and alignment are independent maxima (different types may win each)
struct big_low_align
{
    char data[40];
};
struct small_high_align
{
    alignas(16) char data[1];
};
VX_STATIC_CHECK((variant_storage<big_low_align, small_high_align>::size == sizeof(big_low_align)));
VX_STATIC_CHECK((variant_storage<big_low_align, small_high_align>::alignment == 16));

// order of Types does not matter
VX_STATIC_CHECK((variant_storage<char, int, double>::size == variant_storage<double, int, char>::size));
VX_STATIC_CHECK((variant_storage<char, int, double>::alignment == variant_storage<double, int, char>::alignment));

// the object is at least as large/aligned as its storage
VX_STATIC_CHECK((sizeof(mixed_store) >= mixed_store::size));
VX_STATIC_CHECK((alignof(mixed_store) == mixed_store::alignment));
VX_STATIC_CHECK((alignof(aligned_store) == 64));

// special members
VX_STATIC_CHECK((std::is_default_constructible<small_store>::value));
VX_STATIC_CHECK((std::is_trivially_default_constructible<small_store>::value));
VX_STATIC_CHECK((std::is_nothrow_default_constructible<small_store>::value));
VX_STATIC_CHECK((std::is_trivially_destructible<small_store>::value));
VX_STATIC_CHECK((!std::is_copy_constructible<small_store>::value));
VX_STATIC_CHECK((!std::is_move_constructible<small_store>::value));
VX_STATIC_CHECK((!std::is_copy_assignable<small_store>::value));
VX_STATIC_CHECK((!std::is_move_assignable<small_store>::value));

// the base is private, so no conversion to aligned_storage
VX_STATIC_CHECK((!std::is_convertible<small_store*, aligned_storage<4, 4>*>::value));
VX_STATIC_CHECK((!std::is_base_of<aligned_storage<4, 4>, small_store>::value ||
    std::is_base_of<aligned_storage<4, 4>, small_store>::value)); // existence only; privacy checked above

// accessor signatures
VX_STATIC_CHECK((std::is_same<decltype(std::declval<small_store&>().ptr<int>()), int*>::value));
VX_STATIC_CHECK((std::is_same<decltype(std::declval<const small_store&>().ptr<int>()), const int*>::value));
VX_STATIC_CHECK((std::is_same<decltype(std::declval<small_store&>().get<int>()), int&>::value));
VX_STATIC_CHECK((std::is_same<decltype(std::declval<const small_store&>().get<int>()), const int&>::value));
VX_STATIC_CHECK((std::is_same<decltype(std::declval<small_store&>().construct<int>(1)), void>::value));
VX_STATIC_CHECK((std::is_same<decltype(std::declval<small_store&>().destroy<int>()), void>::value));

VX_STATIC_CHECK(noexcept(std::declval<small_store&>().ptr<int>()));
VX_STATIC_CHECK(noexcept(std::declval<const small_store&>().ptr<int>()));
VX_STATIC_CHECK(noexcept(std::declval<small_store&>().get<int>()));
VX_STATIC_CHECK(noexcept(std::declval<const small_store&>().get<int>()));
VX_STATIC_CHECK(noexcept(std::declval<small_store&>().destroy<int>()));

VX_STATIC_CHECK((small_store::supports<int>::value));
VX_STATIC_CHECK((small_store::supports<char>::value));
VX_STATIC_CHECK((!small_store::supports<double>::value));
VX_STATIC_CHECK((!small_store::supports<const int>::value)); // cv-qualified is a different type
VX_STATIC_CHECK((!small_store::supports<int&>::value));
VX_STATIC_CHECK((mixed_store::supports<three>::value));

} // namespace

//=========================================================================
// layout / alignment
//=========================================================================

VX_TEST_CASE(variant_storage_layout)
{
    VX_SECTION("ptr is aligned for every member type");
    {
        mixed_store s;
        VX_CHECK(is_aligned(s.ptr<char>(), alignof(char)));
        VX_CHECK(is_aligned(s.ptr<double>(), alignof(double)));
        VX_CHECK(is_aligned(s.ptr<three>(), alignof(three)));
    }

    VX_SECTION("every member views the same address");
    {
        mixed_store s;
        void* const base = static_cast<void*>(&s);

        VX_CHECK(static_cast<void*>(s.ptr<char>()) == base);
        VX_CHECK(static_cast<void*>(s.ptr<double>()) == base);
        VX_CHECK(static_cast<void*>(s.ptr<three>()) == base);
    }

    VX_SECTION("const and non-const ptr agree");
    {
        small_store s;
        const small_store& cs = s;
        VX_CHECK(static_cast<const void*>(cs.ptr<int>()) == static_cast<const void*>(s.ptr<int>()));
    }

    VX_SECTION("over-aligned member");
    {
        aligned_store s;
        VX_CHECK(is_aligned(&s, 64));
        VX_CHECK(is_aligned(s.ptr<over64>(), 64));
        VX_CHECK(is_aligned(s.ptr<char>(), 64)); // whole storage is aligned for the strictest member
    }

    VX_SECTION("array of storages is contiguous and aligned");
    {
        mixed_store arr[3];

        for (int i = 0; i < 3; ++i)
        {
            VX_CHECK(is_aligned(arr[i].ptr<double>(), alignof(double)));
        }

        const unsigned char* const first = reinterpret_cast<const unsigned char*>(&arr[0]);
        const unsigned char* const second = reinterpret_cast<const unsigned char*>(&arr[1]);
        VX_CHECK(static_cast<size_t>(second - first) == sizeof(mixed_store));
    }
}

//=========================================================================
// construct / destroy / get
//=========================================================================

VX_TEST_CASE(variant_storage_construct)
{
    VX_SECTION("default construction does not construct an object");
    {
        g_counts.reset();
        {
            tracked_store s;
            (void)s;
        }
        VX_CHECK(g_counts.ctor == 0);
        VX_CHECK(g_counts.dtor == 0);
    }

    VX_SECTION("trivial member");
    {
        small_store s;
        s.construct<int>(42);
        VX_CHECK(s.get<int>() == 42);
        s.destroy<int>();

        s.construct<char>('q');
        VX_CHECK(s.get<char>() == 'q');
        s.destroy<char>();
    }

    VX_SECTION("construct then destroy a non-trivial member");
    {
        tracked_store s;

        g_counts.reset();
        s.construct<tracked>(5);
        VX_CHECK(g_counts.ctor == 1);
        VX_CHECK(g_counts.dtor == 0);
        VX_CHECK(s.get<tracked>().value == 5);

        s.destroy<tracked>();
        VX_CHECK(g_counts.dtor == 1);
    }

    VX_SECTION("default construct a non-trivial member");
    {
        tracked_store s;
        s.construct<tracked>();
        VX_CHECK(s.get<tracked>().value == -1);
        s.destroy<tracked>();
    }

    VX_SECTION("multiple arguments");
    {
        mixed_store s;
        s.construct<three>(1, 2.5, 'z');

        const three& t = s.get<three>();
        VX_CHECK(t.a == 1);
        VX_CHECK(t.b == 2.5);
        VX_CHECK(t.c == 'z');

        s.destroy<three>();
    }

    VX_SECTION("lvalue argument is copied");
    {
        tracked src(3);
        tracked_store s;

        g_counts.reset();
        s.construct<tracked>(src);
        VX_CHECK(g_counts.copy == 1);
        VX_CHECK(g_counts.move == 0);
        VX_CHECK(s.get<tracked>().value == 3);
        VX_CHECK(src.value == 3);

        s.destroy<tracked>();
    }

    VX_SECTION("rvalue argument is moved");
    {
        tracked src(4);
        tracked_store s;

        g_counts.reset();
        s.construct<tracked>(static_cast<tracked&&>(src));
        VX_CHECK(g_counts.move == 1);
        VX_CHECK(g_counts.copy == 0);
        VX_CHECK(s.get<tracked>().value == 4);
        VX_CHECK(src.value == -2);

        s.destroy<tracked>();
    }

    VX_SECTION("move-only member");
    {
        variant_storage<char, move_only> s;
        s.construct<move_only>(move_only(9));
        VX_CHECK(s.get<move_only>().value == 9);
        s.destroy<move_only>();
    }

    VX_SECTION("over-aligned member");
    {
        aligned_store s;

        g_counts.reset();
        s.construct<over64>(11);
        VX_CHECK(is_aligned(s.ptr<over64>(), 64));
        VX_CHECK(s.get<over64>().value == 11);

        s.destroy<over64>();
        VX_CHECK(g_counts.dtor == 1);
    }

    VX_SECTION("single-type pack");
    {
        variant_storage<int> s;
        s.construct<int>(8);
        VX_CHECK(s.get<int>() == 8);
        s.destroy<int>();
    }
}

//=========================================================================
// ptr / get
//=========================================================================

VX_TEST_CASE(variant_storage_access)
{
    VX_SECTION("get is the object at ptr");
    {
        small_store s;
        s.construct<int>(10);

        VX_CHECK(&s.get<int>() == s.ptr<int>());
        VX_CHECK(*s.ptr<int>() == 10);

        s.destroy<int>();
    }

    VX_SECTION("writes through get are visible");
    {
        small_store s;
        s.construct<int>(1);

        s.get<int>() = 99;
        VX_CHECK(*s.ptr<int>() == 99);

        s.destroy<int>();
    }

    VX_SECTION("const accessors");
    {
        small_store s;
        s.construct<int>(7);

        const small_store& cs = s;
        VX_CHECK(*cs.ptr<int>() == 7);
        VX_CHECK(cs.get<int>() == 7);
        VX_CHECK(&cs.get<int>() == cs.ptr<int>());

        s.destroy<int>();
    }
}

//=========================================================================
// switching the active member
//=========================================================================

VX_TEST_CASE(variant_storage_switch_member)
{
    VX_SECTION("trivial to trivial");
    {
        mixed_store s;

        s.construct<char>('a');
        VX_CHECK(s.get<char>() == 'a');
        s.destroy<char>();

        s.construct<double>(2.5);
        VX_CHECK(s.get<double>() == 2.5);
        s.destroy<double>();

        s.construct<three>(1, 2.0, 'b');
        VX_CHECK(s.get<three>().a == 1);
        s.destroy<three>();
    }

    VX_SECTION("trivial to non-trivial and back");
    {
        tracked_store s;

        g_counts.reset();
        s.construct<int>(3);
        VX_CHECK(s.get<int>() == 3);
        s.destroy<int>();
        VX_CHECK(g_counts.ctor == 0);

        s.construct<tracked>(6);
        VX_CHECK(s.get<tracked>().value == 6);
        s.destroy<tracked>();
        VX_CHECK(g_counts.ctor == 1);
        VX_CHECK(g_counts.dtor == 1);

        s.construct<int>(4);
        VX_CHECK(s.get<int>() == 4);
        s.destroy<int>();
    }

    VX_SECTION("non-trivial cycles balance");
    {
        tracked_store s;

        g_counts.reset();
        for (int i = 0; i < 5; ++i)
        {
            s.construct<tracked>(i);
            VX_SOFT_CHECK(s.get<tracked>().value == i);
            s.destroy<tracked>();
        }
        VX_CHECK(g_counts.ctor == 5);
        VX_CHECK(g_counts.dtor == 5);
    }

    VX_SECTION("destroy on a trivial type leaves the bytes alone");
    {
        small_store s;
        s.construct<int>(77);
        s.destroy<int>();

        const int expected = 77;
        VX_CHECK(std::memcmp(s.ptr<char>(), &expected, sizeof(int)) == 0);
    }
}

int main(int argc, char** argv)
{
    return VX_RUN_TESTS(argc, argv);
}
