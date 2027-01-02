#include "vertex_test/test.hpp"

#include "vertex/os/environment.hpp"
#include "vertex/os/filesystem.hpp"
#include "vertex/os/io.hpp"
#include "vertex/os/stream.hpp"

#include <cstring>
#include <string>

using namespace vx;
using namespace vx::os;

// Tests for the raw functions in vertex/os/filesystem.hpp

#define N(x) VX_OS_NATIVE_LITERAL(x)

using native_string = std::basic_string<native_char>;

//=============================================================================
// helpers
//=============================================================================

static void write_file(native_cstring p, const std::string& text)
{
    native_handle h;
    VX_CHECK(os::open(h, p, rw_mode::write));
    VX_CHECK(os::write(h, reinterpret_cast<const uint8_t*>(text.data()), text.size()).bytes == text.size());
    os::close(h);
}

static std::string read_file(native_cstring p)
{
    native_handle h;
    VX_SOFT_CHECK(os::open(h, p, rw_mode::read));
    std::string text(300000, '\0');
    text.resize(os::read(h, reinterpret_cast<uint8_t*>(&text[0]), text.size()).bytes);
    os::close(h);
    return text;
}

// Also checks the rules for buffers that are too small
template <typename F>
static native_string get_path(F&& f)
{
    native_char buf[2048];
    const expected<size_t, error_info> full = f(buf, 2048);
    VX_SOFT_CHECK(full.has_value());
    const size_t n = full.value();
    VX_SOFT_CHECK(n < 2048 && buf[n] == 0);
    const native_string result(buf, n);
    VX_SOFT_CHECK(result.find(native_char(0)) == native_string::npos);

    VX_SOFT_CHECK(f(buf, n).value() >= n); // no room for the terminator
    VX_SOFT_CHECK(f(buf, n + 1).value() == n);
    VX_SOFT_CHECK(result == buf);
    return result;
}

static native_string current()
{
    return get_path([](native_char* b, size_t c)
        { return fs::current_directory(b, c); });
}

static native_string canonical(const native_string& p)
{
    return get_path([&](native_char* b, size_t c)
        { return fs::canonical(p.c_str(), b, c); });
}

// The tests run in their own directory
static native_string start;

static void enter()
{
    start = current();
    fs::remove_directory(N("vx_test_fs")); // left over from a failed run
    VX_CHECK(fs::create_directory(N("vx_test_fs")));
    VX_CHECK(fs::set_current_directory(N("vx_test_fs")));
}

static void leave()
{
    VX_CHECK(fs::set_current_directory(start.c_str()));
    VX_CHECK(fs::remove_directory(N("vx_test_fs"))); // also checks that the tests clean up
}

//=============================================================================
// tests
//=============================================================================

VX_TEST_CASE(test_files)
{
    VX_CHECK(!fs::exists(N("a")).value());
    write_file(N("a"), "hello");
    VX_CHECK(fs::exists(N("a")).value());
    VX_CHECK(fs::file_size(N("a")).value() == 5);

    VX_CHECK(fs::resize_file(N("a"), 2));
    VX_CHECK(read_file(N("a")) == "he");

    const auto st = fs::stat(N("a"));
    VX_CHECK(st.has_value());
    VX_CHECK(st.value().type == fs::file_type::regular);
    VX_CHECK(st.value().size == 2 && st.value().hard_links == 1);

    // replaces an existing file
    write_file(N("b"), "other");
    VX_CHECK(fs::rename(N("a"), N("b")));
    VX_CHECK(!fs::exists(N("a")).value());
    VX_CHECK(read_file(N("b")) == "he");

    VX_CHECK(fs::create_hard_link(N("b"), N("c")));
    const fs::file_stat b = fs::stat(N("b")).value();
    VX_CHECK(b.hard_links == 2 && b.id == fs::stat(N("c")).value().id);

    VX_CHECK(fs::remove_file(N("b")));
    VX_CHECK(fs::remove_file(N("c")));
    VX_CHECK(fs::remove_file(N("c")) == err::resource_not_found);
    VX_CHECK(fs::stat(N("c")).error() == err::resource_not_found);
    VX_CHECK(fs::file_size(N("c")).error() == err::resource_not_found);
}

VX_TEST_CASE(test_times)
{
    write_file(N("a"), "");

    const int64_t values[] = { 1000000000123456700, 0, -1500000000 }; // the last is before 1970
    for (const int64_t ns : values)
    {
        const fs::file_time t{ time::nanoseconds(ns) };
        VX_CHECK(fs::set_modified_time(N("a"), t));
        VX_CHECK(fs::stat(N("a")).value().modified == t);
    }

    native_handle h;
    VX_CHECK(os::open(h, N("a"), rw_mode::read_write_exists));
    const fs::file_time t{ time::seconds(1234567890) };
    VX_CHECK(fs::set_modified_time(h, t));
    VX_CHECK(fs::fstat(h).value().modified == t);
    os::close(h);

    VX_CHECK(fs::remove_file(N("a")));
}

VX_TEST_CASE(test_permissions)
{
    write_file(N("a"), "x");

    VX_CHECK(fs::set_permissions(N("a"), fs::file_permissions::all_read));
    VX_CHECK((fs::stat(N("a")).value().permissions & fs::file_permissions::all_write) == fs::file_permissions::none);

    VX_CHECK(fs::set_permissions(N("a"), fs::file_permissions::all_read_write, false));
    VX_CHECK((fs::stat(N("a")).value().permissions & fs::file_permissions::all_write) == fs::file_permissions::all_write);

#if !defined(VX_OS_WINDOWS)
    const auto mode = fs::file_permissions::owner_all | fs::file_permissions::group_read;
    VX_CHECK(fs::set_permissions(N("a"), mode));
    VX_CHECK(fs::stat(N("a")).value().permissions == mode);
#endif

    VX_CHECK(fs::remove_file(N("a")));
}

VX_TEST_CASE(test_directories)
{
    VX_CHECK(fs::create_directory(N("d")));
    VX_CHECK(fs::create_directory(N("d")) == err::resource_already_exists);
    VX_CHECK(fs::stat(N("d")).value().type == fs::file_type::directory);
    VX_CHECK(fs::file_size(N("d")).error() == err::invalid_argument);

    fs::directory_data d;
    fs::directory_entry entry;
    VX_CHECK(!fs::is_directory_open(d));

    // empty
    VX_CHECK(fs::open_directory(d, N("d")));
    VX_CHECK(fs::is_directory_open(d));
    VX_CHECK(!fs::read_directory(d, entry).value());
    VX_CHECK(!fs::read_directory(d, entry).value()); // stays at the end
    VX_CHECK(fs::close_directory(d));
    VX_CHECK(!fs::is_directory_open(d));
    VX_CHECK(fs::close_directory(d)); // does nothing

    for (int i = 0; i < 200; ++i)
    {
        write_file((native_string(N("d/f")) + native_char('A' + i / 20) + native_char('a' + i % 20)).c_str(), "");
    }
    VX_CHECK(fs::create_directory(N("d/sub")));
    VX_CHECK(!fs::remove_directory(N("d"))); // not empty

    VX_CHECK(fs::open_directory(d, N("d")));
    int files = 0;
    int directories = 0;
    for (;;)
    {
        const auto more = fs::read_directory(d, entry);
        VX_CHECK(more.has_value());
        if (!more.value())
        {
            break;
        }
        VX_CHECK(entry.name[0] != N('.'));
        files += entry.type == fs::file_type::regular;
        directories += entry.type == fs::file_type::directory;
    }
    VX_CHECK(files == 200 && directories == 1);
    VX_CHECK(fs::close_directory(d));

    for (int i = 0; i < 200; ++i)
    {
        VX_CHECK(fs::remove_file((native_string(N("d/f")) + native_char('A' + i / 20) + native_char('a' + i % 20)).c_str()));
    }
    VX_CHECK(fs::remove_directory(N("d/sub")));
    VX_CHECK(fs::remove_directory(N("d")));

    VX_CHECK(fs::open_directory(d, N("d")) == err::resource_not_found);
    VX_CHECK(!fs::is_directory_open(d));
}

VX_TEST_CASE(test_symlinks)
{
    write_file(N("a"), "text");

    if (!fs::create_symlink(N("a"), N("link"), false))
    {
        VX_CHECK(fs::remove_file(N("a")));
        VX_SKIP("symlinks need developer mode on Windows");
    }

    VX_CHECK(fs::lstat(N("link")).value().type == fs::file_type::symlink);
    VX_CHECK(fs::stat(N("link")).value().type == fs::file_type::regular);
    VX_CHECK(get_path([](native_char* b, size_t c)
                 { return fs::read_symlink(N("link"), b, c); }) == N("a"));
    VX_CHECK(fs::read_symlink(N("a"), nullptr, 0).error() == err::invalid_argument);
    VX_CHECK(canonical(N("link")) == canonical(N("a")));

    // must not reach the target
    const fs::file_permissions before = fs::stat(N("a")).value().permissions;
    VX_CHECK(fs::set_permissions(N("link"), fs::file_permissions::all_read, false));
    VX_CHECK(fs::stat(N("a")).value().permissions == before);

    VX_CHECK(fs::remove_file(N("a")));
    VX_CHECK(!fs::exists(N("link")).value()); // dangling
    VX_CHECK(fs::lstat(N("link")).has_value());
    VX_CHECK(fs::remove_file(N("link")));

#if !defined(VX_OS_WINDOWS)
    // longer than the internal buffer
    const native_string target(3000, 'x');
    VX_CHECK(fs::create_symlink(target.c_str(), "link", false));
    native_string buffer(4000, '\0');
    VX_CHECK(fs::read_symlink("link", &buffer[0], buffer.size()).value() == 3000);
    VX_CHECK(buffer.compare(0, 3000, target) == 0);
    VX_CHECK(fs::remove_file("link"));
#endif
}

VX_TEST_CASE(test_paths)
{
    const native_string cwd = current();
    write_file(N("a"), "");

    const native_string a = get_path([](native_char* b, size_t c)
        { return fs::absolute(N("a"), b, c); });
    VX_CHECK(a.size() == cwd.size() + 2 && a.compare(0, cwd.size(), cwd) == 0 && a.back() == N('a'));
    VX_CHECK(get_path([&](native_char* b, size_t c)
                 { return fs::absolute(a.c_str(), b, c); }) == a);
    VX_CHECK(canonical(N("./../vx_test_fs/a")) == canonical(a));
    VX_CHECK(fs::canonical(N("missing"), nullptr, 0).error() == err::resource_not_found);
    VX_CHECK(!fs::absolute(N(""), nullptr, 0).has_value());

    VX_CHECK(!fs::exists(N("a/below_a_file")).value());
    VX_CHECK(fs::remove_file(N("a")));

    const native_string temp = get_path([](native_char* b, size_t c)
        { return fs::temp_directory(b, c); });
    VX_CHECK(fs::stat(temp.c_str()).value().type == fs::file_type::directory);

    const fs::space_info space = fs::space(N(".")).value();
    VX_CHECK(space.capacity >= space.free && space.free >= space.available && space.capacity != 0);
}

static native_string user(fs::user_folder f)
{
    return get_path([f](native_char* b, size_t c)
        { return fs::user_directory(f, b, c); });
}

VX_TEST_CASE(test_user_directories)
{
    VX_CHECK(!user(fs::user_folder::home).empty());
    VX_CHECK(user(fs::user_folder::music) != user(fs::user_folder::home));

#if defined(VX_OS_LINUX)

    VX_CHECK(env::unset("XDG_CONFIG_HOME"));
    VX_CHECK(env::set("HOME", "/home/someone/"));
    VX_CHECK(user(fs::user_folder::home) == "/home/someone");
    VX_CHECK(user(fs::user_folder::desktop) == "/home/someone/Desktop"); // no settings

    VX_CHECK(env::set("XDG_CONFIG_HOME", current().c_str()));
    write_file("user-dirs.dirs",
        "# XDG_MUSIC_DIR=\"/comment\"\n"
        "XDG_MUSIC_DIR=\"$HOME/old\"\n"
        "XDG_MUSIC_DIR=\"$HOME/My \\\"Songs\\\"/\"\n"
        "XDG_PICTURES_DIR=\"/srv/pictures\"\n"
        "XDG_VIDEOS_DIR=\"$HOME/\"\n"
        "XDG_DOCUMENTS_DIR=\"relative\"\n" +
            std::string(10000, '#') +
            "XDG_DOWNLOAD_DIR=\"/bad\"\n"
            "  XDG_DOWNLOAD_DIR=\"$HOME/dl\"");

    VX_CHECK(user(fs::user_folder::music) == "/home/someone/My \"Songs\"");
    VX_CHECK(user(fs::user_folder::pictures) == "/srv/pictures");
    VX_CHECK(user(fs::user_folder::videos) == "/home/someone");
    VX_CHECK(user(fs::user_folder::documents) == "/home/someone/Documents");
    VX_CHECK(user(fs::user_folder::downloads) == "/home/someone/dl");
    VX_CHECK(user(fs::user_folder::desktop) == "/home/someone/Desktop");
    VX_CHECK(fs::remove_file("user-dirs.dirs"));

    VX_CHECK(env::unset("HOME"));
    VX_CHECK(!user(fs::user_folder::home).empty()); // from the password database

#endif
}

VX_TEST_CASE(test_copy)
{
    const std::string text(200000, 'x');
    write_file(N("a"), text);

    VX_CHECK(fs::copy_file(N("a"), N("b"), fs::copy_options::none));
    VX_CHECK(read_file(N("b")) == text);

    write_file(N("a"), "short");
    VX_CHECK(fs::copy_file(N("a"), N("b"), fs::copy_options::fail_if_exists) == err::resource_already_exists);
    VX_CHECK(read_file(N("b")) == text);
    VX_CHECK(fs::copy_file(N("a"), N("b"), fs::copy_options::overwrite_existing));
    VX_CHECK(read_file(N("b")) == "short");

    // onto itself: must not lose the contents
    VX_CHECK(!fs::copy_file(N("a"), N("a"), fs::copy_options::overwrite_existing));
    VX_CHECK(read_file(N("a")) == "short");

    VX_CHECK(!fs::copy_file(N("missing"), N("c"), fs::copy_options::none));
    VX_CHECK(!fs::copy_file(N("."), N("c"), fs::copy_options::none));
    VX_CHECK(!fs::exists(N("c")).value());

    // empty
    write_file(N("a"), "");
    VX_CHECK(fs::copy_file(N("a"), N("b"), fs::copy_options::overwrite_existing));
    VX_CHECK(fs::file_size(N("b")).value() == 0);

#if defined(VX_OS_LINUX)
    // the size of these is reported as 0
    VX_CHECK(fs::copy_file("/proc/version", "b", fs::copy_options::overwrite_existing));
    VX_CHECK(read_file("b") == read_file("/proc/version"));
#endif

#if !defined(VX_OS_WINDOWS)
    const auto mode = fs::file_permissions::all_read_write | fs::file_permissions::owner_exec;
    VX_CHECK(fs::set_permissions("a", mode));
    VX_CHECK(fs::copy_file("a", "c", fs::copy_options::none));
    VX_CHECK(fs::stat("c").value().permissions == mode); // not filtered by the umask
    VX_CHECK(fs::remove_file("c"));
#else
    VX_CHECK(fs::set_permissions(N("b"), fs::file_permissions::all_read_write));
#endif

    VX_CHECK(fs::remove_file(N("a")));
    VX_CHECK(fs::remove_file(N("b")));
}

int main()
{
    enter();
    const auto result = VX_RUN_TESTS();
    leave();
    return static_cast<int>(result);
}
