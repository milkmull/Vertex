#include "vertex_test/os/tools.hpp"

#include "vertex/os/handle.hpp"
#include "vertex/os/pipe.hpp"

#include <thread>

#if !defined(VX_OS_WINDOWS)
    #include <signal.h>
#endif

using namespace vx;
using namespace vx::os;

VX_TEST_CASE(test_handle)
{
    native_handle h;
    initialize_handle(h);
    VX_CHECK(h == invalid_handle() && !is_valid_handle(h));

    for (const stream s : { stream::in, stream::out, stream::err })
    {
        VX_CHECK(is_valid_handle(get_stream_handle(s)));
    }
}

VX_TEST_CASE(test_pipe)
{
    pipe_handles p;
    VX_CHECK(!is_valid_handle(p.read) && !is_valid_handle(p.write));
    VX_CHECK(create_pipe(p));
    VX_CHECK(is_valid_handle(p.read) && is_valid_handle(p.write) && p.read != p.write);

    VX_CHECK(write_all(p.write, "hello"));

    uint8_t buffer[8] = {};
    rw_result r = read(p.read, buffer, 2);
    VX_CHECK(r.bytes == 2 && !r.err && buffer[0] == 'h' && buffer[1] == 'e' && buffer[2] == 0);

    r = read(p.read, buffer, 0);
    VX_CHECK(r.bytes == 0 && !r.err);

    // gets what is left, and reports why there is no more
    close_handle(p.write);
    r = read(p.read, buffer, 8);
    VX_CHECK(r.bytes == 3 && r.err == err::eof && buffer[2] == 'o');
    r = read(p.read, buffer, 8);
    VX_CHECK(r.bytes == 0 && r.err == err::eof);
    close_handle(p.read);
}

VX_TEST_CASE(test_large_transfer)
{
    // much more than a pipe holds, so that each side takes many calls
    std::string sent(3000000, '\0');
    for (size_t i = 0; i < sent.size(); ++i)
    {
        sent[i] = static_cast<char>(i * 31 + i / 251);
    }

    pipe_handles p;
    VX_CHECK(create_pipe(p));

    bool written = false;
    std::thread writer([&]
        {
            written = write_all(p.write, sent);
            close_handle(p.write); });

    const std::string received = read_all(p.read);
    writer.join();
    close_handle(p.read);

    VX_CHECK(written);
    VX_CHECK(received == sent);
}

VX_TEST_CASE(test_errors)
{
    pipe_handles p;
    VX_CHECK(create_pipe(p));
    uint8_t c = 0;

    // the wrong end
    rw_result r = read(p.write, &c, 1);
    VX_CHECK(r.bytes == 0 && r.err && r.err != err::eof);
    r = write(p.read, &c, 1);
    VX_CHECK(r.bytes == 0 && r.err);

    // nobody is left to read it. Not eof, which is for readers.
    close_handle(p.read);
    r = write(p.write, &c, 1);
    VX_CHECK(r.bytes == 0 && r.err && r.err != err::eof && r.err.native() != no_error());
    close_handle(p.write);

    r = read(invalid_handle(), &c, 1);
    VX_CHECK(r.bytes == 0 && r.err);
    r = write(invalid_handle(), &c, 1);
    VX_CHECK(r.bytes == 0 && r.err);
}

// To see that both reach the console
static void print_info()
{
    const std::string out = "This line was written with write_out\n";
    const std::string err = "This line was written with write_err\n";
    write_out(reinterpret_cast<const uint8_t*>(out.data()), out.size());
    write_err(reinterpret_cast<const uint8_t*>(err.data()), err.size());
}

int main()
{
    print_info();
#if !defined(VX_OS_WINDOWS)
    ::signal(SIGPIPE, SIG_IGN); // as the comment on write() says
#endif
    return VX_RUN_TESTS();
}
