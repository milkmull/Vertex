// Run by the process tests. The first argument says what to do, and the result goes to the
// standard output, or is the exit code.

#include "vertex_test/os/tools.hpp"

#include "vertex/os/environment.hpp"
#include "vertex/os/filesystem.hpp"
#include "vertex/os/this_process.hpp"
#include "vertex/os/time.hpp"

#include <cstdlib>
#include <vector>

#if defined(VX_OS_WINDOWS)
    #define NOMINMAX
    #define WIN32_LEAN_AND_MEAN
    #include <windows.h>

    #include <shellapi.h> // CommandLineToArgvW
#endif

using namespace vx;
using namespace vx::os;

// Includes the terminator, which separates it from the next one
static void print(const native_string& s)
{
    write_out(reinterpret_cast<const uint8_t*>(s.c_str()), (s.size() + 1) * sizeof(native_char));
}

static void clean_up()
{
    print(N("cleaned up"));
}

static int to_int(const native_string& s)
{
    int value = 0;
    for (const native_char c : s)
    {
        value = value * 10 + (c - N('0'));
    }
    return value;
}

static exit_code run(const std::vector<native_string>& args)
{
    const native_string command = args.size() > 1 ? args[1] : native_string();

    if (command == N("arguments"))
    {
        for (size_t i = 2; i < args.size(); ++i)
        {
            print(args[i]);
        }
        return exit_success;
    }
    if (command == N("environment"))
    {
        env::entry_iterator it;
        env::open_entries(it);
        while (const native_cstring entry = env::next_entry(it))
        {
            print(entry);
        }
        env::close_entries(it);
        return exit_success;
    }
    if (command == N("directory"))
    {
        native_char buffer[4096];
        fs::current_directory(buffer, 4096);
        print(buffer);
        return exit_success;
    }
    if (command == N("id"))
    {
        const std::string id = std::to_string(this_process::get_pid());
        print(native_string(id.begin(), id.end()));
        return exit_success;
    }
    if (command == N("copy")) // the input to the output
    {
        return write_all(get_stream_handle(stream::out), read_all(get_stream_handle(stream::in))) ? exit_success : exit_failure;
    }
    if (command == N("both"))
    {
        write_all(get_stream_handle(stream::out), "to out");
        write_all(get_stream_handle(stream::err), "to err");
        return exit_success;
    }
    if (command == N("sleep"))
    {
        print(N("ready"));
        os::sleep(time::seconds(20));
        return exit_success;
    }

    std::atexit(clean_up);

    if (command == N("return"))
    {
        return to_int(args[2]);
    }
    if (command == N("exit"))
    {
        this_process::exit(to_int(args[2]));
    }
    if (command == N("exit_now"))
    {
        this_process::exit_now(to_int(args[2]));
    }
    if (command == N("abort"))
    {
#if defined(VX_OS_WINDOWS)
        ::_set_abort_behavior(0, _WRITE_ABORT_MSG | _CALL_REPORTFAULT); // no dialog
#endif
        this_process::abort();
    }

    return 99;
}

#if defined(VX_OS_WINDOWS)

int main()
{
    // main only gets the arguments in the code page of the system
    int count = 0;
    wchar_t** const args = ::CommandLineToArgvW(::GetCommandLineW(), &count);
    return run(std::vector<native_string>(args, args + count));
}

#else

int main(int argc, char** argv)
{
    return run(std::vector<native_string>(argv, argv + argc));
}

#endif
