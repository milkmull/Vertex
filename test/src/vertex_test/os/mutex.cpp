#include "vertex_test/os/tools.hpp"

#include "vertex/os/mutex.hpp"

#include <thread>
#include <vector>

using namespace vx;
using namespace vx::os;

// Runs f in another thread, and waits for it
template <typename F>
static void in_other_thread(F&& f)
{
    std::thread t(f);
    t.join();
}

// A race here is also found by ThreadSanitizer
template <typename Data, typename Lock, typename Unlock>
static int count_with_threads(Data& m, Lock lock, Unlock unlock)
{
    int value = 0;
    std::vector<std::thread> threads;

    for (int i = 0; i < 4; ++i)
    {
        threads.emplace_back([&]
            {
                for (int j = 0; j < 20000; ++j)
                {
                    lock(m);
                    ++value;
                    unlock(m);
                } });
    }
    for (std::thread& t : threads)
    {
        t.join();
    }

    return value;
}

VX_TEST_CASE(test_mutex)
{
    mutex::mutex_data m;
    VX_CHECK(mutex::create(m));
    VX_CHECK(mutex::get_native_handle(m) != nullptr);

    bool locked = true;
    const auto try_in_other_thread = [&]
    {
        in_other_thread([&]
            {
                locked = mutex::try_lock(m);
                if (locked)
                {
                    mutex::unlock(m);
                } });
        return locked;
    };

    VX_CHECK(mutex::lock(m));
    VX_CHECK(!try_in_other_thread());
    mutex::unlock(m);
    VX_CHECK(try_in_other_thread());

    VX_CHECK(mutex::try_lock(m));
    VX_CHECK(!try_in_other_thread());
    mutex::unlock(m);

    VX_CHECK(count_with_threads(m, [](mutex::mutex_data& x)
                 { mutex::lock(x); }, mutex::unlock) == 80000);
    mutex::destroy(m);
}

VX_TEST_CASE(test_recursive_mutex)
{
    recursive_mutex::recursive_mutex_data m;
    VX_CHECK(recursive_mutex::create(m));
    VX_CHECK(recursive_mutex::get_native_handle(m) != nullptr);

    bool locked = true;
    const auto try_in_other_thread = [&]
    {
        in_other_thread([&]
            {
                locked = recursive_mutex::try_lock(m);
                if (locked)
                {
                    recursive_mutex::unlock(m);
                } });
        return locked;
    };

    // only free once every lock is undone
    VX_CHECK(recursive_mutex::lock(m));
    VX_CHECK(recursive_mutex::lock(m));
    VX_CHECK(recursive_mutex::try_lock(m));
    VX_CHECK(!try_in_other_thread());
    recursive_mutex::unlock(m);
    recursive_mutex::unlock(m);
    VX_CHECK(!try_in_other_thread());
    recursive_mutex::unlock(m);
    VX_CHECK(try_in_other_thread());

    const auto lock_twice = [](recursive_mutex::recursive_mutex_data& x)
    {
        recursive_mutex::lock(x);
        recursive_mutex::lock(x);
    };
    const auto unlock_twice = [](recursive_mutex::recursive_mutex_data& x)
    {
        recursive_mutex::unlock(x);
        recursive_mutex::unlock(x);
    };
    VX_CHECK(count_with_threads(m, lock_twice, unlock_twice) == 80000);
    recursive_mutex::destroy(m);
}

int main()
{
    return VX_RUN_TESTS();
}
