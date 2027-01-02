// Speed of vx::time::get_ticks, and how late the sleep functions are. Build in Release.
//
// The first part compares ways to turn the counter of the system into nanoseconds:
//
//     counter     only reads the counter, which is the least that any of them can take
//     vx          vx::time::get_ticks, with the start and the frequency in a static of the library
//     no start    the same conversion, without a static: asks for the frequency each time
//     ratio       the version before: the start and a reduced ratio in a static
//     chrono      std::chrono::steady_clock
//     frequency   only asks for the frequency

#include <algorithm>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <vector>

#include "vertex/os/time.hpp"
#include "vertex/std/time/time.hpp"
#include "vertex_test/profiler.hpp"

using namespace vx;

//=============================================================================
// ticks
//=============================================================================

static int64_t ticks_without_start()
{
    return time::detail::counter_to_nanoseconds(os::get_performance_counter(), os::get_performance_frequency());
}

struct tick_ratio
{
    int64_t start = os::get_performance_counter();
    int64_t numerator = time::nanoseconds_per_second;
    int64_t denominator = os::get_performance_frequency();

    tick_ratio()
    {
        int64_t a = numerator;
        int64_t b = denominator;
        while (b != 0)
        {
            const int64_t rest = a % b;
            a = b;
            b = rest;
        }
        numerator /= a;
        denominator /= a;
    }
};

static int64_t ratio_ticks()
{
    static const tick_ratio ratio;
    return (os::get_performance_counter() - ratio.start) * ratio.numerator / ratio.denominator;
}

static void profile_ticks(test::profiler& prof)
{
    constexpr size_t count = 100000;

    prof.run("ticks [counter]", count, [](size_t)
        { return os::get_performance_counter(); });
    prof.run("ticks [vx]", count, [](size_t)
        { return time::get_ticks().as_nanoseconds(); });
    prof.run("ticks [no start]", count, [](size_t)
        { return ticks_without_start(); });
    prof.run("ticks [ratio]", count, [](size_t)
        { return ratio_ticks(); });
    prof.run("ticks [chrono]", count, [](size_t)
        { return std::chrono::steady_clock::now().time_since_epoch().count(); });
    prof.run("ticks [frequency]", count, [](size_t)
        { return os::get_performance_frequency(); });

    prof.run("system_time [vx]", count, [](size_t)
        { return time::system_time().time_since_epoch().as_nanoseconds(); });
}

//=============================================================================
// sleep
//=============================================================================

template <typename F>
static void print_late(const char* name, time::duration d, F sleep)
{
    std::vector<time::duration> late;
    for (int i = 0; i < 200; ++i)
    {
        const time::duration start = time::get_ticks();
        sleep(d);
        late.push_back(time::get_ticks() - start - d);
    }

    std::sort(late.begin(), late.end());
    std::printf("%-14s %8.3f ms  %10.1f  %10.1f  %10.1f\n", name, d.as_float_milliseconds(), late[100].as_float_microseconds(), late[190].as_float_microseconds(), late.back().as_float_microseconds());
}

static void profile_sleep()
{
    std::printf("\nHow late, in microseconds:\n");
    std::printf("%-14s %11s  %10s  %10s  %10s\n", "", "", "median", "95%", "worst");

    for (const time::duration d : { time::microseconds(300), time::microseconds(900), time::milliseconds(2), time::microseconds(16667) })
    {
        print_late("sleep", d, [](time::duration x)
            { time::sleep(x); });
        print_late("sleep_precise", d, [](time::duration x)
            { time::sleep_precise(x); });
    }
}

int main()
{
    test::profiler prof;
    if (!prof.start("profile_time.csv"))
    {
        return 1;
    }

    std::printf("Counter: %lld per second\n", static_cast<long long>(os::get_performance_frequency()));
    profile_ticks(prof);
    prof.summary();
    profile_sleep();
    return 0;
}
