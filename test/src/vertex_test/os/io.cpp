#include "vertex_test/os/tools.hpp"

#include "vertex/os/io.hpp"
#include "vertex/os/pipe.hpp"

#include <cstdio>

using namespace vx;
using namespace vx::os;

static const native_cstring path = N("vx_test_io.tmp");

static void remove_test_file()
{
    std::remove("vx_test_io.tmp");
}

static uint64_t get_size(native_handle h)
{
    uint64_t size = 0;
    VX_SOFT_CHECK(file_size(h, size));
    return size;
}

static file_position get_position(native_handle h)
{
    file_position pos = -1;
    VX_SOFT_CHECK(tell(h, pos));
    return pos;
}

static bool can_read(native_handle h)
{
    uint8_t c;
    const rw_result r = read(h, &c, 1);
    return r.bytes == 1 || r.err == err::eof;
}

VX_TEST_CASE(test_modes)
{
    struct
    {
        rw_mode::enum_type mode;
        bool must_exist;
        bool truncates;
        bool reads;
        bool writes;
    } const tests[] = {
        { rw_mode::read,              true,  false, true,  false },
        { rw_mode::write,             false, true,  false, true  },
        { rw_mode::append,            false, false, false, true  },
        { rw_mode::read_write_exists, true,  false, true,  true  },
        { rw_mode::read_write_create, false, true,  true,  true  },
    };

    for (const auto& t : tests)
    {
        native_handle h;

        // without a file
        remove_test_file();
        const success_info result = open(h, path, t.mode);
        VX_CHECK(static_cast<bool>(result) == !t.must_exist);
        VX_CHECK(is_valid_handle(h) == !t.must_exist);
        if (t.must_exist)
        {
            VX_CHECK(result == err::resource_not_found);
        }
        else
        {
            os::close(h);
        }

        // with a file
        write_file(path, "old");
        VX_CHECK(open(h, path, t.mode));
        VX_CHECK(get_size(h) == (t.truncates ? 0u : 3u));
        VX_CHECK(can_read(h) == t.reads);
        VX_CHECK(write_all(h, "x") == t.writes);
        os::close(h);
    }

    remove_test_file();
}

VX_TEST_CASE(test_append)
{
    write_file(path, "one");

    native_handle a;
    native_handle b;
    VX_CHECK(open(a, path, rw_mode::append));
    VX_CHECK(open(b, path, rw_mode::append));

    // always at the end, even if something else wrote or the position was moved
    VX_CHECK(write_all(a, "two"));
    VX_CHECK(write_all(b, "three"));
    VX_CHECK(seek(a, 0, stream_position::begin));
    VX_CHECK(write_all(a, "four"));
    os::close(a);
    os::close(b);

    VX_CHECK(read_file(path) == "onetwothreefour");
    remove_test_file();
}

VX_TEST_CASE(test_position)
{
    native_handle h;
    VX_CHECK(open(h, path, rw_mode::read_write_create));
    VX_CHECK(get_position(h) == 0);
    VX_CHECK(write_all(h, "0123456789"));
    VX_CHECK(get_position(h) == 10);

    VX_CHECK(seek(h, 2, stream_position::begin) && get_position(h) == 2);
    VX_CHECK(seek(h, 3, stream_position::current) && get_position(h) == 5);
    VX_CHECK(seek(h, -1, stream_position::current) && get_position(h) == 4);
    VX_CHECK(seek(h, -3, stream_position::end) && get_position(h) == 7);
    VX_CHECK(read_all(h) == "789");

    VX_CHECK(seek(h, 4, stream_position::begin));
    VX_CHECK(seek(h, -1, stream_position::begin) == err::out_of_range);
    VX_CHECK(seek(h, -5, stream_position::current) == err::out_of_range);
    VX_CHECK(get_position(h) == 4); // did not move

    // past the end: only a write makes the file larger, and fills the gap with zeros
    VX_CHECK(seek(h, 12, stream_position::begin));
    VX_CHECK(get_size(h) == 10);
    VX_CHECK(write_all(h, "x"));
    VX_CHECK(get_size(h) == 13);
    os::close(h);

    VX_CHECK(read_file(path) == std::string("0123456789\0\0x", 13));
    remove_test_file();
}

VX_TEST_CASE(test_size)
{
    native_handle h;
    VX_CHECK(open(h, path, rw_mode::read_write_create));
    VX_CHECK(write_all(h, "12345"));
    VX_CHECK(seek(h, 1, stream_position::begin));

    VX_CHECK(set_file_size(h, 3) && get_size(h) == 3);
    VX_CHECK(set_file_size(h, 6) && get_size(h) == 6);
    VX_CHECK(get_position(h) == 1); // neither moves it
    VX_CHECK(read_all(h) == std::string("23\0\0\0", 5));

    // needs 64 bits, but takes no space on most file systems
    const uint64_t large = uint64_t(5) << 30;
    if (set_file_size(h, large))
    {
        VX_CHECK(get_size(h) == large);
        VX_CHECK(seek(h, 0, stream_position::end) && get_position(h) == static_cast<file_position>(large));
    }

    VX_CHECK(truncate(h, 0) && get_size(h) == 0);
    os::close(h);

    VX_CHECK(open(h, path, rw_mode::read));
    VX_CHECK(!set_file_size(h, 1));
    os::close(h);
    remove_test_file();
}

VX_TEST_CASE(test_flush)
{
    native_handle h;
    VX_CHECK(open(h, path, rw_mode::write));
    VX_CHECK(write_all(h, "x"));
    VX_CHECK(flush(h));
    os::close(h);
    remove_test_file();

    // has nothing to flush, but is not an error
    pipe_handles p;
    VX_CHECK(create_pipe(p));
    VX_CHECK(flush(p.write));
    close_handle(p.read);
    close_handle(p.write);

    VX_CHECK(!flush(invalid_handle()));
}

VX_TEST_CASE(test_null_file)
{
    native_handle h;
    VX_CHECK(open_null_in(h));
    VX_CHECK(read_all(h).empty());
    os::close(h);

    VX_CHECK(open_null_out(h));
    VX_CHECK(write_all(h, "gone"));
    os::close(h);

    VX_CHECK(open_null_err(h));
    os::close(h);
}

VX_TEST_CASE(test_errors)
{
    native_handle h;
    VX_CHECK(open(h, N("vx_no_such_directory/file"), rw_mode::write) == err::resource_not_found);
    VX_CHECK(!is_valid_handle(h));
    VX_CHECK(!open(h, N("."), rw_mode::write)); // a directory
    VX_CHECK(!is_valid_handle(h));

    VX_CHECK(open(h, path, rw_mode::_can_read_write) == err::invalid_argument); // not a mode
    VX_CHECK(!is_valid_handle(h));

    uint64_t size = 0;
    file_position pos = 0;
    VX_CHECK(!file_size(invalid_handle(), size));
    VX_CHECK(!tell(invalid_handle(), pos));
    VX_CHECK(!seek(invalid_handle(), 0, stream_position::begin));
}

int main()
{
    return VX_RUN_TESTS();
}
