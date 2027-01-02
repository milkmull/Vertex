#include "vertex_test/test.hpp"

#include "vertex/base/utility.hpp"
#include "vertex/std/file.hpp"
#include "vertex/std/string/string_view.hpp"

#include <cstdio>
#include <type_traits>

using namespace vx;

static_assert(!std::is_copy_constructible<file>::value && !std::is_copy_assignable<file>::value, "");
static_assert(std::is_nothrow_move_constructible<file>::value && std::is_nothrow_move_assignable<file>::value, "");

static const char* const path = "vx_test_file.tmp";
static const char* const other_path = "vx_test_file_other.tmp";

VX_TEST_CASE(test_read_write)
{
    const int values[] = { 1, 2, 3 };

    file f;
    VX_CHECK(!f.is_open());
    VX_CHECK(f.open(path, file::mode::read_write_create));
    VX_CHECK(f.is_open() && f.can_read() && f.can_write());

    VX_CHECK(f.write(values, 3).bytes == sizeof(values));
    VX_CHECK(f.flush());
    VX_CHECK(f.size().value() == sizeof(values));
    VX_CHECK(f.tell().value() == static_cast<os::file_position>(sizeof(values)));

    int result[2] = {};
    VX_CHECK(f.seek(sizeof(int)));
    VX_CHECK(f.read(result, 2).bytes == sizeof(result));
    VX_CHECK(result[0] == 2 && result[1] == 3);
    VX_CHECK(f.read(result, 1).err == err::eof);

    f.close();
    VX_CHECK(!f.is_open());
    f.close(); // does nothing
}

VX_TEST_CASE(test_open)
{
    file f;
    VX_CHECK(f.open(string_view(path), file::mode::write));
    VX_CHECK(!f.can_read() && f.can_write());

    // closes the first one
    VX_CHECK(f.reopen(other_path, file::mode::write));
    VX_CHECK(f.write("text", 4).bytes == 4);
    VX_CHECK(f.reopen(other_path, file::mode::read));
    VX_CHECK(f.can_read() && !f.can_write());
    VX_CHECK(f.size().value() == 4);

    // empty if it fails, and can be opened again
    VX_CHECK(f.reopen("vx_no_such_file", file::mode::read) == err::resource_not_found);
    VX_CHECK(!f.is_open());
    VX_CHECK(f.open(string_view("a\0b", 3), file::mode::read) == err::invalid_argument);
    VX_CHECK(!f.is_open());
    VX_CHECK(f.reopen(path, file::mode::read)); // nothing to close
}

VX_TEST_CASE(test_ownership)
{
    file a;
    VX_CHECK(a.open(path, file::mode::write));
    const os::native_handle h = a.get();

    file b = vx::move(a);
    VX_CHECK(!a.is_open() && b.get() == h && b.can_write());
    a = vx::move(b);
    VX_CHECK(!b.is_open() && a.get() == h && a.can_write());

    const os::native_handle raw = a.release();
    VX_CHECK(!a.is_open() && raw == h);

    const file c(raw, file::mode::write);
    VX_CHECK(c.is_open() && c.can_write() && !c.can_read());
}

int main()
{
    const int result = VX_RUN_TESTS();
    std::remove(path);
    std::remove(other_path);
    return result;
}
