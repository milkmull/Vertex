#include "vertex_test/os/tools.hpp"

#include "vertex/os/this_thread.hpp"
#include "vertex/os/thread.hpp"

#include <atomic>
#include <thread> // yield

using namespace vx;
using namespace vx::os;

struct shared
{
    std::atomic<bool> release{ false };
    std::atomic<bool> finished{ false };
    thread_id id = invalid_thread_id;
};

static thread::thread_return VX_THREAD_CALL entry(void* arg)
{
    shared& s = *static_cast<shared*>(arg);
    while (!s.release)
    {
        std::this_thread::yield();
    }

    s.id = this_thread::get_id();
    s.finished = true;
    return 0;
}

VX_TEST_CASE(test_empty)
{
    const thread::thread_data t;
    VX_CHECK(!thread::is_joinable(t));
    VX_CHECK(thread::get_id(t) == invalid_thread_id);
    VX_CHECK(!is_valid_thread_id(thread::get_id(t)));
}

VX_TEST_CASE(test_join)
{
    shared s;
    thread::thread_data t;
    VX_CHECK(thread::create(t, entry, &s));

    const thread_id id = thread::get_id(t);
    VX_CHECK(thread::is_joinable(t));
    VX_CHECK(is_valid_thread_id(id) && !thread::equal(id, this_thread::get_id()));
    VX_CHECK(!thread::is_current(t));
    VX_CHECK(!s.finished);

    s.release = true;
    VX_CHECK(thread::join(t));
    VX_CHECK(s.finished);
    VX_CHECK(s.id == id); // both sides agree
    VX_CHECK(!thread::is_joinable(t) && thread::get_id(t) == invalid_thread_id);

    // can be used again
    VX_CHECK(thread::create(t, entry, &s));
    VX_CHECK(thread::join(t));
}

VX_TEST_CASE(test_detach)
{
    static shared s; // can outlive this function
    thread::thread_data t;
    VX_CHECK(thread::create(t, entry, &s));
    VX_CHECK(thread::detach(t));
    VX_CHECK(!thread::is_joinable(t));

    s.release = true;
    while (!s.finished)
    {
        std::this_thread::yield();
    }
}

VX_TEST_CASE(test_ids)
{
    constexpr int count = 8;
    shared s[count];
    thread::thread_data t[count];

    for (int i = 0; i < count; ++i)
    {
        VX_CHECK(thread::create(t[i], entry, &s[i]));
    }

    // all of them are running, so no id can be used twice
    for (int i = 0; i < count; ++i)
    {
        for (int j = 0; j < i; ++j)
        {
            VX_SOFT_CHECK(thread::get_id(t[i]) != thread::get_id(t[j]));
        }
    }

    for (int i = 0; i < count; ++i)
    {
        s[i].release = true;
        VX_CHECK(thread::join(t[i]));
    }

    VX_CHECK(this_thread::get_id() == this_thread::get_id());
    VX_CHECK(is_valid_thread_id(this_thread::get_id()));
}

int main()
{
    return VX_RUN_TESTS();
}
