#include "vertex_test/os/tools.hpp"

#include "vertex/os/environment.hpp"
#include "vertex/os/time.hpp"

#include <chrono>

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
// local time
//=============================================================================

VX_TEST_CASE(test_local)
{
    // whatever the time zone is, the fields and the offset must give the same time
    for (const int64_t ns : { int64_t(0), int64_t(1700000000123456789), int64_t(1720000000000000001), int64_t(-1500000000), int64_t(-1) })
    {
        const time::time_point p{ time::duration(ns) };
        time::datetime_fields f;
        VX_CHECK(time_to_local(p, f));
        VX_CHECK(time::datetime(f).is_valid());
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
        VX_CHECK(time_to_local(time::time_point{ time::seconds(t.seconds) }, f));
        VX_CHECK(f.utc_offset_seconds == t.offset);
    }
    VX_CHECK(env::unset("TZ"));

#endif
}

// To compare with a clock
static void print_info()
{
    time::datetime_fields f;
    time_to_local(system_time(), f);
    VX_MESSAGE("Local time: %04d-%02d-%02d %02d:%02d:%02d, %+d minutes from UTC", f.year, f.month, f.day, f.hour, f.minute, f.second, f.utc_offset_seconds / 60);
    VX_MESSAGE("Counter:    %lld ticks per second", static_cast<long long>(get_performance_frequency()));
}

int main()
{
    print_info();
    return VX_RUN_TESTS();
}
