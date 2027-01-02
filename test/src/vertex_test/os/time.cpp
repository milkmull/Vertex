#include "vertex_test/os/tools.hpp"

#include "vertex/os/environment.hpp"
#include "vertex/os/time.hpp"

#include <chrono>
#include <limits>

using namespace vx;
using namespace vx::os;

VX_TEST_CASE(test_system_time)
{
    const int64_t a = system_time().time_since_epoch().as_nanoseconds();
    const int64_t b = std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::system_clock::now().time_since_epoch()).count();
    const int64_t difference = a > b ? a - b : b - a;
    VX_CHECK(difference < 2 * time::nanoseconds_per_second);
}

VX_TEST_CASE(test_performance_counter)
{
    const int64_t frequency = get_performance_frequency();
    VX_CHECK(frequency >= 1000);
    VX_CHECK(frequency == get_performance_frequency());

    int64_t last = get_performance_counter();
    for (int i = 0; i < 100000; ++i)
    {
        const int64_t now = get_performance_counter();
        VX_CHECK(now >= last);
        last = now;
    }
}

static int64_t measure_sleep(time::duration d)
{
    const int64_t start = get_performance_counter();
    os::sleep(d);
    return (get_performance_counter() - start) * 1000000 / get_performance_frequency();
}

VX_TEST_CASE(test_sleep)
{
    VX_CHECK(measure_sleep(time::duration(0)) < 1000000);

    // Never early. Late depends on how busy the system is, so that is only a loose check.
    for (const int64_t us : { 1, 500, 1500, 20000 })
    {
        const int64_t measured = measure_sleep(time::microseconds(us));
        VX_CHECK(measured >= us - 1);
        VX_CHECK(measured < us + 1000000);
    }
}

//=============================================================================
// datetime
//=============================================================================

static bool equal(const time::datetime_fields& a, const time::datetime_fields& b)
{
    return a.year == b.year && a.month == b.month && a.day == b.day && a.hour == b.hour && a.minute == b.minute &&
        a.second == b.second && a.nanosecond == b.nanosecond && a.utc_offset_seconds == b.utc_offset_seconds;
}

VX_TEST_CASE(test_utc)
{
    struct
    {
        int64_t ns;
        time::datetime_fields expected;
    } const tests[] = {
        { 0,                                   { 1970, 1, 1, 0, 0, 0, 0, 0 }              },
        { 1,                                   { 1970, 1, 1, 0, 0, 0, 1, 0 }              },
        { -1,                                  { 1969, 12, 31, 23, 59, 59, 999999999, 0 } },
        { -1000000000,                         { 1969, 12, 31, 23, 59, 59, 0, 0 }         },
        { 951782400000000000,                  { 2000, 2, 29, 0, 0, 0, 0, 0 }             },
        { 1709210096123456789,                 { 2024, 2, 29, 12, 34, 56, 123456789, 0 }  },
        { 4107542400000000000,                 { 2100, 3, 1, 0, 0, 0, 0, 0 }              }, // not a leap year
        { std::numeric_limits<int64_t>::max(), { 2262, 4, 11, 23, 47, 16, 854775807, 0 }  },
        { std::numeric_limits<int64_t>::min(), { 1677, 9, 21, 0, 12, 43, 145224192, 0 }   },
    };

    for (const auto& t : tests)
    {
        const time::time_point p{ time::duration(t.ns) };
        time::datetime_fields f;
        VX_CHECK(time_to_datetime(p, false, f));
        VX_CHECK(equal(f, t.expected));
    }
}

VX_TEST_CASE(test_local)
{
    // whatever the time zone is, the fields and the offset must give the same time
    for (const int64_t ns : { int64_t(0), int64_t(1700000000123456789), int64_t(1720000000000000001), int64_t(-1500000000) })
    {
        const time::time_point p{ time::duration(ns) };
        time::datetime_fields f;
        VX_CHECK(time_to_datetime(p, true, f));
        VX_CHECK(time::datetime(f).to_time_point() == p);
    }

#if !defined(VX_OS_WINDOWS)

    struct
    {
        const char* zone;
        int64_t seconds;
        int32_t offset;
    } const tests[] = {
        { "UTC0",                   0,          0      },
        { "XST-5:30",               0,          19800  },
        { "XST3",                   0,          -10800 },
        { "EST5EDT,M3.2.0,M11.1.0", 1704067200, -18000 }, // January
        { "EST5EDT,M3.2.0,M11.1.0", 1719792000, -14400 }, // July
    };

    for (const auto& t : tests)
    {
        VX_CHECK(env::set("TZ", t.zone)); // must be noticed each time
        time::datetime_fields f;
        VX_CHECK(time_to_datetime(time::time_point{ time::seconds(t.seconds) }, true, f));
        VX_CHECK(f.utc_offset_seconds == t.offset);
    }
    VX_CHECK(env::unset("TZ"));

#endif
}

// To compare with a clock
static void print_info()
{
    time::datetime_fields f;
    time_to_datetime(system_time(), true, f);
    VX_MESSAGE("Local time: %04d-%02d-%02d %02d:%02d:%02d, %+d minutes from UTC", f.year, f.month, f.day, f.hour, f.minute, f.second, f.utc_offset_seconds / 60);
    VX_MESSAGE("Counter:    %lld ticks per second", static_cast<long long>(get_performance_frequency()));
}

int main()
{
    print_info();
    return VX_RUN_TESTS();
}
