#include "vertex_test/test.hpp"

#include "vertex/std/time/time.hpp"
#include "vertex/std/time/timer.hpp"

#include <algorithm>
#include <atomic>
#include <cstdint>
#include <thread>
#include <vector>

using namespace vx::time;

// The time that get_ticks can have here, if it starts at zero
static bool is_near_start(duration t)
{
#if defined(VX_TICKS_FROM_ZERO)
    return !t.is_negative() && t < seconds(60);
#else
    return !t.is_negative();
#endif
}

// Must stay the first test: only the first call sets the start
VX_TEST_CASE(test_first_ticks)
{
    std::atomic<bool> go{ false };
    std::atomic<int> wrong{ 0 };
    std::vector<std::thread> threads;

    for (int i = 0; i < 8; ++i)
    {
        threads.emplace_back([&]
            {
                while (!go)
                {
                }
                for (int j = 0; j < 1000; ++j)
                {
                    const duration t = get_ticks();
                    wrong += !is_near_start(t);
                } });
    }

    go = true;
    for (std::thread& t : threads)
    {
        t.join();
    }
    VX_CHECK(wrong == 0);
}

VX_TEST_CASE(test_ticks)
{
    duration last = get_ticks();
    VX_CHECK(is_near_start(last));

    for (int i = 0; i < 100000; ++i)
    {
        const duration now = get_ticks();
        VX_CHECK(now >= last);
        last = now;
    }

    // has the right unit
    const duration start = get_ticks();
    vx::time::sleep(milliseconds(50));
    const duration elapsed = get_ticks() - start;
    VX_CHECK(elapsed >= milliseconds(49) && elapsed < milliseconds(1000));
}

// Only one of the frequencies is used on each system, so test the others here
VX_TEST_CASE(test_counter_to_nanoseconds)
{
    using vx::time::detail::counter_to_nanoseconds;

    for (const int64_t frequency : { 1000ll, 1000000ll, 3579545ll, 10000000ll, 24000000ll, 1000000000ll, 3000000000ll })
    {
        VX_CHECK(counter_to_nanoseconds(0, frequency) == 0);
        VX_CHECK(counter_to_nanoseconds(frequency, frequency) == 1000000000);
        VX_CHECK(counter_to_nanoseconds(frequency / 2, frequency) / 1000 == 500000 - (frequency % 2));

        // 50 years
        const int64_t seconds = 1577880000;
        VX_CHECK(counter_to_nanoseconds(seconds * frequency, frequency) == seconds * 1000000000);
    }

    VX_CHECK(counter_to_nanoseconds(123456789, 1000000000) == 123456789);
    VX_CHECK(counter_to_nanoseconds(123456789, 10000000) == 12345678900);
    VX_CHECK(counter_to_nanoseconds(7, 24000000) == 291); // rounds down
}

VX_TEST_CASE(test_to_local)
{
    const time_point now = system_time();
    const auto local = to_local(now);
    VX_CHECK(local.has_value());
    VX_CHECK(local.value().is_valid());
    VX_CHECK(local.value().to_time_point() == now);
    VX_CHECK(local.value() == to_utc(now)); // the same instant
}

VX_TEST_CASE(test_sleep_precise)
{
    for (const duration d : { microseconds(50), microseconds(900), milliseconds(3), milliseconds(16) })
    {
        std::vector<duration> late;
        for (int i = 0; i < 30; ++i)
        {
            const duration start = get_ticks();
            sleep_precise(d);
            late.push_back(get_ticks() - start - d);
            VX_CHECK(!late.back().is_negative()); // never early
        }

        // the median, because a busy system can delay any one of them
        std::sort(late.begin(), late.end());
        VX_MESSAGE("  %6lld us: late by %.1f us", static_cast<long long>(d.as_microseconds()), late[15].as_float_microseconds());
        VX_CHECK(late[15] < microseconds(500));
    }

    const duration start = get_ticks();
    sleep_precise(duration(0));
    sleep_precise(seconds(-5));
    VX_CHECK(get_ticks() - start < milliseconds(500));
}

VX_TEST_CASE(test_timer)
{
    timer t;
    VX_CHECK(!t.is_running() && t.elapsed().is_zero());
    t.stop();
    VX_CHECK(t.elapsed().is_zero());

    t.start();
    VX_CHECK(t.is_running());
    sleep_precise(milliseconds(5));
    VX_CHECK(t.elapsed() >= milliseconds(5));

    t.stop();
    VX_CHECK(!t.is_running());
    const duration stopped = t.elapsed();
    VX_CHECK(stopped >= milliseconds(5));
    sleep_precise(milliseconds(2));
    VX_CHECK(t.elapsed() == stopped);
    t.stop();
    VX_CHECK(t.elapsed() == stopped);

    t.start();
    VX_CHECK(t.elapsed() < stopped + milliseconds(500));

    // the parts add up to the whole
    timer whole;
    timer part;
    part.start();
    whole.start();
    duration sum;
    for (int i = 0; i < 1000; ++i)
    {
        sum += part.restart();
    }
    const duration total = whole.elapsed();
    VX_CHECK(part.is_running());
    VX_CHECK(sum <= total + milliseconds(50) && total <= sum + milliseconds(50));
}

int main(int argc, char** argv)
{
    return VX_RUN_TESTS(argc, argv);
}
