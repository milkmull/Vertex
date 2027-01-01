#include <cstddef>
#include <cstdint>
#include <cstring>
#include <type_traits>
#include <utility>

#include "vertex/core/memory/aligned_storage.hpp"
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

using store8 = aligned_storage<8, 8>;
using tracked_store = aligned_storage<sizeof(tracked), alignof(tracked)>;

bool is_aligned(const void* p, const size_t alignment)
{
    return reinterpret_cast<std::uintptr_t>(p) % alignment == 0;
}

// Builds a storage on the stack and checks that ptr<T>() is the start of the
// storage and is aligned as requested.
template <size_t Size, size_t Alignment>
bool check_storage_alignment()
{
    aligned_storage<Size, Alignment> s;
    unsigned char* const p = s.template ptr<unsigned char>();
    return is_aligned(p, Alignment) && static_cast<void*>(p) == static_cast<void*>(&s);
}

//=========================================================================
// compile-time checks
//=========================================================================

VX_STATIC_CHECK((aligned_storage<16, 8>::size == 16));
VX_STATIC_CHECK((aligned_storage<16, 8>::alignment == 8));
VX_STATIC_CHECK((aligned_storage<1, 64>::alignment == 64));

VX_STATIC_CHECK((sizeof(aligned_storage<16, 8>) == 16));
VX_STATIC_CHECK((sizeof(aligned_storage<10, 8>) == 16)); // padded up to alignment
VX_STATIC_CHECK((sizeof(aligned_storage<1, 64>) == 64));
VX_STATIC_CHECK((alignof(aligned_storage<16, 8>) == 8));
VX_STATIC_CHECK((alignof(aligned_storage<16, 64>) == 64));
VX_STATIC_CHECK((alignof(aligned_storage<1, 1>) == 1));

// special members
VX_STATIC_CHECK((std::is_default_constructible<store8>::value));
VX_STATIC_CHECK((std::is_trivially_default_constructible<store8>::value));
VX_STATIC_CHECK((std::is_nothrow_default_constructible<store8>::value));
VX_STATIC_CHECK((std::is_trivially_destructible<store8>::value));
VX_STATIC_CHECK((!std::is_copy_constructible<store8>::value));
VX_STATIC_CHECK((!std::is_move_constructible<store8>::value));
VX_STATIC_CHECK((!std::is_copy_assignable<store8>::value));
VX_STATIC_CHECK((!std::is_move_assignable<store8>::value));

// converting constructor
VX_STATIC_CHECK((std::is_constructible<store8, int>::value));
VX_STATIC_CHECK((std::is_nothrow_constructible<store8, int>::value));
VX_STATIC_CHECK((!std::is_convertible<int, store8>::value)); // explicit

// an lvalue is copied in, but the storage itself never is, const or not
VX_STATIC_CHECK((std::is_constructible<store8, int&>::value));
VX_STATIC_CHECK((std::is_constructible<store8, const int&>::value));
VX_STATIC_CHECK((!std::is_constructible<store8, store8&>::value));
VX_STATIC_CHECK((!std::is_constructible<store8, const store8&>::value));
VX_STATIC_CHECK((!std::is_constructible<store8, store8>::value));

// accessor signatures
VX_STATIC_CHECK((std::is_same<decltype(std::declval<store8&>().ptr<int>()), int*>::value));
VX_STATIC_CHECK((std::is_same<decltype(std::declval<const store8&>().ptr<int>()), const int*>::value));
VX_STATIC_CHECK((std::is_same<decltype(std::declval<store8&>().get<int>()), int&>::value));
VX_STATIC_CHECK((std::is_same<decltype(std::declval<const store8&>().get<int>()), const int&>::value));
VX_STATIC_CHECK((std::is_same<decltype(std::declval<store8&>().construct<int>(1)), void>::value));
VX_STATIC_CHECK((std::is_same<decltype(std::declval<store8&>().destroy<int>()), void>::value));

VX_STATIC_CHECK(noexcept(std::declval<store8&>().ptr<int>()));
VX_STATIC_CHECK(noexcept(std::declval<const store8&>().ptr<int>()));
VX_STATIC_CHECK(noexcept(std::declval<store8&>().get<int>()));
VX_STATIC_CHECK(noexcept(std::declval<const store8&>().get<int>()));
VX_STATIC_CHECK(noexcept(std::declval<store8&>().destroy<int>()));

// supports<T>: true when sizeof(T) <= Size and alignof(T) <= Alignment
VX_STATIC_CHECK((store8::supports<char>::value));
VX_STATIC_CHECK((store8::supports<short>::value));
VX_STATIC_CHECK((store8::supports<int>::value));
VX_STATIC_CHECK((store8::supports<double>::value));
VX_STATIC_CHECK((store8::supports<void*>::value));
VX_STATIC_CHECK((store8::supports<const int>::value));
VX_STATIC_CHECK((store8::supports<volatile int>::value));

// too large
VX_STATIC_CHECK((!store8::supports<three>::value));
VX_STATIC_CHECK((!store8::supports<char[9]>::value));
VX_STATIC_CHECK((!store8::supports<tracked[3]>::value));

// exact fit, and storage larger than the object
VX_STATIC_CHECK((aligned_storage<sizeof(three), alignof(three)>::supports<three>::value));
VX_STATIC_CHECK((aligned_storage<64, 16>::supports<three>::value));
VX_STATIC_CHECK((aligned_storage<sizeof(over64), alignof(over64)>::supports<over64>::value));

// one byte short
VX_STATIC_CHECK((!aligned_storage<sizeof(three) - 1, alignof(three)>::supports<three>::value));

// alignment alone rejects: size fits, alignment is too small
VX_STATIC_CHECK((sizeof(over64) <= 64));
VX_STATIC_CHECK((!aligned_storage<64, 8>::supports<over64>::value));
VX_STATIC_CHECK((aligned_storage<64, 64>::supports<over64>::value));

// size alone rejects: alignment fits, size is too small
VX_STATIC_CHECK((alignof(three) <= 64));
VX_STATIC_CHECK((!aligned_storage<8, 64>::supports<three>::value));

// a stricter alignment than the type needs is fine
VX_STATIC_CHECK((aligned_storage<8, 64>::supports<int>::value));

// usable in constant expressions
VX_STATIC_CHECK((store8::supports<int>() == true));

} // namespace

//=========================================================================
// layout / alignment
//=========================================================================

VX_TEST_CASE(aligned_storage_layout)
{
    VX_SECTION("ptr is the start of the storage and aligned");
    {
        VX_CHECK((check_storage_alignment<1, 1>()));
        VX_CHECK((check_storage_alignment<2, 2>()));
        VX_CHECK((check_storage_alignment<4, 4>()));
        VX_CHECK((check_storage_alignment<8, 8>()));
        VX_CHECK((check_storage_alignment<16, 16>()));
        VX_CHECK((check_storage_alignment<32, 32>()));
        VX_CHECK((check_storage_alignment<64, 64>()));
        VX_CHECK((check_storage_alignment<128, 128>()));
        VX_CHECK((check_storage_alignment<256, 256>()));
    }

    VX_SECTION("size larger than alignment");
    {
        VX_CHECK((check_storage_alignment<100, 16>()));
        VX_CHECK((check_storage_alignment<1000, 64>()));
    }

VX_SECTION("every type views the same address");
    {
        aligned_storage<sizeof(three), alignof(three)> s;
        void* const base = static_cast<void*>(&s);

        VX_CHECK(static_cast<void*>(s.ptr<int>()) == base);
        VX_CHECK(static_cast<void*>(s.ptr<double>()) == base);
        VX_CHECK(static_cast<void*>(s.ptr<char>()) == base);
        VX_CHECK(static_cast<void*>(s.ptr<three>()) == base);
    }

    VX_SECTION("const and non-const ptr agree");
    {
        store8 s;
        const store8& cs = s;
        VX_CHECK(static_cast<const void*>(cs.ptr<int>()) == static_cast<const void*>(s.ptr<int>()));
    }

    VX_SECTION("array of storages is contiguous and aligned");
    {
        tracked_store arr[4];

        for (int i = 0; i < 4; ++i)
        {
            VX_CHECK(is_aligned(arr[i].ptr<tracked>(), alignof(tracked)));
        }

        const unsigned char* const first = reinterpret_cast<const unsigned char*>(&arr[0]);
        const unsigned char* const second = reinterpret_cast<const unsigned char*>(&arr[1]);
        VX_CHECK(static_cast<size_t>(second - first) == sizeof(tracked_store));
    }
}

//=========================================================================
// construct / destroy / get
//=========================================================================

VX_TEST_CASE(aligned_storage_construct)
{
    VX_SECTION("default construction does not construct an object");
    {
        g_counts.reset();
        {
            tracked_store s;
            (void)s;
        }
        VX_CHECK(g_counts.ctor == 0);
        VX_CHECK(g_counts.dtor == 0); // the storage never runs ~tracked
    }

    VX_SECTION("construct then destroy");
    {
        tracked_store s;

        g_counts.reset();
        s.construct<tracked>(5);
        VX_CHECK(g_counts.ctor == 1);
        VX_CHECK(s.get<tracked>().value == 5);
        VX_CHECK(g_counts.dtor == 0);

        s.destroy<tracked>();
        VX_CHECK(g_counts.dtor == 1);
    }

    VX_SECTION("default construct a non-trivial type");
    {
        tracked_store s;
        s.construct<tracked>();
        VX_CHECK(s.get<tracked>().value == -1);
        s.destroy<tracked>();
    }

    VX_SECTION("trivial type");
    {
        store8 s;
        s.construct<int>(42);
        VX_CHECK(s.get<int>() == 42);
        s.destroy<int>();
    }

    VX_SECTION("multiple arguments");
    {
        aligned_storage<sizeof(three), alignof(three)> s;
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

    VX_SECTION("move-only type");
    {
        aligned_storage<sizeof(move_only), alignof(move_only)> s;
        s.construct<move_only>(move_only(9));
        VX_CHECK(s.get<move_only>().value == 9);
        s.destroy<move_only>();
    }

    VX_SECTION("argument value categories are preserved");
    {
        int lvalue = 1;
        const int const_lvalue = 2;

        aligned_storage<sizeof(probe), alignof(probe)> a, b, c;
        a.construct<probe>(lvalue);
        b.construct<probe>(const_lvalue);
        c.construct<probe>(3);

        VX_SOFT_CHECK(a.get<probe>().which == 1);
        VX_SOFT_CHECK(b.get<probe>().which == 2);
        VX_SOFT_CHECK(c.get<probe>().which == 3);
    }

    VX_SECTION("storage larger than the object");
    {
        aligned_storage<64, 16> s;
        s.construct<three>(7, 1.5, 'x');
        VX_CHECK(s.get<three>().a == 7);
        s.destroy<three>();
    }

    VX_SECTION("over-aligned object");
    {
        aligned_storage<sizeof(over64), alignof(over64)> s;

        g_counts.reset();
        s.construct<over64>(11);
        VX_CHECK(is_aligned(s.ptr<over64>(), 64));
        VX_CHECK(s.get<over64>().value == 11);

        s.destroy<over64>();
        VX_CHECK(g_counts.dtor == 1);
    }
}

//=========================================================================
// ptr / get
//=========================================================================

VX_TEST_CASE(aligned_storage_access)
{
    VX_SECTION("get is the object at ptr");
    {
        store8 s;
        s.construct<int>(10);

        VX_CHECK(&s.get<int>() == s.ptr<int>());
        VX_CHECK(*s.ptr<int>() == 10);

        s.destroy<int>();
    }

    VX_SECTION("writes through get are visible");
    {
        store8 s;
        s.construct<int>(1);

        s.get<int>() = 99;
        VX_CHECK(*s.ptr<int>() == 99);

        s.destroy<int>();
    }

    VX_SECTION("const accessors");
    {
        store8 s;
        s.construct<int>(7);

        const store8& cs = s;
        VX_CHECK(*cs.ptr<int>() == 7);
        VX_CHECK(cs.get<int>() == 7);
        VX_CHECK(&cs.get<int>() == cs.ptr<int>());

        s.destroy<int>();
    }

    VX_SECTION("const-qualified T");
    {
        store8 s;
        s.construct<int>(5);

        const int* const p = s.ptr<const int>();
        VX_CHECK(p == s.ptr<int>());
        VX_CHECK(*p == 5);

        s.destroy<int>();
    }
}

//=========================================================================
// reuse
//=========================================================================

VX_TEST_CASE(aligned_storage_reuse)
{
    VX_SECTION("same type, new value");
    {
        store8 s;
        s.construct<int>(1);
        s.destroy<int>();
        s.construct<int>(2);
        VX_CHECK(s.get<int>() == 2);
        s.destroy<int>();
    }

    VX_SECTION("different types in the same storage");
    {
        store8 s;

        s.construct<int>(3);
        VX_CHECK(s.get<int>() == 3);
        s.destroy<int>();

        s.construct<double>(2.5);
        VX_CHECK(s.get<double>() == 2.5);
        s.destroy<double>();
    }

    VX_SECTION("non-trivial construct/destroy cycles balance");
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
        store8 s;
        s.construct<int>(77);
        s.destroy<int>();

        const int expected = 77;
        VX_CHECK(std::memcmp(s.ptr<unsigned char>(), &expected, sizeof(int)) == 0);
    }
}

//=========================================================================
// converting constructor
//=========================================================================

VX_TEST_CASE(aligned_storage_converting_ctor)
{
    VX_SECTION("trivial rvalue");
    {
        store8 s(5);
        VX_CHECK(s.get<int>() == 5);
        s.destroy<int>();
    }

    VX_SECTION("non-trivial rvalue is moved in");
    {
        g_counts.reset();
        tracked_store s(tracked(5));

        // one construction of the temporary, one move into the storage,
        // and the temporary is destroyed at the end of the full expression
        VX_CHECK(g_counts.ctor == 1);
        VX_CHECK(g_counts.move == 1);
        VX_CHECK(g_counts.copy == 0);
        VX_CHECK(g_counts.dtor == 1);
        VX_CHECK(s.get<tracked>().value == 5);

        s.destroy<tracked>();
        VX_CHECK(g_counts.dtor == 2);
    }

    VX_SECTION("std::move'd lvalue");
    {
        tracked src(8);
        g_counts.reset();

        tracked_store s(static_cast<tracked&&>(src));
        VX_CHECK(g_counts.move == 1);
        VX_CHECK(s.get<tracked>().value == 8);
        VX_CHECK(src.value == -2);

        s.destroy<tracked>();
    }

    VX_SECTION("lvalue is copied, and left alone");
    {
        tracked src(9);
        const tracked const_src(10);
        g_counts.reset();

        tracked_store a(src);
        tracked_store b(const_src);
        VX_CHECK(g_counts.copy == 2);
        VX_CHECK(g_counts.move == 0);
        VX_CHECK(a.get<tracked>().value == 9);
        VX_CHECK(b.get<tracked>().value == 10);
        VX_CHECK(src.value == 9);

        a.destroy<tracked>();
        b.destroy<tracked>();
    }

    VX_SECTION("move-only type");
    {
        aligned_storage<sizeof(move_only), alignof(move_only)> s(move_only(4));
        VX_CHECK(s.get<move_only>().value == 4);
        s.destroy<move_only>();
    }
}

int main(int argc, char** argv)
{
    return VX_RUN_TESTS(argc, argv);
}
