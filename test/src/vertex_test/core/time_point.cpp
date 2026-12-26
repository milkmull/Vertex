#include <limits>

#include "vertex/core/time/time_point.hpp"
#include "vertex_test/test.hpp"

using namespace vx::time;

using limits = std::numeric_limits<time_point>;

//=============================================================================
// compile time
//=============================================================================

VX_STATIC_CHECK(time_point().time_since_epoch().is_zero());
VX_STATIC_CHECK(time_point(seconds(1)) + seconds(2) == time_point(seconds(3)));
VX_STATIC_CHECK(time_point(seconds(5)) - time_point(seconds(2)) == seconds(3));
VX_STATIC_CHECK(limits::is_specialized);
VX_STATIC_CHECK(limits::min() < limits::max());

//=============================================================================
// basics
//=============================================================================

VX_TEST_CASE(time_point_construct)
{
    VX_CHECK(time_point().time_since_epoch() == zero());
    VX_CHECK(time_point(seconds(5)).time_since_epoch() == seconds(5));
    VX_CHECK(time_point(seconds(-5)).time_since_epoch() == seconds(-5));
}

VX_TEST_CASE(time_point_swap)
{
    time_point a(seconds(1));
    time_point b(seconds(2));

    swap(a, b);
    VX_CHECK(a == time_point(seconds(2)) && b == time_point(seconds(1)));

    a.swap(b);
    VX_CHECK(a == time_point(seconds(1)) && b == time_point(seconds(2)));
}

//=============================================================================
// operators
//=============================================================================

VX_TEST_CASE(time_point_comparisons)
{
    const time_point a(seconds(-1));
    const time_point b(seconds(1));

    VX_CHECK(a == a && a != b);
    VX_CHECK(a < b && b > a);
    VX_CHECK(a <= b && a <= a);
    VX_CHECK(b >= a && b >= b);
    VX_CHECK(!(b < a) && !(a > b) && !(a == b));
}

VX_TEST_CASE(time_point_shift)
{
    const time_point t(seconds(10));

    VX_CHECK(t + seconds(3) == time_point(seconds(13)));
    VX_CHECK(seconds(3) + t == time_point(seconds(13)));
    VX_CHECK(t - seconds(13) == time_point(seconds(-3)));
    VX_CHECK(t + seconds(-3) == t - seconds(3));
}

VX_TEST_CASE(time_point_difference)
{
    const time_point a(seconds(10));
    const time_point b(seconds(4));

    VX_CHECK(a - b == seconds(6));
    VX_CHECK(b - a == seconds(-6));
    VX_CHECK((a - a).is_zero());
    VX_CHECK(b + (a - b) == a);
}

VX_TEST_CASE(time_point_compound)
{
    time_point t(seconds(1));

    t += milliseconds(500);
    VX_CHECK(t == time_point(milliseconds(1500)));

    t -= seconds(2);
    VX_CHECK(t == time_point(milliseconds(-500)));

    VX_SECTION("returns a reference to itself");
    VX_CHECK(&(t += seconds(1)) == &t);
    VX_CHECK(&(t -= seconds(1)) == &t);
}

//=============================================================================
// numeric_limits
//=============================================================================

VX_TEST_CASE(time_point_numeric_limits)
{
    VX_CHECK(limits::min() == time_point((vx::time::min)()));
    VX_CHECK(limits::max() == time_point((vx::time::max)()));
    VX_CHECK(limits::lowest() == limits::min());
    VX_CHECK(limits::epsilon() == time_point());
}

VX_TEST_CASE(test_limits_zero_members)
{
    VX_STATIC_CHECK(limits::round_error() == time_point());
    VX_STATIC_CHECK(limits::signaling_NaN() == time_point());
}

int main(int argc, char** argv)
{
    return VX_RUN_TESTS(argc, argv);
}
