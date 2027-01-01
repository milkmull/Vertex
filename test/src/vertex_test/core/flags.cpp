#include <cstdint>
#include <type_traits>

#include "vertex/config/warnings.hpp"
#include "vertex/core/flags.hpp"
#include "vertex_test/test.hpp"

//=============================================================================
// test types
//=============================================================================

// not every operator is used for every type
VX_WARNING_DISABLE_CLANG("-Wunused-function")

namespace {

VX_FLAGS_DECLARE_BEGIN(test_flags)
{
    none = 0,
    a = 1 << 0,
    b = 1 << 1,
    c = 1 << 2,
    d = 1 << 3,
    all = 0x0F
} VX_FLAGS_DECLARE_END(test_flags)

VX_FLAGS_UT_DECLARE_BEGIN(small_flags, std::uint8_t)
{
    none = 0,
    lo = 1 << 0,
    hi = 1 << 7,
    both = (1 << 0) | (1 << 7)
} VX_FLAGS_DECLARE_END(small_flags)

using test_enum = test_flags::enum_type;

// Exact-value comparison. Compares raw values so that no built-in enum
// comparison (which flag-enum analyzers flag) is involved. Operator results
// such as `f & x` are plain enum_type values and convert implicitly.
constexpr bool flags_eq(test_flags lhs, test_flags rhs) noexcept
{
    return lhs.raw() == rhs.raw();
}

constexpr bool flags_eq(small_flags lhs, small_flags rhs) noexcept
{
    return lhs.raw() == rhs.raw();
}

} // namespace

//=============================================================================
// compile-time properties
//=============================================================================

VX_TEST_CASE(flags_type_traits)
{
    VX_STATIC_CHECK((std::is_same<test_flags::underlying_type, int>::value));
    VX_STATIC_CHECK((std::is_same<small_flags::underlying_type, std::uint8_t>::value));

    VX_STATIC_CHECK(sizeof(test_flags) == sizeof(int));
    VX_STATIC_CHECK(sizeof(small_flags) == sizeof(std::uint8_t));

    VX_STATIC_CHECK(std::is_standard_layout<test_flags>::value);
    VX_STATIC_CHECK(std::is_nothrow_default_constructible<test_flags>::value);
    VX_STATIC_CHECK(std::is_nothrow_copy_constructible<test_flags>::value);

    // Raw integers must be explicit
    VX_STATIC_CHECK((std::is_constructible<test_flags, int>::value));
    VX_STATIC_CHECK((!std::is_convertible<int, test_flags>::value));

    // The enum_type converts in implicitly, out explicitly
    VX_STATIC_CHECK((std::is_convertible<test_enum, test_flags>::value));
    VX_STATIC_CHECK((!std::is_convertible<test_flags, test_enum>::value));
    VX_STATIC_CHECK((std::is_constructible<test_enum, test_flags>::value));

    // No implicit conversion to the underlying type or bool
    VX_STATIC_CHECK((!std::is_convertible<test_flags, int>::value));
    VX_STATIC_CHECK((!std::is_convertible<test_flags, bool>::value));
    VX_STATIC_CHECK((std::is_constructible<bool, test_flags>::value));

    // Different flag types are unrelated
    VX_STATIC_CHECK((!std::is_convertible<test_flags, small_flags>::value));
    VX_STATIC_CHECK((!std::is_convertible<test_enum, small_flags>::value));
}

VX_TEST_CASE(flags_constexpr)
{
    constexpr test_flags f = test_flags::a;
    VX_STATIC_CHECK(f.raw() == 1);
    VX_STATIC_CHECK(static_cast<int>(f) == 1);
    VX_STATIC_CHECK(flags_eq(static_cast<test_enum>(f), test_flags::a));

    constexpr test_flags g(0x06);
    VX_STATIC_CHECK(g.raw() == 6);

    VX_STATIC_CHECK(test_flags(test_flags::a | test_flags::b).raw() == 3);
    VX_STATIC_CHECK(test_flags(test_flags::all & test_flags::c).raw() == 4);
    VX_STATIC_CHECK(test_flags(test_flags::a ^ test_flags::all).raw() == 0x0E);
    VX_STATIC_CHECK(test_flags(~test_flags::all).raw() == ~0x0F);

    VX_STATIC_CHECK(f == test_flags::a);
    VX_STATIC_CHECK(f != test_flags::b);
    VX_STATIC_CHECK(test_flags(test_flags::a) < test_flags::b);
    VX_STATIC_CHECK(static_cast<bool>(f));
    VX_STATIC_CHECK(!test_flags(test_flags::none));
}

//=============================================================================
// construction / conversion
//=============================================================================

VX_TEST_CASE(flags_construction)
{
    VX_SECTION("value-initialization is zero");
    {
        test_flags f{};
        VX_CHECK(f.raw() == 0);
        VX_CHECK(f == test_flags::none);
    }

    VX_SECTION("from enumerator");
    {
        test_flags f = test_flags::b;
        VX_CHECK(f.raw() == 2);
    }

    VX_SECTION("from raw integer");
    {
        test_flags f(0x0A);
        VX_CHECK(f.raw() == 0x0A);
        VX_CHECK(static_cast<int>(f) == 0x0A);
        VX_CHECK(flags_eq(f, test_flags::b | test_flags::d));
    }

    VX_SECTION("round trip through enum_type");
    {
        test_flags f = test_flags::c;
        test_enum e = static_cast<test_enum>(f);
        VX_CHECK(flags_eq(e, test_flags::c));

        test_flags g = e;
        VX_CHECK(g == f);
    }

    VX_SECTION("copy and assignment");
    {
        test_flags f = test_flags::a;
        test_flags g = f;
        VX_CHECK(g == f);

        g = test_flags::d;
        VX_CHECK(g.raw() == 8);
        VX_CHECK(f.raw() == 1);
    }

    VX_SECTION("enum_type is usable in a switch");
    {
        test_flags f = test_flags::c;
        int result = 0;
        switch (static_cast<test_enum>(f))
        {
            case test_flags::a: result = 1; break;
            case test_flags::c: result = 3; break;
            default: result = -1; break;
        }
        VX_CHECK(result == 3);
    }
}

//=============================================================================
// comparison
//=============================================================================

VX_TEST_CASE(flags_comparison)
{
    test_flags f = test_flags::a;
    test_flags g = test_flags::b;

    VX_SECTION("equality");
    {
        VX_CHECK(f == f);
        VX_CHECK(f == test_flags::a);
        VX_CHECK(test_flags::a == f);
        VX_CHECK(f != g);
        VX_CHECK(f != test_flags::b);
        VX_CHECK(!(f == g));
        VX_CHECK(!(f != f));
    }

    VX_SECTION("ordering follows enumerator values");
    {
        VX_CHECK(f < g);
        VX_CHECK(f <= g);
        VX_CHECK(f <= f);
        VX_CHECK(g > f);
        VX_CHECK(g >= f);
        VX_CHECK(g >= g);
        VX_CHECK(!(g < f));
        VX_CHECK(!(f > g));
    }

    VX_SECTION("combined values compare by value");
    {
        VX_CHECK(flags_eq(test_flags::a | test_flags::b, test_flags(0x03)));
        VX_CHECK(test_flags(test_flags::a | test_flags::b) > test_flags::b);
    }
}

//=============================================================================
// bool / not
//=============================================================================

VX_TEST_CASE(flags_bool_and_not)
{
    test_flags empty{};
    test_flags set = test_flags::c;

    VX_CHECK(!static_cast<bool>(empty));
    VX_CHECK(static_cast<bool>(set));

    VX_CHECK(!empty);
    VX_CHECK(!!set);

    VX_CHECK(!test_flags(test_flags::none));
    VX_CHECK(static_cast<bool>(test_flags(test_flags::all)));

    // Typical test-a-bit idiom
    test_flags f = test_flags::a | test_flags::c;
    VX_CHECK(static_cast<bool>(test_flags(f & test_flags::a)));
    VX_CHECK(!test_flags(f & test_flags::b));
    VX_CHECK(static_cast<bool>(test_flags(f & test_flags::c)));
    VX_CHECK(!test_flags(f & test_flags::d));

    if (f)
    {
        VX_SOFT_CHECK(true);
    }
    else
    {
        VX_CHECK(false);
    }
}

//=============================================================================
// bitwise operators
//=============================================================================

VX_TEST_CASE(flags_bitwise_or)
{
    VX_SECTION("enumerator | enumerator");
    {
        test_flags f = test_flags::a | test_flags::b;
        VX_CHECK(f.raw() == 3);
    }

    VX_SECTION("flags | flags");
    {
        test_flags x = test_flags::a;
        test_flags y = test_flags::d;
        test_flags f = x | y;
        VX_CHECK(f.raw() == 9);
    }

    VX_SECTION("flags | enumerator");
    {
        test_flags x = test_flags::a;
        test_flags f = x | test_flags::c;
        VX_CHECK(f.raw() == 5);
    }

    VX_SECTION("enumerator | flags");
    {
        test_flags x = test_flags::b;
        test_flags f = test_flags::d | x;
        VX_CHECK(f.raw() == 10);
    }

    VX_SECTION("identity and idempotence");
    {
        test_flags f = test_flags::a;
        VX_CHECK(flags_eq(f | test_flags::none, f));
        VX_CHECK(flags_eq(f | f, f));
        VX_CHECK(flags_eq(f | test_flags::all, test_flags::all));
    }

    VX_SECTION("chained");
    {
        test_flags f = test_flags::a | test_flags::b | test_flags::c | test_flags::d;
        VX_CHECK(f == test_flags::all);
    }
}

VX_TEST_CASE(flags_bitwise_and)
{
    test_flags f = test_flags::a | test_flags::b;

    VX_SECTION("enumerator & enumerator");
    {
        test_flags r = test_flags::all & test_flags::c;
        VX_CHECK(r.raw() == 4);
        VX_CHECK(flags_eq(test_flags::a & test_flags::b, test_flags::none));
    }

    VX_SECTION("flags & flags");
    {
        test_flags g = test_flags::b | test_flags::c;
        VX_CHECK(flags_eq(f & g, test_flags::b));
    }

    VX_SECTION("flags & enumerator");
    {
        VX_CHECK(flags_eq(f & test_flags::a, test_flags::a));
        VX_CHECK(flags_eq(f & test_flags::c, test_flags::none));
    }

    VX_SECTION("enumerator & flags");
    {
        VX_CHECK(flags_eq(test_flags::b & f, test_flags::b));
        VX_CHECK(flags_eq(test_flags::d & f, test_flags::none));
    }

    VX_SECTION("identity and idempotence");
    {
        VX_CHECK(flags_eq(f & test_flags::all, f));
        VX_CHECK(flags_eq(f & f, f));
        VX_CHECK(flags_eq(f & test_flags::none, test_flags::none));
    }
}

VX_TEST_CASE(flags_bitwise_xor)
{
    test_flags f = test_flags::a | test_flags::b;

    VX_SECTION("enumerator ^ enumerator");
    {
        test_flags r = test_flags::a ^ test_flags::all;
        VX_CHECK(r.raw() == 0x0E);
    }

    VX_SECTION("flags ^ flags");
    {
        test_flags g = test_flags::b | test_flags::c;
        VX_CHECK(flags_eq(f ^ g, test_flags::a | test_flags::c));
    }

    VX_SECTION("flags ^ enumerator, both ways");
    {
        VX_CHECK(flags_eq(f ^ test_flags::a, test_flags::b));
        VX_CHECK(flags_eq(test_flags::b ^ f, test_flags::a));
    }

    VX_SECTION("self-inverse and identity");
    {
        VX_CHECK(flags_eq(f ^ f, test_flags::none));
        VX_CHECK(flags_eq(f ^ test_flags::none, f));
        VX_CHECK(flags_eq((f ^ test_flags::c) ^ test_flags::c, f));
    }
}

VX_TEST_CASE(flags_bitwise_not)
{
    VX_SECTION("~enumerator");
    {
        test_flags f = ~test_flags::a;
        VX_CHECK(f.raw() == ~1);
        VX_CHECK(!test_flags(f & test_flags::a));
        VX_CHECK(static_cast<bool>(test_flags(f & test_flags::b)));
    }

    VX_SECTION("~flags");
    {
        test_flags x = test_flags::all;
        test_flags f = ~x;
        VX_CHECK(f.raw() == ~0x0F);
        VX_CHECK(flags_eq(f & test_flags::all, test_flags::none));
    }

    VX_SECTION("double negation");
    {
        test_flags x = test_flags::b | test_flags::d;
        VX_CHECK(flags_eq(~test_flags(~x), x));
    }

    VX_SECTION("clear a bit via mask");
    {
        test_flags f = test_flags::all;
        test_flags r = f & ~test_flags::b;
        VX_CHECK(flags_eq(r, test_flags::a | test_flags::c | test_flags::d));
    }
}

//=============================================================================
// compound assignment
//=============================================================================

VX_TEST_CASE(flags_compound_or)
{
    VX_SECTION("|= enumerator");
    {
        test_flags f = test_flags::a;
        f |= test_flags::b;
        VX_CHECK(f.raw() == 3);
    }

    VX_SECTION("|= flags");
    {
        test_flags f = test_flags::a;
        test_flags g = test_flags::c | test_flags::d;
        f |= g;
        VX_CHECK(f.raw() == 13);
    }

    VX_SECTION("returns the lhs reference, and chains");
    {
        test_flags f{};
        test_flags& ref = (f |= test_flags::a);
        VX_CHECK(&ref == &f);

        (f |= test_flags::b) |= test_flags::c;
        VX_CHECK(f.raw() == 7);
    }

    VX_SECTION("setting an already-set bit is a no-op");
    {
        test_flags f = test_flags::a;
        f |= test_flags::a;
        VX_CHECK(f == test_flags::a);
    }
}

VX_TEST_CASE(flags_compound_and)
{
    VX_SECTION("&= enumerator");
    {
        test_flags f = test_flags::all;
        f &= test_flags::c;
        VX_CHECK(f == test_flags::c);
    }

    VX_SECTION("&= flags");
    {
        test_flags f = test_flags::a | test_flags::b | test_flags::c;
        test_flags g = test_flags::b | test_flags::c | test_flags::d;
        f &= g;
        VX_CHECK(flags_eq(f, test_flags::b | test_flags::c));
    }

    VX_SECTION("&= ~enumerator clears a bit");
    {
        test_flags f = test_flags::all;
        f &= ~test_flags::b;
        VX_CHECK(flags_eq(f, test_flags::a | test_flags::c | test_flags::d));
    }

    VX_SECTION("returns the lhs reference");
    {
        test_flags f = test_flags::all;
        test_flags& ref = (f &= test_flags::a);
        VX_CHECK(&ref == &f);
    }

    VX_SECTION("&= none clears everything");
    {
        test_flags f = test_flags::all;
        f &= test_flags::none;
        VX_CHECK(!f);
    }
}

VX_TEST_CASE(flags_compound_xor)
{
    VX_SECTION("^= enumerator toggles");
    {
        test_flags f = test_flags::a;
        f ^= test_flags::b;
        VX_CHECK(flags_eq(f, test_flags::a | test_flags::b));
        f ^= test_flags::a;
        VX_CHECK(f == test_flags::b);
    }

    VX_SECTION("^= flags");
    {
        test_flags f = test_flags::a | test_flags::b;
        test_flags g = test_flags::b | test_flags::c;
        f ^= g;
        VX_CHECK(flags_eq(f, test_flags::a | test_flags::c));
    }

    VX_SECTION("returns the lhs reference");
    {
        test_flags f{};
        test_flags& ref = (f ^= test_flags::d);
        VX_CHECK(&ref == &f);
        VX_CHECK(f == test_flags::d);
    }

    VX_SECTION("xor with self clears");
    {
        test_flags f = test_flags::all;
        f ^= f;
        VX_CHECK(f == test_flags::none);
    }
}

//=============================================================================
// narrow underlying type
//=============================================================================

VX_TEST_CASE(flags_small_underlying_type)
{
    VX_SECTION("construction and raw");
    {
        small_flags f = small_flags::hi;
        VX_CHECK(f.raw() == 0x80);
        VX_CHECK(sizeof(f) == 1);
    }

    VX_SECTION("or / and / xor");
    {
        small_flags f = small_flags::lo | small_flags::hi;
        VX_CHECK(f == small_flags::both);
        VX_CHECK(flags_eq(f & small_flags::hi, small_flags::hi));
        VX_CHECK(flags_eq(f ^ small_flags::lo, small_flags::hi));
    }

    VX_SECTION("not stays within the underlying type");
    {
        small_flags f = ~small_flags::lo;
        VX_CHECK(f.raw() == 0xFE);
        VX_CHECK(!small_flags(f & small_flags::lo));
        VX_CHECK(static_cast<bool>(small_flags(f & small_flags::hi)));

        small_flags g = ~small_flags::hi;
        VX_CHECK(g.raw() == 0x7F);
    }

    VX_SECTION("compound assignment");
    {
        small_flags f{};
        f |= small_flags::lo;
        f |= small_flags::hi;
        VX_CHECK(f == small_flags::both);

        f &= ~small_flags::lo;
        VX_CHECK(f == small_flags::hi);

        f ^= small_flags::both;
        VX_CHECK(f == small_flags::lo);
    }

    VX_SECTION("bool and not");
    {
        small_flags f{};
        VX_CHECK(!f);
        f |= small_flags::hi;
        VX_CHECK(static_cast<bool>(f));
    }
}

//=============================================================================
// usage idioms
//=============================================================================

VX_TEST_CASE(flags_usage_idioms)
{
    test_flags f{};

    VX_SECTION("set, test, clear, toggle");
    {
        f |= test_flags::b;
        VX_CHECK(static_cast<bool>(test_flags(f & test_flags::b)));

        f |= test_flags::d;
        VX_CHECK(flags_eq(f, test_flags::b | test_flags::d));

        f &= ~test_flags::b;
        VX_CHECK(!test_flags(f & test_flags::b));
        VX_CHECK(static_cast<bool>(test_flags(f & test_flags::d)));

        f ^= test_flags::a;
        VX_CHECK(flags_eq(f, test_flags::a | test_flags::d));
    }

    VX_SECTION("has-all vs has-any");
    {
        test_flags required = test_flags::a | test_flags::b;
        test_flags have = test_flags::a | test_flags::b | test_flags::c;
        test_flags partial = test_flags::a | test_flags::c;

        VX_CHECK(flags_eq(have & required, required));
        VX_CHECK(!flags_eq(partial & required, required));
        VX_CHECK(static_cast<bool>(test_flags(partial & required)));
    }

    VX_SECTION("passing by value and returning");
    {
        struct local
        {
            static test_flags add(test_flags in, test_flags extra)
            {
                return in | extra;
            }
        };

        test_flags r = local::add(test_flags::a, test_flags::c);
        VX_CHECK(flags_eq(r, test_flags::a | test_flags::c));
    }
}

int main(int argc, char** argv)
{
    return VX_RUN_TESTS(argc, argv);
}
