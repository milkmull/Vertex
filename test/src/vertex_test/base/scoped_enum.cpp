#include <cstdint>
#include <type_traits>

#include "vertex/base/scoped_enum.hpp"
#include "vertex/config/warnings.hpp"
#include "vertex_test/test.hpp"

//=============================================================================
// test types
//=============================================================================

// not every operator is used for every type
VX_WARNING_DISABLE_CLANG("-Wunused-function")

namespace {

VX_SCOPED_ENUM_DECLARE_BEGIN(color)
{
    red,
    green,
    blue
} VX_SCOPED_ENUM_DECLARE_END(color)

// Signed values, including negatives and a gap
VX_SCOPED_ENUM_DECLARE_BEGIN(level)
{
    low = -5,
    mid = 0,
    high = 10
} VX_SCOPED_ENUM_DECLARE_END(level)

VX_SCOPED_ENUM_UT_DECLARE_BEGIN(byte_enum, std::uint8_t)
{
    zero = 0,
    one = 1,
    top = 255
} VX_SCOPED_ENUM_DECLARE_END(byte_enum)

using color_enum = color::enum_type;

// Helpers that take the wrapper type by value, to test implicit conversion
// from enumerators at call sites.
int color_index(color c)
{
    return static_cast<int>(c);
}

color next_color(color c)
{
    return c == color::red ? color::green : (c == color::green ? color::blue : color::red);
}

} // namespace

//=============================================================================
// compile-time properties
//=============================================================================

VX_TEST_CASE(scoped_enum_type_traits)
{
    VX_STATIC_CHECK((std::is_same<color::underlying_type, int>::value));
    VX_STATIC_CHECK((std::is_same<level::underlying_type, int>::value));
    VX_STATIC_CHECK((std::is_same<byte_enum::underlying_type, std::uint8_t>::value));

    VX_STATIC_CHECK(sizeof(color) == sizeof(int));
    VX_STATIC_CHECK(sizeof(byte_enum) == sizeof(std::uint8_t));

    VX_STATIC_CHECK(std::is_standard_layout<color>::value);
    VX_STATIC_CHECK(std::is_nothrow_default_constructible<color>::value);
    VX_STATIC_CHECK(std::is_nothrow_copy_constructible<color>::value);

    // Raw integers must be explicit, in both directions
    VX_STATIC_CHECK((std::is_constructible<color, int>::value));
    VX_STATIC_CHECK((!std::is_convertible<int, color>::value));
    VX_STATIC_CHECK((!std::is_convertible<color, int>::value));

    // Enumerators convert in implicitly
    VX_STATIC_CHECK((std::is_convertible<color_enum, color>::value));

    // bool conversion is explicit only
    VX_STATIC_CHECK((std::is_constructible<bool, color>::value));
    VX_STATIC_CHECK((!std::is_convertible<color, bool>::value));

    // Distinct scoped enums are unrelated
    VX_STATIC_CHECK((!std::is_convertible<color, level>::value));
    VX_STATIC_CHECK((!std::is_convertible<color_enum, level>::value));
    VX_STATIC_CHECK((!std::is_convertible<level::enum_type, color>::value));
}

VX_TEST_CASE(scoped_enum_constexpr)
{
    constexpr color c = color::green;
    VX_STATIC_CHECK(static_cast<int>(c) == 1);
    VX_STATIC_CHECK(c == color::green);
    VX_STATIC_CHECK(color::green == c);
    VX_STATIC_CHECK(c != color::blue);
    VX_STATIC_CHECK(c < color::blue);
    VX_STATIC_CHECK(c > color::red);
    VX_STATIC_CHECK(c <= color::green);
    VX_STATIC_CHECK(c >= color::green);

    constexpr color from_raw(2);
    VX_STATIC_CHECK(from_raw == color::blue);
    VX_STATIC_CHECK(static_cast<int>(from_raw) == 2);

    VX_STATIC_CHECK(static_cast<bool>(c));
    VX_STATIC_CHECK(!static_cast<bool>(color(color::red)));

    constexpr level l = level::low;
    VX_STATIC_CHECK(static_cast<int>(l) == -5);
    VX_STATIC_CHECK(l < level::mid);
    VX_STATIC_CHECK(level::high > l);

    constexpr byte_enum b = byte_enum::top;
    VX_STATIC_CHECK(static_cast<std::uint8_t>(b) == 255);
    VX_STATIC_CHECK(b > byte_enum::one);
}

//=============================================================================
// construction / conversion
//=============================================================================

VX_TEST_CASE(scoped_enum_construction)
{
    VX_SECTION("value-initialization is zero");
    {
        color c{};
        VX_CHECK(static_cast<int>(c) == 0);
        VX_CHECK(c == color::red);

        level l{};
        VX_CHECK(l == level::mid);
    }

    VX_SECTION("from enumerator");
    {
        color c = color::blue;
        VX_CHECK(static_cast<int>(c) == 2);
    }

    VX_SECTION("from raw integer");
    {
        color c(1);
        VX_CHECK(c == color::green);
        VX_CHECK(static_cast<int>(c) == 1);
    }

    VX_SECTION("negative and explicit values");
    {
        level l = level::low;
        VX_CHECK(static_cast<int>(l) == -5);
        VX_CHECK(static_cast<int>(level::high) == 10);
        VX_CHECK(level(-5) == level::low);
    }

    VX_SECTION("narrow underlying type");
    {
        byte_enum b = byte_enum::top;
        VX_CHECK(static_cast<std::uint8_t>(b) == 255);
        VX_CHECK(byte_enum(std::uint8_t{ 1 }) == byte_enum::one);
    }

    VX_SECTION("copy and assignment");
    {
        color a = color::red;
        color b = a;
        VX_CHECK(b == a);

        b = color::blue;
        VX_CHECK(b == color::blue);
        VX_CHECK(a == color::red);
    }

    VX_SECTION("value outside the declared enumerators round-trips");
    {
        color c(42);
        VX_CHECK(static_cast<int>(c) == 42);
        VX_CHECK(c == color(42));
        VX_CHECK(c != color::red);
        VX_CHECK(c != color::green);
        VX_CHECK(c != color::blue);
    }

    VX_SECTION("implicit conversion at call sites");
    {
        VX_CHECK(color_index(color::blue) == 2);
        VX_CHECK(next_color(color::red) == color::green);
        VX_CHECK(next_color(color::green) == color::blue);
        VX_CHECK(next_color(color::blue) == color::red);
    }

    VX_SECTION("usable in a switch via enum_type");
    {
        color c = color::green;
        int result = 0;
        switch (static_cast<color_enum>(static_cast<int>(c)))
        {
            case color::red: result = 10; break;
            case color::green: result = 20; break;
            case color::blue: result = 30; break;
        }
        VX_CHECK(result == 20);
    }
}

//=============================================================================
// equality
//=============================================================================

VX_TEST_CASE(scoped_enum_equality)
{
    color c = color::green;
    color same = color::green;
    color other = color::blue;

    VX_SECTION("wrapper vs wrapper");
    {
        VX_CHECK(c == same);
        VX_CHECK(!(c == other));
        VX_CHECK(c != other);
        VX_CHECK(!(c != same));
        VX_CHECK(c == c);
    }

    VX_SECTION("wrapper vs enumerator");
    {
        VX_CHECK(c == color::green);
        VX_CHECK(!(c == color::red));
        VX_CHECK(c != color::red);
        VX_CHECK(!(c != color::green));
    }

    VX_SECTION("enumerator vs wrapper");
    {
        VX_CHECK(color::green == c);
        VX_CHECK(!(color::red == c));
        VX_CHECK(color::red != c);
        VX_CHECK(!(color::green != c));
    }

    VX_SECTION("equality is consistent for every pair");
    {
        const color_enum all[] = { color::red, color::green, color::blue };
        for (int i = 0; i < 3; ++i)
        {
            for (int j = 0; j < 3; ++j)
            {
                color a = all[i];
                color b = all[j];
                VX_SOFT_CHECK((a == b) == (i == j));
                VX_SOFT_CHECK((a != b) == (i != j));
                VX_SOFT_CHECK((a == all[j]) == (i == j));
                VX_SOFT_CHECK((all[i] == b) == (i == j));
            }
        }
    }
}

//=============================================================================
// ordering
//=============================================================================

VX_TEST_CASE(scoped_enum_ordering)
{
    color lo = color::red;
    color hi = color::blue;

    VX_SECTION("wrapper vs wrapper");
    {
        VX_CHECK(lo < hi);
        VX_CHECK(!(hi < lo));
        VX_CHECK(!(lo < lo));

        VX_CHECK(lo <= hi);
        VX_CHECK(lo <= lo);
        VX_CHECK(!(hi <= lo));

        VX_CHECK(hi > lo);
        VX_CHECK(!(lo > hi));
        VX_CHECK(!(lo > lo));

        VX_CHECK(hi >= lo);
        VX_CHECK(hi >= hi);
        VX_CHECK(!(lo >= hi));
    }

    VX_SECTION("wrapper vs enumerator");
    {
        VX_CHECK(lo < color::blue);
        VX_CHECK(lo <= color::red);
        VX_CHECK(hi > color::red);
        VX_CHECK(hi >= color::blue);
        VX_CHECK(!(hi < color::blue));
        VX_CHECK(!(lo > color::red));
    }

    VX_SECTION("enumerator vs wrapper");
    {
        VX_CHECK(color::red < hi);
        VX_CHECK(color::red <= lo);
        VX_CHECK(color::blue > lo);
        VX_CHECK(color::blue >= hi);
        VX_CHECK(!(color::blue < hi));
        VX_CHECK(!(color::red > lo));
    }

    VX_SECTION("ordering is by declared value, including negatives");
    {
        level l = level::low;
        level m = level::mid;
        level h = level::high;

        VX_CHECK(l < m);
        VX_CHECK(m < h);
        VX_CHECK(l < h);
        VX_CHECK(h > l);
        VX_CHECK(level::low < m);
        VX_CHECK(h > level::mid);
        VX_CHECK(l <= level::low);
        VX_CHECK(h >= level::high);
    }

    VX_SECTION("narrow unsigned type does not wrap");
    {
        byte_enum z = byte_enum::zero;
        byte_enum t = byte_enum::top;
        VX_CHECK(z < t);
        VX_CHECK(t > z);
        VX_CHECK(t > byte_enum::one);
        VX_CHECK(byte_enum::zero < t);
    }
}

//=============================================================================
// bool conversion
//=============================================================================

VX_TEST_CASE(scoped_enum_bool)
{
    VX_SECTION("zero is false, nonzero is true");
    {
        VX_CHECK(!static_cast<bool>(color(color::red)));
        VX_CHECK(static_cast<bool>(color(color::green)));
        VX_CHECK(static_cast<bool>(color(color::blue)));
        VX_CHECK(static_cast<bool>(color(42)));
    }

    VX_SECTION("negative values are true");
    {
        VX_CHECK(static_cast<bool>(level(level::low)));
        VX_CHECK(!static_cast<bool>(level(level::mid)));
        VX_CHECK(static_cast<bool>(level(level::high)));
    }

    VX_SECTION("contextual conversion");
    {
        color zero{};
        color nonzero = color::blue;

        VX_CHECK(!zero);
        VX_CHECK(!!nonzero);

        int taken = 0;
        if (nonzero)
        {
            taken = 1;
        }
        if (zero)
        {
            taken = -1;
        }
        VX_CHECK(taken == 1);
    }

    VX_SECTION("narrow underlying type");
    {
        VX_CHECK(!static_cast<bool>(byte_enum(byte_enum::zero)));
        VX_CHECK(static_cast<bool>(byte_enum(byte_enum::top)));
    }
}

//=============================================================================
// usage idioms
//=============================================================================

VX_TEST_CASE(scoped_enum_usage_idioms)
{
    VX_SECTION("loop over every enumerator");
    {
        int count = 0;
        for (int i = static_cast<int>(color::red); i <= static_cast<int>(color::blue); ++i)
        {
            color c(i);
            VX_SOFT_CHECK(c >= color::red && c <= color::blue);
            ++count;
        }
        VX_CHECK(count == 3);
    }

    VX_SECTION("use as an array index");
    {
        const char* names[] = { "red", "green", "blue" };
        color c = color::green;
        VX_CHECK(std::strcmp(names[static_cast<int>(c)], "green") == 0);
    }

    VX_SECTION("wrapper stored in a struct and compared");
    {
        struct pixel
        {
            color c;
            level l;
        };

        pixel p = { color::blue, level::low };
        VX_CHECK(p.c == color::blue);
        VX_CHECK(p.l == level::low);
        VX_CHECK(p.l < level::mid);
    }

    VX_SECTION("ternary and function returns");
    {
        color c = next_color(color::blue) == color::red ? color::green : color::blue;
        VX_CHECK(c == color::green);
    }
}

int main(int argc, char** argv)
{
    return VX_RUN_TESTS(argc, argv);
}
