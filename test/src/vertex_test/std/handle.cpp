#include "vertex_test/test.hpp"

#include "vertex/os/pipe.hpp"
#include "vertex/os/stream.hpp"
#include "vertex/std/handle.hpp"

using namespace vx;

// A pipe reports the end of the stream once its write end is closed
static bool is_write_end_closed(const handle& read)
{
    uint8_t c = 0;
    return os::read(read.get(), &c, 1).err == err::eof;
}

VX_TEST_CASE(test_handle_closes)
{
    handle empty;
    VX_CHECK(!empty.is_valid());

    os::pipe_handles p;
    VX_CHECK(os::create_pipe(p));
    const handle read = p.read;
    {
        handle a = p.write;
        handle b = vx::move(a);
        VX_CHECK(!a.is_valid() && b.is_valid() && b.get() == p.write);

        a = vx::move(b);
        VX_CHECK(a.is_valid() && !b.is_valid());
    }
    VX_CHECK(is_write_end_closed(read));
}

VX_TEST_CASE(test_handle_release)
{
    os::pipe_handles p;
    VX_CHECK(os::create_pipe(p));
    const handle read = p.read;

    os::native_handle raw;
    {
        handle a = p.write;
        raw = a.release();
        VX_CHECK(!a.is_valid());
    }

    const uint8_t c = 1;
    VX_CHECK(os::write(raw, &c, 1).bytes == 1); // still open
    os::close_handle(raw);
}

int main()
{
    return VX_RUN_TESTS();
}
