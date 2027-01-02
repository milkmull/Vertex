#include "vertex_test/test.hpp"

#include "vertex/os/entropy.hpp"
#include "vertex/os/environment.hpp"
#include "vertex/os/error_format.hpp"
#include "vertex/os/heap.hpp"
#include "vertex/os/io.hpp"
#include "vertex/os/locale.hpp"
#include "vertex/os/mutex.hpp"
#include "vertex/os/pipe.hpp"
#include "vertex/os/process.hpp"
#include "vertex/os/shared_library.hpp"
#include "vertex/os/stream.hpp"
#include "vertex/os/system_info.hpp"
#include "vertex/os/this_process.hpp"
#include "vertex/os/this_thread.hpp"
#include "vertex/os/thread.hpp"
#include "vertex/os/time.hpp"

#include <cstdio>
#include <cstdlib>
#include <cstring>

#if !defined(VX_OS_WINDOWS)
    #include <signal.h>
    #include <sys/wait.h>
    #include <unistd.h>
#endif

using namespace vx;

// One short pass over each part of os, to check that it links and basically works.
// This is not a replacement for real tests of each header.

#define NATIVE(x) VX_OS_NATIVE_LITERAL(x)

VX_TEST_CASE(os_heap)
{
    unsigned char* p = static_cast<unsigned char*>(os::heap::allocate(16));
    VX_CHECK(p != nullptr);
    std::memset(p, 0x5A, 16);

    p = static_cast<unsigned char*>(os::heap::reallocate(p, 16, 4096));
    VX_CHECK(p != nullptr);
    VX_CHECK(p[0] == 0x5A && p[15] == 0x5A);

    os::heap::deallocate(p, 4096);
}

VX_TEST_CASE(os_error)
{
    os::native_char text[128];
    VX_CHECK(os::format_error(2, text, 128) != 0); // ENOENT, ERROR_FILE_NOT_FOUND
    VX_CHECK(os::to_error_code(2) == err::resource_not_found);
}

VX_TEST_CASE(os_environment)
{
    const os::native_cstring name = NATIVE("VX_TEST_SMOKE");
    os::native_char buffer[8];
    size_t length = 0;

    VX_CHECK(os::env::set(name, NATIVE("abc")));
    VX_CHECK(os::env::get(name, buffer, 8, length));
    VX_CHECK(length == 3 && buffer[0] == NATIVE('a') && buffer[3] == 0);

    VX_CHECK(os::env::get(name, buffer, 2, length) == err::size_error);
    VX_CHECK(length == 3);

    VX_CHECK(os::env::unset(name));
    VX_CHECK(!os::env::get(name, buffer, 8, length));
}

VX_TEST_CASE(os_pipe)
{
    os::pipe_handles p;
    VX_CHECK(os::create_pipe(p));

    const uint8_t sent[] = { 1, 2, 3, 4 };
    uint8_t received[5] = {};
    VX_CHECK(os::write(p.write, sent, 4).bytes == 4);
    os::close_handle(p.write);

    const os::rw_result r = os::read(p.read, received, 5);
    os::close_handle(p.read);
    VX_CHECK(r.bytes == 4);
    VX_CHECK(r.err == err::eof);
    VX_CHECK(std::memcmp(sent, received, 4) == 0);
}

VX_TEST_CASE(os_file)
{
    const os::native_cstring path = NATIVE("vx_test_smoke.tmp");
    const uint8_t sent[] = { 'v', 'x' };
    uint8_t received[2] = {};
    uint64_t size = 0;
    os::native_handle h = os::invalid_handle();

    VX_CHECK(os::open(h, path, os::rw_mode::read_write_create));
    VX_CHECK(os::write(h, sent, 2).bytes == 2);
    VX_CHECK(os::file_size(h, size) && size == 2);
    VX_CHECK(os::seek(h, 0, os::stream_position::begin));
    VX_CHECK(os::read(h, received, 2).bytes == 2);
    VX_CHECK(std::memcmp(sent, received, 2) == 0);
    VX_CHECK(os::truncate(h, 1));
    VX_CHECK(os::file_size(h, size) && size == 1);
    os::close(h);
    std::remove("vx_test_smoke.tmp");

    const auto missing = os::open(h, NATIVE("vx_test_no_such_file"), os::rw_mode::read);
    VX_CHECK(missing == err::resource_not_found);
}

struct counter
{
    os::mutex::mutex_data mutex;
    int value = 0;
};

static os::thread::thread_return VX_THREAD_CALL add_many(void* arg)
{
    counter& c = *static_cast<counter*>(arg);
    for (int i = 0; i < 10000; ++i)
    {
        os::mutex::lock(c.mutex);
        ++c.value;
        os::mutex::unlock(c.mutex);
    }
    return 0;
}

VX_TEST_CASE(os_thread_and_mutex)
{
    counter c;
    VX_CHECK(os::mutex::create(c.mutex));

    os::thread::thread_data threads[4];
    for (auto& t : threads)
    {
        VX_CHECK(os::thread::create(t, add_many, &c));
        VX_CHECK(os::thread::is_joinable(t) && !os::thread::is_current(t));
    }
    for (auto& t : threads)
    {
        VX_CHECK(os::thread::join(t));
        VX_CHECK(!os::thread::is_joinable(t));
    }

    VX_CHECK(c.value == 40000);
    os::mutex::destroy(c.mutex);

    os::recursive_mutex::recursive_mutex_data r;
    VX_CHECK(os::recursive_mutex::create(r));
    VX_CHECK(os::recursive_mutex::lock(r));
    VX_CHECK(os::recursive_mutex::try_lock(r));
    os::recursive_mutex::unlock(r);
    os::recursive_mutex::unlock(r);
    os::recursive_mutex::destroy(r);
}

VX_TEST_CASE(os_time)
{
    const int64_t start = os::get_performance_counter();
    os::sleep(time::milliseconds(20));
    const int64_t ticks = os::get_performance_counter() - start;
    VX_CHECK(ticks * 1000 / os::get_performance_frequency() >= 15);

    time::datetime_fields f;
    VX_CHECK(os::time_to_datetime(time::time_point{}, false, f));
    VX_CHECK(f.year == 1970 && f.month == 1 && f.day == 1 && f.hour == 0);
    VX_CHECK(os::system_time() > time::time_point{});
}

VX_TEST_CASE(os_locale)
{
    os::locale::locale_info info[4];
    size_t count = 0;
    VX_CHECK(os::locale::get_preferred(info, 4, count));
    VX_CHECK(count <= 4);

#if !defined(VX_OS_WINDOWS)
    VX_CHECK(os::env::set("LC_ALL", "sr_RS.UTF-8@latin"));
    VX_CHECK(os::env::set("LANGUAGE", "zh_Hant_TW:e1"));
    VX_CHECK(os::locale::get_preferred(info, 4, count));
    VX_CHECK(count == 2); // "e1" is not a language
    VX_CHECK(std::strcmp(info[0].language, "zh") == 0);
    VX_CHECK(std::strcmp(info[0].script, "Hant") == 0);
    VX_CHECK(std::strcmp(info[0].region, "TW") == 0);
    VX_CHECK(std::strcmp(info[1].language, "sr") == 0);
    VX_CHECK(std::strcmp(info[1].script, "Latn") == 0);
#endif
}

VX_TEST_CASE(os_entropy)
{
    uint8_t a[1000] = {};
    uint8_t b[1000] = {};
    VX_CHECK(os::get_entropy(a, sizeof(a)));
    VX_CHECK(os::get_entropy(b, sizeof(b)));
    VX_CHECK(std::memcmp(a, b, sizeof(a)) != 0);
    VX_CHECK(a[999] != 0 || a[998] != 0 || a[997] != 0 || a[996] != 0);
    VX_CHECK(os::get_entropy(a, 0));
}

VX_TEST_CASE(os_shared_library)
{
    os::shared_library::native_handle h;
    VX_CHECK(os::shared_library::load(h, NATIVE(VX_TEST_LIBRARY)));

    using add_t = int (*)(int, int);
    const add_t add = reinterpret_cast<add_t>(os::shared_library::get_symbol(h, "add"));
    VX_CHECK(add != nullptr && add(2, 3) == 5);
    VX_CHECK(os::shared_library::get_symbol(h, "no_such_symbol") == nullptr);
    os::shared_library::free(h);

    VX_CHECK(os::shared_library::load(h, NATIVE("vx_no_such_library")) == err::resource_not_found);
    VX_CHECK(!os::shared_library::is_valid_handle(h));
}

VX_TEST_CASE(os_system_info)
{
    os::version v{};
    VX_CHECK(os::get_version(v));
    VX_CHECK(v.major != 0);
    VX_CHECK(os::get_processor_count() >= 1);

    const size_t page = os::get_page_size();
    VX_CHECK(page >= 4096 && (page & (page - 1)) == 0);
}

VX_TEST_CASE(os_this)
{
    VX_CHECK(os::this_process::get_pid() != os::invalid_process_id);
    VX_CHECK(os::this_thread::get_id() != os::invalid_thread_id);
}

#if !defined(VX_OS_WINDOWS)

static void write_marker()
{
    const ssize_t n = ::write(3, "x", 1);
    static_cast<void>(n);
}

// Runs end in a child process. Gets its wait status, and if it ran the atexit handlers.
static void run_and_end(void (*end)(), int& status, bool& cleaned_up)
{
    int fds[2];
    VX_CHECK(::pipe(fds) == 0);

    const pid_t pid = ::fork();
    if (pid == 0)
    {
        ::dup2(fds[1], 3);
        std::atexit(write_marker);
        end();
    }

    ::close(fds[1]);
    char c;
    cleaned_up = ::read(fds[0], &c, 1) == 1;
    ::close(fds[0]);
    VX_CHECK(::waitpid(pid, &status, 0) == pid);
}

VX_TEST_CASE(os_exit)
{
    int status = 0;
    bool cleaned_up = false;

    run_and_end([]
        { os::this_process::exit(os::exit_failure); }, status, cleaned_up);
    VX_CHECK(WIFEXITED(status) && WEXITSTATUS(status) == 1 && cleaned_up);

    run_and_end([]
        { os::this_process::exit_now(5); }, status, cleaned_up);
    VX_CHECK(WIFEXITED(status) && WEXITSTATUS(status) == 5 && !cleaned_up);

    run_and_end([]
        { os::this_process::abort(); }, status, cleaned_up);
    VX_CHECK(WIFSIGNALED(status) && WTERMSIG(status) == SIGABRT && !cleaned_up);
}

VX_TEST_CASE(os_process)
{
    const char* const args[] = { "/bin/sh", "-c", "exit 7", nullptr };
    os::process::config cfg;
    cfg.args = args;

    os::process::process_data p;
    os::exit_code code = os::exit_success;
    VX_CHECK(os::process::spawn(p, cfg));
    VX_CHECK(os::process::get_pid(p) != os::invalid_process_id);
    VX_CHECK(os::process::join(p));
    VX_CHECK(os::process::get_exit_code(p, code) && code == 7);
    os::process::close(p);
    VX_CHECK(os::process::get_pid(p) == os::invalid_process_id);
}

#endif

int main()
{
    return VX_RUN_TESTS();
}
