#include "vertex_test/os/tools.hpp"

#include "vertex/os/condition_variable.hpp"
#include "vertex/os/time.hpp"

#include <thread>
#include <vector>

using namespace vx;
using namespace vx::os;

using condition_variable::condition_variable_data;
using condition_variable::wait_result;
using mutex::mutex_data;

struct state
{
    mutex_data m;
    condition_variable_data c;
    int waiting = 0;
    int woken = 0;
    int tickets = 0; // how many threads may go on

    state()
    {
        VX_SOFT_CHECK(mutex::create(m));
        VX_SOFT_CHECK(condition_variable::create(c));
    }

    ~state()
    {
        condition_variable::destroy(c);
        mutex::destroy(m);
    }
};

static void wait_for_ticket(state& s)
{
    mutex::lock(s.m);
    ++s.waiting;
    while (s.tickets == 0)
    {
        VX_SOFT_CHECK(condition_variable::wait(s.c, s.m));
    }
    --s.tickets;
    ++s.woken;
    mutex::unlock(s.m);
}

template <typename F>
static int get(state& s, F f)
{
    mutex::lock(s.m);
    const int value = f(s);
    mutex::unlock(s.m);
    return value;
}

static void add_tickets(state& s, int count)
{
    mutex::lock(s.m);
    s.tickets += count;
    mutex::unlock(s.m);
}

static void wait_until_woken(state& s, int count)
{
    while (get(s, [](state& x)
               { return x.woken; }) < count)
    {
        std::this_thread::yield();
    }
}

VX_TEST_CASE(test_notify)
{
    state s;
    VX_CHECK(condition_variable::get_native_handle(s.c) != nullptr);

    // nobody is waiting
    condition_variable::notify_one(s.c);
    condition_variable::notify_all(s.c);

    std::vector<std::thread> threads;
    for (int i = 0; i < 4; ++i)
    {
        threads.emplace_back(wait_for_ticket, std::ref(s));
    }

    // Each of them holds the mutex until it sleeps, so this also shows that a wait unlocks it
    while (get(s, [](state& x)
               { return x.waiting; }) < 4)
    {
        std::this_thread::yield();
    }

    add_tickets(s, 1);
    condition_variable::notify_one(s.c);
    wait_until_woken(s, 1);
    VX_CHECK(get(s, [](state& x)
                 { return x.woken; }) == 1);

    add_tickets(s, 3);
    condition_variable::notify_all(s.c);
    for (std::thread& t : threads)
    {
        t.join();
    }
    VX_CHECK(s.woken == 4 && s.tickets == 0);
}

// Passes numbers through a small queue. Any lost wakeup makes this hang.
VX_TEST_CASE(test_queue)
{
    constexpr int count = 50000;
    constexpr int capacity = 4;

    state s;
    condition_variable_data has_room;
    VX_CHECK(condition_variable::create(has_room));
    std::vector<int> queue;
    int64_t sum = 0;

    std::vector<std::thread> consumers;
    for (int i = 0; i < 3; ++i)
    {
        consumers.emplace_back([&]
            {
                for (;;)
                {
                    mutex::lock(s.m);
                    while (queue.empty())
                    {
                        condition_variable::wait(s.c, s.m);
                    }
                    const int value = queue.back();
                    queue.pop_back();
                    sum += value > 0 ? value : 0;
                    mutex::unlock(s.m);
                    condition_variable::notify_one(has_room);

                    if (value < 0)
                    {
                        return;
                    }
                } });
    }

    const auto push = [&](int value)
    {
        mutex::lock(s.m);
        while (queue.size() >= capacity)
        {
            condition_variable::wait(has_room, s.m);
        }
        queue.insert(queue.begin(), value); // so that the ones to stop are taken last
        mutex::unlock(s.m);
        condition_variable::notify_one(s.c);
    };

    for (int i = 1; i <= count; ++i)
    {
        push(i);
    }
    for (size_t i = 0; i < consumers.size(); ++i)
    {
        push(-1);
    }
    for (std::thread& t : consumers)
    {
        t.join();
    }

    VX_CHECK(sum == static_cast<int64_t>(count) * (count + 1) / 2);
    condition_variable::destroy(has_room);
}

VX_TEST_CASE(test_timeout)
{
    state s;
    mutex::lock(s.m);

    for (const int64_t ms : { -5, 0, 1, 50 })
    {
        const int64_t start = get_performance_counter();
        wait_result r = wait_result::woken;
        while (r == wait_result::woken) // it can wake without a reason
        {
            r = condition_variable::wait_for(s.c, s.m, time::milliseconds(ms));
        }
        const int64_t elapsed = (get_performance_counter() - start) * 1000 / get_performance_frequency();

        VX_CHECK(r == wait_result::timed_out);
        VX_CHECK(elapsed >= ms - 1 && elapsed < ms + 2000);
    }

    // the mutex is locked again
    bool locked = true;
    std::thread([&]
        { locked = mutex::try_lock(s.m); })
        .join();
    VX_CHECK(!locked);
    mutex::unlock(s.m);
}

VX_TEST_CASE(test_wake_before_timeout)
{
    // the longest time that there is must not overflow
    for (const time::duration d : { time::seconds(60), time::duration(INT64_MAX) })
    {
        state s;
        std::thread t([&]
            {
                mutex::lock(s.m);
                ++s.waiting;
                while (s.tickets == 0)
                {
                    VX_SOFT_CHECK(condition_variable::wait_for(s.c, s.m, d) == wait_result::woken);
                }
                mutex::unlock(s.m); });

        while (get(s, [](state& x)
                   { return x.waiting; }) == 0)
        {
            std::this_thread::yield();
        }
        add_tickets(s, 1);
        condition_variable::notify_one(s.c);
        t.join();
    }
}

int main()
{
    return VX_RUN_TESTS();
}
