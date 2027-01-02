#include "vertex_test/os/process_tools.hpp"

#include "vertex/os/environment.hpp"
#include "vertex/os/filesystem.hpp"

#include <algorithm>

using namespace vx;
using namespace vx::os;

//=============================================================================
// arguments
//=============================================================================

static bool passes(strings args)
{
    args.insert(args.begin(), N("arguments"));
    command c(args);
    const result r = run(c);
    args.erase(args.begin());
    return r.code == exit_success && split(r.out) == args;
}

VX_TEST_CASE(test_arguments)
{
    VX_CHECK(passes({}));
    VX_CHECK(passes({ N("a") }));
    VX_CHECK(passes({ N("a"), N("b"), N("c") }));

    // everything that matters to the quoting on Windows, alone and next to others
    const strings special = {
        N(""),
        N(" "),
        N("a b"),
        N(" a "),
        N("a\tb"),
        N("a\nb"),
        N("\""),
        N("\"\""),
        N("\"a\""),
        N("a\"b"),
        N("a\" b"),
        N("\\"),
        N("\\\\"),
        N("a\\"),
        N("a b\\"),
        N("a b\\\\"),
        N("a\\b"),
        N("a\\\\b c"),
        N("\\\""),
        N("\\\\\""),
        N("a\\\"b"),
        N("a\\\\\" b\\"),
        N("C:\\Program Files\\"),
        N("'a'"),
        N("$HOME %PATH% ^ & | > < * ? ;"),
        N("\u00E9\u4E2D"),
    };

    for (const native_string& s : special)
    {
        VX_SOFT_CHECK(passes({ s }));
        VX_SOFT_CHECK(passes({ N("before"), s, N("after") }));
    }
    VX_CHECK(passes(special));
}

VX_TEST_CASE(test_long_arguments)
{
    VX_CHECK(passes({ native_string(5000, N('x')), N("y") }));
    VX_CHECK(passes({ native_string(5000, N('"')) }));

#if defined(VX_OS_WINDOWS)
    command c({ N("arguments"), native_string(40000, N('x')) });
    process::process_data p;
    VX_CHECK(process::spawn(p, c.get()) == err::size_error);
#endif
}

//=============================================================================
// environment and directory
//=============================================================================

static bool contains(const strings& list, const native_string& s)
{
    return std::find(list.begin(), list.end(), s) != list.end();
}

VX_TEST_CASE(test_environment)
{
    VX_CHECK(env::set(N("VX_TEST_PARENT"), N("1")));

    {
        command c({ N("environment") });
        VX_CHECK(contains(split(run(c).out), N("VX_TEST_PARENT=1"))); // inherited
    }

    std::vector<native_cstring> entries = { N("VX_TEST_CHILD_ONLY=a b"), N("VX_TEST_EMPTY=") };
#if defined(VX_OS_WINDOWS)
    // some DLLs can't be loaded without it
    native_char root[512] = L"SystemRoot=";
    size_t length = 0;
    VX_CHECK(env::get(L"SystemRoot", root + 11, 500, length));
    entries.push_back(root);
#endif
    entries.push_back(nullptr);

    void* buffer[200];
    size_t size = 0;
    command c({ N("environment") });
    VX_CHECK(env::make_block(entries.data(), buffer, sizeof(buffer), size, c.config.environment));

    const strings list = split(run(c).out);
    VX_CHECK(contains(list, N("VX_TEST_CHILD_ONLY=a b")));
    VX_CHECK(contains(list, N("VX_TEST_EMPTY=")));
    VX_CHECK(!contains(list, N("VX_TEST_PARENT=1")));

    VX_CHECK(env::unset(N("VX_TEST_PARENT")));
}

static native_string canonical(native_cstring p)
{
    native_char buffer[2048];
    const auto size = fs::canonical(p, buffer, 2048);
    VX_SOFT_CHECK(size.has_value());
    return size.has_value() ? native_string(buffer) : native_string();
}

VX_TEST_CASE(test_directory)
{
    command c({ N("directory") });
    strings list = split(run(c).out);
    VX_CHECK(list.size() == 1 && canonical(list[0].c_str()) == canonical(N(".")));

    c.config.working_directory = N("..");
    list = split(run(c).out);
    VX_CHECK(list.size() == 1 && canonical(list[0].c_str()) == canonical(N("..")));
}

//=============================================================================
// streams
//=============================================================================

VX_TEST_CASE(test_streams)
{
    command copy({ N("copy") });
    VX_CHECK(run(copy).out.empty());

    command again({ N("copy") });
    const std::string text(1000000, 'x');
    VX_CHECK(run(again, text).out == text);
}

VX_TEST_CASE(test_separate_streams)
{
    pipe_handles out;
    pipe_handles err;
    VX_CHECK(create_pipe(out) && create_pipe(err));

    command c({ N("both") });
    c.config.stdout_handle = out.write;
    c.config.stderr_handle = err.write;

    process::process_data p;
    VX_CHECK(process::spawn(p, c.get()));
    close_handle(out.write);
    close_handle(err.write);
    VX_CHECK(read_all(out.read) == "to out");
    VX_CHECK(read_all(err.read) == "to err");
    close_handle(out.read);
    close_handle(err.read);
    VX_CHECK(process::join(p));
    process::close(p);

    // one handle can be used for both
    VX_CHECK(create_pipe(out));
    c.config.stdout_handle = out.write;
    c.config.stderr_handle = out.write;
    VX_CHECK(process::spawn(p, c.get()));
    close_handle(out.write);
    VX_CHECK(read_all(out.read) == "to outto err");
    close_handle(out.read);
    VX_CHECK(process::join(p));
    process::close(p);
}

//=============================================================================
// life of a process
//=============================================================================

// Returns once the child runs
static bool spawn_sleeping(process::process_data& p, pipe_handles& out)
{
    VX_SOFT_CHECK(create_pipe(out));
    command c({ N("sleep") });
    c.config.stdout_handle = out.write;
    const bool started = static_cast<bool>(process::spawn(p, c.get()));
    close_handle(out.write);

    uint8_t byte;
    return started && read(out.read, &byte, 1).bytes == 1;
}

VX_TEST_CASE(test_kill)
{
    for (const bool force : { true, false })
    {
        process::process_data p;
        pipe_handles out;
        VX_CHECK(process::get_pid(p) == invalid_process_id);
        VX_CHECK(spawn_sleeping(p, out));
        VX_CHECK(is_valid_process_id(process::get_pid(p)));
        VX_CHECK(process::is_alive(p) && !process::is_complete(p));
        VX_CHECK(process::wait(p, false) == process::wait_result::running);

        exit_code code = exit_success;
        VX_CHECK(!process::get_exit_code(p, code)); // not known yet

        VX_CHECK(process::kill(p, force));
        VX_CHECK(process::join(p));
        VX_CHECK(process::is_complete(p) && !process::is_alive(p));
        VX_CHECK(process::join(p));        // again
        VX_CHECK(process::kill(p, force)); // already ended, so there is nothing to do

        VX_CHECK(process::get_exit_code(p, code));
#if defined(VX_OS_WINDOWS)
        VX_CHECK(code == 1);
#else
        VX_CHECK(code == 128 + (force ? 9 : 15)); // SIGKILL, SIGTERM
#endif

        process::close(p);
        VX_CHECK(process::get_pid(p) == invalid_process_id);
        process::close(p); // does nothing
        close_handle(out.read);
    }
}

VX_TEST_CASE(test_id)
{
    pipe_handles out;
    VX_CHECK(create_pipe(out));
    command c({ N("id") });
    c.config.stdout_handle = out.write;

    process::process_data p;
    VX_CHECK(process::spawn(p, c.get()));
    close_handle(out.write);
    const std::string id = std::to_string(process::get_pid(p));
    VX_CHECK(split(read_all(out.read)) == strings{ native_string(id.begin(), id.end()) });
    close_handle(out.read);
    VX_CHECK(process::join(p));
    process::close(p);
}

VX_TEST_CASE(test_handles_are_not_inherited)
{
    // If the child also got the write end, this read would wait until the child is done
    pipe_handles other;
    VX_CHECK(create_pipe(other));

    process::process_data p;
    pipe_handles out;
    VX_CHECK(spawn_sleeping(p, out));
    close_handle(other.write);
    VX_CHECK(read_all(other.read).empty());
    VX_CHECK(process::is_alive(p));

    VX_CHECK(process::kill(p, true));
    VX_CHECK(process::join(p));
    process::close(p);
    close_handle(out.read);
    close_handle(other.read);
}

//=============================================================================
// errors
//=============================================================================

#if defined(VX_OS_LINUX)

static int count_open_handles()
{
    fs::directory_data d;
    fs::directory_entry entry;
    VX_SOFT_CHECK(fs::open_directory(d, "/proc/self/fd"));
    int count = 0;
    while (fs::read_directory(d, entry).value())
    {
        ++count;
    }
    fs::close_directory(d);
    return count;
}

#endif

VX_TEST_CASE(test_errors)
{
#if defined(VX_OS_LINUX)
    const int before = count_open_handles();
#endif

    process::process_data p;
    command c({});

    for (const native_cstring missing : { N("vx_no_such_program"), N("./vx_no_such_program") })
    {
        c.args = { missing };
        VX_CHECK(process::spawn(p, c.get()) == err::resource_not_found);
        VX_CHECK(process::get_pid(p) == invalid_process_id);
    }

    command bad_directory({ N("directory") });
    bad_directory.config.working_directory = N("vx_no_such_directory");
    VX_CHECK(!process::spawn(p, bad_directory.get()));
    VX_CHECK(process::get_pid(p) == invalid_process_id);

#if defined(VX_OS_WINDOWS)
    // These go through cmd.exe, where the quoting is not enough
    for (const native_cstring batch : { L"a.bat", L"a.CMD", L"a.bat. ", L"" })
    {
        c.args = { batch };
        VX_CHECK(process::spawn(p, c.get()) == err::invalid_argument);
    }
#else
    // not executable
    write_file("vx_test_process.tmp", "text");
    c.args = { "./vx_test_process.tmp" };
    VX_CHECK(process::spawn(p, c.get()) == err::permission_denied);
    std::remove("vx_test_process.tmp");

    // found with PATH
    c.args = { "sh", "-c", "exit 3" };
    VX_CHECK(run(c).code == 3);
#endif

#if defined(VX_OS_LINUX)
    VX_CHECK(count_open_handles() == before);
#endif
}

int main()
{
    return VX_RUN_TESTS();
}
