#include <cstddef>
#include <cstdint>

#include "vertex/base/time/duration.hpp"
#include "vertex_test/test.hpp"
#include <limits>

using namespace vx::time;

//=============================================================================
// compile time
//=============================================================================

VX_STATIC_CHECK(duration().is_zero());
VX_STATIC_CHECK(seconds(1) == milliseconds(1000));
VX_STATIC_CHECK(seconds(1.5) == milliseconds(1500));
VX_STATIC_CHECK(seconds(1) * 2u == seconds(2));
VX_STATIC_CHECK(seconds(1) * 0.5 == milliseconds(500));
VX_STATIC_CHECK(seconds_per_day == 86400);

VX_STATIC_CHECK(std::numeric_limits<duration>::is_specialized);
VX_STATIC_CHECK(std::numeric_limits<duration>::min() == (min)());
VX_STATIC_CHECK(std::numeric_limits<duration>::max() == (max)());
VX_STATIC_CHECK(std::numeric_limits<duration>::lowest() == (min)());
VX_STATIC_CHECK(std::numeric_limits<duration>::epsilon().is_zero());

//=============================================================================
// basics
//=============================================================================

VX_TEST_CASE(duration_construct_and_predicates)
{
    VX_CHECK(duration().as_nanoseconds() == 0);
    VX_CHECK(duration(42).as_nanoseconds() == 42);

    VX_CHECK(!duration());
    VX_CHECK(!duration().is_positive() && !duration().is_negative());
    VX_CHECK(duration(1).is_positive() && static_cast<bool>(duration(1)));
    VX_CHECK(duration(-1).is_negative() && static_cast<bool>(duration(-1)));
}

VX_TEST_CASE(duration_reset_and_swap)
{
    duration a(1);
    duration b(2);

    swap(a, b);
    VX_CHECK(a == duration(2) && b == duration(1));

    a.swap(b);
    VX_CHECK(a == duration(1) && b == duration(2));

    a.reset();
    VX_CHECK(a.is_zero());
}

VX_TEST_CASE(duration_factories)
{
    VX_SECTION("integral");
    VX_CHECK(nanoseconds(7).as_nanoseconds() == 7);
    VX_CHECK(microseconds(7).as_nanoseconds() == 7000LL);
    VX_CHECK(milliseconds(7).as_nanoseconds() == 7000000LL);
    VX_CHECK(seconds(7).as_nanoseconds() == 7000000000LL);
    VX_CHECK(minutes(7).as_nanoseconds() == 420000000000LL);
    VX_CHECK(hours(7).as_nanoseconds() == 25200000000000LL);
    VX_CHECK(seconds(std::size_t(3)) == seconds(3));
    VX_CHECK(seconds(-3).as_nanoseconds() == -3000000000LL);

    VX_SECTION("floating point");
    VX_CHECK(microseconds(1.5) == nanoseconds(1500));
    VX_CHECK(milliseconds(1.5f) == microseconds(1500));
    VX_CHECK(minutes(0.5) == seconds(30));
    VX_CHECK(hours(-0.25) == minutes(-15));

    VX_SECTION("truncates toward zero");
    VX_CHECK(nanoseconds(2.9) == nanoseconds(2));
    VX_CHECK(nanoseconds(-2.9) == nanoseconds(-2));
}

VX_TEST_CASE(duration_conversions)
{
    const duration d = hours(2);

    VX_CHECK(d.as_hours() == 2);
    VX_CHECK(d.as_minutes() == 120);
    VX_CHECK(d.as_seconds() == 7200);
    VX_CHECK(d.as_milliseconds() == 7200000LL);
    VX_CHECK(d.as_microseconds() == 7200000000LL);

    VX_SECTION("integer conversions truncate toward zero");
    VX_CHECK(milliseconds(1999).as_seconds() == 1);
    VX_CHECK(milliseconds(-1999).as_seconds() == -1);

    VX_SECTION("floating point");
    VX_CHECK(nanoseconds(3).as_float_nanoseconds() == 3.0);
    VX_CHECK(nanoseconds(1500).as_float_microseconds() == 1.5);
    VX_CHECK(microseconds(1500).as_float_milliseconds() == 1.5);
    VX_CHECK(milliseconds(1500).as_float_seconds() == 1.5);
    VX_CHECK(seconds(90).as_float_minutes() == 1.5);
    VX_CHECK(minutes(90).as_float_hours() == 1.5);
}

//=============================================================================
// operators
//=============================================================================

VX_TEST_CASE(duration_comparisons)
{
    const duration a(-1);
    const duration b(1);

    VX_CHECK(a == a && a != b);
    VX_CHECK(a < b && b > a);
    VX_CHECK(a <= b && a <= a);
    VX_CHECK(b >= a && b >= b);
    VX_CHECK(!(b < a) && !(a > b) && !(a == b));
}

VX_TEST_CASE(duration_add_subtract_negate)
{
    VX_CHECK(+seconds(2) == seconds(2));
    VX_CHECK(-seconds(2) == seconds(-2));
    VX_CHECK(seconds(2) + seconds(3) == seconds(5));
    VX_CHECK(seconds(2) - seconds(3) == seconds(-1));

    duration d = seconds(2);
    d += seconds(3);
    VX_CHECK(d == seconds(5));
    d -= seconds(6);
    VX_CHECK(d == seconds(-1));
}

VX_TEST_CASE(duration_scalar_integral)
{
    VX_CHECK(seconds(2) * 3 == seconds(6));
    VX_CHECK(3 * seconds(2) == seconds(6));
    VX_CHECK(seconds(6) / 3 == seconds(2));
    VX_CHECK(nanoseconds(-7) / 2 == nanoseconds(-3));

    VX_SECTION("unsigned scalars keep the sign");
    VX_CHECK(nanoseconds(-10) / std::size_t(2) == nanoseconds(-5));
    VX_CHECK(nanoseconds(-10) * std::uint64_t(2) == nanoseconds(-20));
}

VX_TEST_CASE(duration_scalar_floating_point)
{
    VX_CHECK(seconds(3) * 0.5 == milliseconds(1500));
    VX_CHECK(0.5 * seconds(3) == milliseconds(1500));
    VX_CHECK(seconds(3) / 2.0 == milliseconds(1500));
    VX_CHECK(nanoseconds(-7) * 0.5 == nanoseconds(-3));

    VX_SECTION("float is computed in double");
    VX_CHECK(nanoseconds(1000000001) * 1.0f == nanoseconds(1000000001));
    VX_CHECK(nanoseconds(1000000001) / 1.0f == nanoseconds(1000000001));
}

VX_TEST_CASE(duration_compound_scalar)
{
    duration d = seconds(3);
    d *= 2;
    VX_CHECK(d == seconds(6));
    d /= 4u;
    VX_CHECK(d == milliseconds(1500));
    d *= 0.5;
    VX_CHECK(d == milliseconds(750));
    d /= 0.25f;
    VX_CHECK(d == seconds(3));
}

VX_TEST_CASE(duration_ratio_and_modulo)
{
    VX_CHECK(seconds(7) / seconds(2) == 3);
    VX_CHECK(seconds(-7) / seconds(2) == -3);
    VX_CHECK(seconds(7) % seconds(2) == seconds(1));
    VX_CHECK(seconds(-7) % seconds(2) == seconds(-1));

    duration d = seconds(7);
    d %= seconds(4);
    VX_CHECK(d == seconds(3));
}

//=============================================================================
// special values and constants
//=============================================================================

VX_TEST_CASE(duration_special_values)
{
    VX_CHECK(zero().is_zero());
    VX_CHECK((max)().as_nanoseconds() == INT64_MAX);
    VX_CHECK((min)().as_nanoseconds() == INT64_MIN);
    VX_CHECK((min)() < zero() && zero() < (max)());
}

VX_TEST_CASE(duration_constants)
{
    VX_CHECK(milliseconds_per_second == 1000);
    VX_CHECK(microseconds_per_second == 1000000);
    VX_CHECK(nanoseconds_per_second == 1000000000);
    VX_CHECK(nanoseconds_per_millisecond == 1000000);
    VX_CHECK(seconds_per_minute == 60);
    VX_CHECK(seconds_per_hour == 3600);
    VX_CHECK(seconds_per_day == 86400);
    VX_CHECK(seconds(1) * seconds_per_minute == minutes(1));
}

VX_TEST_CASE(test_limits_zero_members)
{
    using lim = std::numeric_limits<duration>;
    VX_STATIC_CHECK(lim::round_error() == duration());
    VX_STATIC_CHECK(lim::signaling_NaN() == duration());
}

int main(int argc, char** argv)
{
    return VX_RUN_TESTS(argc, argv);
}
