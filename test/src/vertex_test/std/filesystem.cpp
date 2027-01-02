#include "vertex_test/test.hpp"

#include "vertex/std/file.hpp"
#include "vertex/std/filesystem.hpp"
#include "vertex/std/path/path.hpp"
#include "vertex/std/string/string_view.hpp"

#include <iterator>
#include <set>
#include <string>
#include <type_traits>

using namespace vx;

#define N(x) VX_OS_NATIVE_LITERAL(x)

//=============================================================================
// helpers
//=============================================================================

static void write_file(const path& p, string_view text)
{
    file f;
    VX_CHECK(f.open(p, file::mode::write));
    VX_CHECK(f.write(text.data(), text.size()).bytes == text.size());
}

// The tests run in their own directory
static path start;

static void enter()
{
    start = fs::current_path().value();
    (void)os::fs::remove_directory(N("vx_test_std_fs")); // left over from a failed run
    VX_CHECK(os::fs::create_directory(N("vx_test_std_fs")));
    VX_CHECK(fs::current_path("vx_test_std_fs"));
}

static void leave()
{
    VX_CHECK(fs::current_path(start));
    VX_CHECK(os::fs::remove_directory(N("vx_test_std_fs"))); // also checks that the tests clean up
}

// Not every user can make them on Windows
static bool make_symlink(os::native_cstring target, os::native_cstring link, bool is_directory)
{
#if defined(VX_OS_WINDOWS)
    return static_cast<bool>(os::fs::create_symlink(target, link, is_directory));
#else
    VX_SOFT_CHECK(os::fs::create_symlink(target, link, is_directory));
    return true;
#endif
}

//=============================================================================
// file_status.hpp
//=============================================================================

VX_TEST_CASE(test_status)
{
    write_file(N("a"), "hello");

    const fs::file_status s = fs::status("a").value();
    VX_CHECK(fs::exists(s) && fs::is_regular_file(s) && !fs::is_directory(s) && !fs::is_symlink(s) && !fs::is_other(s));
    VX_CHECK(s.size == 5);

    // any kind of string
    VX_CHECK(fs::exists("a").value() && fs::exists(u"a").value() && fs::exists(L"a").value());
    VX_CHECK(fs::exists(path(N("a"))).value() && fs::exists(path_view(N("ab"), 1)).value() && fs::exists(std::string("a")).value());
    VX_CHECK(fs::is_regular_file("a").value() && !fs::is_directory("a").value() && !fs::is_symlink("a").value() && !fs::is_other("a").value());
    VX_CHECK(fs::is_directory(".").value() && !fs::is_regular_file(".").value());

#if !defined(VX_OS_WINDOWS)
    VX_CHECK(fs::is_other("/dev/null").value());
#endif

    // without a file this is not an error
    for (const char* const p : { "none", "none/a", "a/b", "" })
    {
        VX_CHECK(fs::status(p).value().type == fs::file_type::not_found);
        VX_CHECK(fs::symlink_status(p).value().type == fs::file_type::not_found);
        VX_CHECK(!fs::exists(p).value() && !fs::is_regular_file(p).value() && !fs::is_directory(p).value());
        VX_CHECK(!fs::is_symlink(p).value() && !fs::is_other(p).value());

        // but these have no result then
        VX_CHECK(!fs::file_size(p) && !fs::hard_link_count(p) && !fs::last_write_time(p));
        VX_CHECK(!fs::last_write_time(p, fs::file_time()) && !fs::permissions(p, fs::file_permissions::all));
        VX_CHECK(!fs::permissions(p, fs::file_permissions::all, fs::perm_options::add));
    }

    // and a path that can't be one
    VX_CHECK(fs::exists(string_view("a\0b", 3)).error() == err::invalid_argument);
    VX_CHECK(fs::last_write_time(string_view("a\0b", 3), fs::file_time()) == err::invalid_argument);

    VX_CHECK(os::fs::remove_file(N("a")));
}

VX_TEST_CASE(test_properties)
{
    write_file(N("a"), "");
    VX_CHECK(fs::file_size("a").value() == 0);
    write_file(N("a"), "hello");
    VX_CHECK(fs::file_size("a").value() == 5);
    VX_CHECK(!fs::file_size("."));

    VX_CHECK(fs::hard_link_count("a").value() == 1);
    VX_CHECK(os::fs::create_hard_link(N("a"), N("b")));
    VX_CHECK(os::fs::create_hard_link(N("b"), N("c")));
    VX_CHECK(fs::hard_link_count("c").value() == 3);
    VX_CHECK(os::fs::remove_file(N("c")));
    VX_CHECK(fs::hard_link_count("a").value() == 2);
    VX_CHECK(os::fs::remove_file(N("b")));

    VX_CHECK(os::fs::create_directory(N("d")));
    for (const char* const p : { "a", "d" })
    {
        const fs::file_time t(time::seconds(1000000000));
        VX_CHECK(fs::last_write_time(p).value() > t);
        VX_CHECK(fs::last_write_time(p, t));
        VX_CHECK(fs::last_write_time(p).value() == t);
    }
    VX_CHECK(os::fs::remove_directory(N("d")));
    VX_CHECK(os::fs::remove_file(N("a")));
}

VX_TEST_CASE(test_permissions)
{
    using perms = fs::file_permissions;
    write_file(N("a"), "");

    const auto get = []
    { return fs::status("a").value().permissions; };

#if defined(VX_OS_WINDOWS)

    // there is only a read-only attribute, which is set if nobody can write
    // https://github.com/microsoft/STL/blob/fc15609a0f2ae2a134c34e7c9a13977994f37367/tests/std/tests/P0218R1_filesystem/test.cpp#L3483
    VX_CHECK(fs::permissions("a", perms::all_read_write) && (get() & perms::all_write) != 0);
    VX_CHECK(fs::permissions("a", perms::owner_write) && (get() & perms::all_write) != 0);
    VX_CHECK(fs::permissions("a", perms::all_read) && (get() & perms::all_write) == 0);
    VX_CHECK(fs::permissions("a", perms::owner_write, fs::perm_options::add) && (get() & perms::all_write) != 0);
    VX_CHECK(fs::permissions("a", perms::owner_write, fs::perm_options::remove) && (get() & perms::all_write) != 0);
    VX_CHECK(fs::permissions("a", perms::all_write, fs::perm_options::remove) && (get() & perms::all_write) == 0);
    VX_CHECK(fs::permissions("a", perms::all_write, fs::perm_options::add));

#else

    VX_CHECK(fs::permissions("a", perms::owner_read | perms::owner_write) && get() == (perms::owner_read | perms::owner_write));
    VX_CHECK(fs::permissions("a", perms::group_read, fs::perm_options::add) && get() == (perms::owner_read | perms::owner_write | perms::group_read));
    VX_CHECK(fs::permissions("a", perms::owner_write, fs::perm_options::remove) && get() == (perms::owner_read | perms::group_read));
    VX_CHECK(fs::permissions("a", perms::others_all, fs::perm_options::remove) && get() == (perms::owner_read | perms::group_read));
    VX_CHECK(fs::permissions("a", perms::all) && get() == perms::all);

#endif

    VX_CHECK(os::fs::remove_file(N("a")));
}

// https://github.com/microsoft/STL/blob/fc15609a0f2ae2a134c34e7c9a13977994f37367/tests/std/tests/P0218R1_filesystem/test.cpp#L2313
VX_TEST_CASE(test_equivalent)
{
    write_file(N("a"), "");
    write_file(N("b"), "");

    VX_CHECK(fs::equivalent("a", "a").value());
    VX_CHECK(!fs::equivalent("a", "b").value());
    VX_CHECK(fs::equivalent(".", ".").value());
    VX_CHECK(!fs::equivalent(".", "..").value());
    VX_CHECK(fs::equivalent("a", path(N("../././.")) / fs::current_path().value().filename() / "a").value());

    // both have to exist, like in the standard library
    VX_CHECK(!fs::equivalent("", "") && !fs::equivalent("none", "none"));
    VX_CHECK(!fs::equivalent("none", "a") && !fs::equivalent("a", "none"));

    if (make_symlink(N("a"), N("link"), false))
    {
        VX_CHECK(fs::equivalent("link", "link").value() && fs::equivalent("a", "link").value());
        VX_CHECK(!fs::equivalent("link", "b").value());
        VX_CHECK(os::fs::remove_file(N("link")));
    }

    VX_CHECK(os::fs::remove_file(N("a")));
    VX_CHECK(os::fs::remove_file(N("b")));
}

VX_TEST_CASE(test_symlinks)
{
    write_file(N("a"), "hello");
    if (make_symlink(N("a"), N("link"), false))
    {
        VX_CHECK(fs::is_symlink("link").value() && fs::is_regular_file("link").value());
        VX_CHECK(fs::is_symlink(fs::symlink_status("link").value()) && !fs::is_symlink(fs::status("link").value()));
        VX_CHECK(fs::file_size("link").value() == 5);
        VX_CHECK(fs::read_symlink("link").value() == N("a"));
        VX_CHECK(fs::canonical("link").value() == fs::canonical("a").value());

        // points to nothing
        VX_CHECK(os::fs::remove_file(N("a")));
        VX_CHECK(!fs::exists("link").value() && fs::is_symlink("link").value() && fs::exists(fs::symlink_status("link").value()));
        VX_CHECK(!fs::canonical("link"));
        VX_CHECK(os::fs::remove_file(N("link")));
        write_file(N("a"), "");
    }

    VX_CHECK(fs::read_symlink("a").error() == err::invalid_argument);
    VX_CHECK(fs::read_symlink("none").error() == err::resource_not_found);
    VX_CHECK(os::fs::remove_file(N("a")));
}

//=============================================================================
// paths.hpp
//=============================================================================

VX_TEST_CASE(test_locations)
{
    const path current = fs::current_path().value();
    VX_CHECK(current.is_absolute() && fs::is_directory(current).value());

    const path temp = fs::temp_directory_path().value();
    VX_CHECK(temp.is_absolute() && fs::is_directory(temp).value());

    VX_CHECK(fs::current_path(temp));
    VX_CHECK(fs::equivalent(fs::current_path().value(), temp).value());
    VX_CHECK(fs::current_path(current) && fs::current_path().value() == current);
    VX_CHECK(!fs::current_path("none") && fs::current_path().value() == current);

    // the others can be missing
    VX_CHECK(fs::user_directory(fs::user_folder::home).value().is_absolute());
}

VX_TEST_CASE(test_absolute)
{
    const path current = fs::current_path().value();
    VX_CHECK(fs::absolute("").value() == current);
    VX_CHECK(fs::absolute("none.txt").value() == current / "none.txt");
    VX_CHECK(fs::absolute(current).value() == current);

#if defined(VX_OS_WINDOWS)
    const path long_path = path(N(R"(\\?\x:\some\)")) / std::string(255, 'a');
    VX_CHECK(fs::absolute(long_path).value() == long_path);
#else
    VX_CHECK(fs::absolute("/cat/dog/../elk").value() == N("/cat/dog/../elk"));
#endif
}

VX_TEST_CASE(test_canonical)
{
    const path here = fs::canonical(".").value();
    VX_CHECK(here.is_absolute());
    VX_CHECK(fs::canonical("none").error() == err::resource_not_found);

    write_file(N("a"), "");
    VX_CHECK(fs::canonical("a").value() == here / "a");
    VX_CHECK(fs::canonical("./../vx_test_std_fs//a").value() == here / "a");

    VX_CHECK(fs::weakly_canonical("a").value() == here / "a");
    VX_CHECK(fs::weakly_canonical("").value() == here);
    VX_CHECK(fs::weakly_canonical(".").value() == here);
    VX_CHECK(fs::weakly_canonical("none").value() == here / "none");
    VX_CHECK(fs::weakly_canonical("none//b/../c/.").value() == here / "none/c/");
    VX_CHECK(fs::weakly_canonical("none/../a").value() == here / "a");
    VX_CHECK(fs::weakly_canonical("a/b").value() == here / "a/b");

    VX_CHECK(os::fs::create_directory(N("d")));
    if (make_symlink(N("d"), N("link"), true))
    {
        VX_CHECK(fs::weakly_canonical("link/none").value() == here / "d/none");
        VX_CHECK(fs::relative("link/b", "d/a").value() == N("../b"));
#if defined(VX_OS_WINDOWS)
        VX_CHECK(os::fs::remove_directory(N("link"))); // also a directory there
#else
        VX_CHECK(os::fs::remove_file(N("link")));
#endif
    }
    VX_CHECK(os::fs::remove_directory(N("d")));
    VX_CHECK(os::fs::remove_file(N("a")));
}

VX_TEST_CASE(test_relative)
{
    const path file1 = N("test_relative/a/b/c/file1.txt");
    const path file2 = N("test_relative/a/b/x/y/file2.txt");

    VX_CHECK(fs::relative("", "").value() == N("."));
    VX_CHECK(fs::relative(file2, file1).value() == N("../../x/y/file2.txt"));
    VX_CHECK(fs::relative(file1, file2).value() == N("../../../c/file1.txt"));
    VX_CHECK(fs::relative(file1).value() == file1);
    VX_CHECK(fs::relative(file2).value() == file2);
    VX_CHECK(fs::relative(fs::absolute(file1).value()).value() == file1);

    VX_CHECK(fs::proximate(file1).value() == file1);
    VX_CHECK(fs::proximate(file2, file1).value() == N("../../x/y/file2.txt"));
}

VX_TEST_CASE(test_into)
{
    const path here = fs::current_path().value();
    write_file(N("a"), "");

    // from nothing, and from too little
    path out;
    VX_CHECK(fs::current_path_into(out) && out == here);
    out = path(N("x"));
    VX_CHECK(fs::canonical_into("a", out) && out == fs::canonical("a").value());

    // uses what is there
    VX_CHECK(out.reserve(4096));
    const auto* const data = out.data();
    VX_CHECK(fs::current_path_into(out) && out == here && out.data() == data);
    VX_CHECK(fs::temp_directory_path_into(out) && out == fs::temp_directory_path().value() && out.data() == data);
    VX_CHECK(fs::user_directory_into(fs::user_folder::home, out) && out == fs::user_directory(fs::user_folder::home).value() && out.data() == data);
    VX_CHECK(fs::absolute_into("b", out) && out == here / "b" && out.data() == data);
    VX_CHECK(fs::absolute_into("", out) && out == here && out.data() == data);
    VX_CHECK(fs::canonical_into("a", out) && out == fs::canonical("a").value() && out.data() == data);

    // empty if it fails, but can be used again
    VX_CHECK(fs::canonical_into("none", out) == err::resource_not_found);
    VX_CHECK(out.empty() && out.data() == data);
    VX_CHECK(fs::read_symlink_into("a", out) == err::invalid_argument && out.empty());
    VX_CHECK(fs::canonical_into("a", out) && out.data() == data);

    if (make_symlink(N("a"), N("link"), false))
    {
        VX_CHECK(fs::read_symlink_into("link", out) && out == N("a") && out.data() == data);
        VX_CHECK(os::fs::remove_file(N("link")));
    }
    VX_CHECK(os::fs::remove_file(N("a")));
}

// The three versions of a function give the same
template <typename F1, typename F2, typename F3>
static void check_versions(F1 f, F2 f_into, F3 f_into_buffer)
{
    const path expected = f().value();

    path out;
    VX_CHECK(f_into(out) && out.native() == expected.native());
    VX_CHECK(out.reserve(4096));
    const auto* const data = out.data();
    VX_CHECK(f_into(out) && out.native() == expected.native() && out.data() == data);

    os::native_char buffer[2048];
    const size_t size = f_into_buffer(buffer, 2048).value();
    VX_CHECK(path_view(buffer, size).native() == expected.native() && buffer[size] == 0);
    VX_CHECK(f_into_buffer(buffer, size).value() >= size);

    // in the end every capacity says enough
    size_t capacity = 0;
    for (size_t n = f_into_buffer(buffer, 0).value(); n >= capacity; n = f_into_buffer(buffer, capacity).value())
    {
        capacity = n + 1;
    }
    VX_CHECK(path_view(buffer, f_into_buffer(buffer, capacity).value()).native() == expected.native());
}

#define CHECK_VERSIONS(name) \
    check_versions([] { return fs::name(); }, [](path& out) { return fs::name##_into(out); }, [](os::native_char* b, size_t n) { return fs::name##_into(b, n); })

#define CHECK_VERSIONS_OF(name, ...) \
    check_versions([&] { return fs::name(__VA_ARGS__); }, [&](path& out) { return fs::name##_into(__VA_ARGS__, out); }, [&](os::native_char* b, size_t n) { return fs::name##_into(__VA_ARGS__, b, n); })

VX_TEST_CASE(test_versions)
{
    write_file(N("a"), "");

    CHECK_VERSIONS(current_path);
    CHECK_VERSIONS(temp_directory_path);
    CHECK_VERSIONS_OF(user_directory, fs::user_folder::home);

    for (const char* const p : { "a", "", ".", "none", "none//b/../c/.", "a/b" })
    {
        CHECK_VERSIONS_OF(absolute, p);
        CHECK_VERSIONS_OF(weakly_canonical, p);
        CHECK_VERSIONS_OF(relative, p);
        CHECK_VERSIONS_OF(proximate, p);
        for (const char* const base : { "a", "", "..", "x/y/z" })
        {
            CHECK_VERSIONS_OF(relative, p, base);
            CHECK_VERSIONS_OF(proximate, p, base);
        }
    }
    CHECK_VERSIONS_OF(canonical, "a");

    if (make_symlink(N("a"), N("link"), false))
    {
        CHECK_VERSIONS_OF(read_symlink, "link");
        VX_CHECK(os::fs::remove_file(N("link")));
    }

    // errors
    path out;
    os::native_char buffer[16];
    VX_CHECK(fs::canonical_into("none", buffer, 16).error() == err::resource_not_found);
    VX_CHECK(fs::absolute_into(string_view("a\0b", 3), buffer, 16).error() == err::invalid_argument);
    VX_CHECK(fs::relative_into("a", string_view("a\0b", 3), out) == err::invalid_argument);

    // resolved before it is written
    out = path(N("x/y"));
    VX_CHECK(fs::relative_into(out, "x/z", out) && out == N("../y"));

    VX_CHECK(os::fs::remove_file(N("a")));
}

// Longer than the buffer on the stack
VX_TEST_CASE(test_long_paths)
{
#if !defined(VX_OS_WINDOWS) // needs a setting there
    const path before = fs::current_path().value();
    const std::string name(200, 'x');

    path expected = before;
    for (int i = 0; i < 6; ++i)
    {
        VX_CHECK(os::fs::create_directory(name.c_str()));
        VX_CHECK(fs::current_path(name));
        expected /= name;
        VX_CHECK(fs::current_path().value() == expected);
        VX_CHECK(fs::absolute("a").value() == expected / "a");
    }
    for (int i = 0; i < 6; ++i)
    {
        VX_CHECK(fs::current_path(".."));
        VX_CHECK(os::fs::remove_directory(name.c_str()));
    }
    VX_CHECK(fs::current_path().value() == before);

    // every length around the size of the buffer
    for (size_t n = 500; n < 520; ++n)
    {
        const std::string p = "/" + std::string(n - 1, 'a');
        const path result = fs::absolute(p).value();
        VX_CHECK(result.size() == n && result == p);

        path out;
        VX_CHECK(fs::absolute_into(p, out) && out == p); // longer than it starts with
        out = path();
        VX_CHECK(out.reserve(n - 1) && fs::absolute_into(p, out) && out == p);
    }
#endif
}

//=============================================================================
// directory_iterator.hpp
//=============================================================================

static_assert(std::is_same<std::iterator_traits<fs::directory_iterator>::value_type, expected<fs::directory_entry, os::error_info>>::value, "");
static_assert(std::is_same<std::iterator_traits<fs::recursive_directory_iterator>::iterator_category, std::input_iterator_tag>::value, "");
static_assert(std::is_trivially_copyable<fs::directory_entry>::value, "");
static_assert(std::is_nothrow_move_constructible<fs::directory_iterator>::value && !std::is_copy_constructible<fs::directory_iterator>::value, "");
static_assert(std::is_nothrow_move_assignable<fs::recursive_directory_iterator>::value && !std::is_copy_assignable<fs::recursive_directory_iterator>::value, "");

using names = std::set<std::string>;

static std::string to_name(const path& p)
{
    std::string result;
    for (const auto c : p.native())
    {
        result += os::path::is_directory_separator(c) ? '/' : static_cast<char>(c);
    }
    return result;
}

// and an "!" for an error
template <typename Iterator>
static names list(Iterator it)
{
    names result;
    for (const auto& entry : it)
    {
        const std::string name = entry ? to_name(entry.value().path()) : "!";
        VX_SOFT_CHECK(result.insert(name).second);
    }
    return result;
}

VX_TEST_CASE(test_directory_iterator)
{
    const fs::directory_iterator end;
    VX_CHECK(end == fs::directory_iterator() && end == end);

    VX_CHECK(os::fs::create_directory(N("d")));
    VX_CHECK(fs::directory_iterator("d") == end); // empty

    write_file(N("d/a"), "");
    write_file(N("d/b.txt"), "");
    VX_CHECK(os::fs::create_directory(N("d/sub")));
    write_file(N("d/sub/c"), "");

    VX_CHECK((list(fs::directory_iterator("d")) == names{ "d/a", "d/b.txt", "d/sub" }));
    VX_CHECK((list(fs::directory_iterator("d/")) == names{ "d/a", "d/b.txt", "d/sub" }));
    VX_CHECK((list(fs::directory_iterator("./d")) == names{ "./d/a", "./d/b.txt", "./d/sub" }));
    VX_CHECK((list(fs::directory_iterator(path(N("d")) / "sub")) == names{ "d/sub/c" }));

    // the types
    for (const auto& entry : fs::directory_iterator("d"))
    {
        const fs::directory_entry& e = entry.value();
        const bool is_sub = e.path().filename() == N("sub");
        VX_CHECK(e.is_directory() == is_sub && e.is_regular_file() == !is_sub && !e.is_symlink() && !e.is_other());
        VX_CHECK(e.type() == fs::status(e.path()).value().type);
        VX_CHECK(*(e.path().data() + e.path().size()) == 0 && fs::exists(e.path().c_str()).value());
    }

    // without a loop, and moved
    fs::directory_iterator it("d");
    VX_CHECK(it != end && it == it && it->has_value());
    const path first = it->value().path();
    const auto* const data = it->value().path().data();
    fs::directory_iterator other = vx::move(it);
    VX_CHECK(it == end && other != end && (*other).value().path() == first);
    it = vx::move(other);
    VX_CHECK(other == end && it != end && it->value().path() == first);
    for (++it; it != end; ++it)
    {
        VX_CHECK(it->value().path() != first);
        VX_CHECK(it->value().path().data() == data); // the same memory
    }

    // one error, and then the end
    for (const char* const p : { "none", "d/a", "" })
    {
        fs::directory_iterator bad(p);
        VX_CHECK(bad != end && !*bad && bad->error() != err::none);
        VX_CHECK(++bad == end);
        VX_CHECK(list(fs::directory_iterator(p)) == names{ "!" });
    }
    VX_CHECK(fs::directory_iterator("none")->error() == err::resource_not_found);
    VX_CHECK(fs::directory_iterator(string_view(".\0", 2))->error() == err::invalid_argument);

    VX_CHECK(os::fs::remove_file(N("d/sub/c")));
    VX_CHECK(os::fs::remove_directory(N("d/sub")));
    VX_CHECK(os::fs::remove_file(N("d/a")));
    VX_CHECK(os::fs::remove_file(N("d/b.txt")));
    VX_CHECK(os::fs::remove_directory(N("d"))); // it is closed
}

VX_TEST_CASE(test_recursive_directory_iterator)
{
    const fs::recursive_directory_iterator end;

    const os::native_cstring directories[] = { N("t"), N("t/A"), N("t/A/A1"), N("t/A/A2"), N("t/B"), N("t/B/B1"), N("t/C"), N("t/C/C1") };
    const os::native_cstring files[] = { N("t/file_root"), N("t/A/file_a"), N("t/A/A1/file_a1"), N("t/B/B1/file_b1"), N("t/C/file_c") };

    names all;
    for (const auto* const p : directories)
    {
        VX_CHECK(os::fs::create_directory(p));
        all.insert(to_name(p));
    }
    for (const auto* const p : files)
    {
        write_file(p, "");
        all.insert(to_name(p));
    }
    all.erase("t");

    VX_CHECK(list(fs::recursive_directory_iterator("t")) == all);
    VX_CHECK(fs::recursive_directory_iterator("t/A/A2") == end); // empty

    // a directory comes before what is in it, and everything in it is together
    names seen = { "t" };
    for (fs::recursive_directory_iterator it("t/"); it != end; ++it)
    {
        const cpath_view p = it->value().path();
        VX_CHECK(seen.count(to_name(path(p.parent_path()))) == 1);
        VX_CHECK(static_cast<size_t>(std::distance(p.begin(), p.end())) == it.depth() + 2);
        seen.insert(to_name(p));
    }

    // skip one, also in a range-based loop
    names expected = all;
    for (const char* const p : { "t/B/B1", "t/B/B1/file_b1" })
    {
        expected.erase(p);
    }
    names found;
    fs::recursive_directory_iterator walk("t");
    for (const auto& entry : walk)
    {
        found.insert(to_name(entry.value().path()));
        VX_CHECK(walk.recursion_pending());
        if (entry.value().path().filename() == N("B"))
        {
            walk.disable_recursion_pending();
            VX_CHECK(!walk.recursion_pending());
        }
    }
    VX_CHECK(found == expected);

    // leave a directory
    for (fs::recursive_directory_iterator it("t"); it != end;)
    {
        if (it->value().path().filename() == N("B1"))
        {
            it.pop();
            VX_CHECK(it == end || it.depth() == 0);
            VX_CHECK(it == end || to_name(it->value().path()).find("t/B") != 0);
        }
        else
        {
            ++it;
        }
    }
    fs::recursive_directory_iterator top("t");
    top.pop();
    VX_CHECK(top == end);

    // moved in the middle
    fs::recursive_directory_iterator a("t");
    names moved;
    while (a != end)
    {
        moved.insert(to_name(a->value().path()));
        fs::recursive_directory_iterator b = vx::move(a);
        VX_CHECK(a == end);
        ++b;
        a = vx::move(b);
    }
    VX_CHECK(moved == all);

    // one error, and then the end
    for (const char* const p : { "none", "t/file_root", "" })
    {
        VX_CHECK(list(fs::recursive_directory_iterator(p)) == names{ "!" });
    }

    if (make_symlink(N("B"), N("t/link"), true))
    {
        names with_link = all;
        with_link.insert("t/link");
        VX_CHECK(list(fs::recursive_directory_iterator("t")) == with_link);

        with_link.insert("t/link/B1");
        with_link.insert("t/link/B1/file_b1");
        VX_CHECK(list(fs::recursive_directory_iterator("t", fs::directory_options::follow_directory_symlink)) == with_link);
#if defined(VX_OS_WINDOWS)
        VX_CHECK(os::fs::remove_directory(N("t/link")));
#else
        VX_CHECK(os::fs::remove_file(N("t/link")));
#endif
    }

#if !defined(VX_OS_WINDOWS)
    // A directory that can't be opened does not end it. Root can open all of them.
    VX_CHECK(fs::permissions("t/A", fs::file_permissions::none));
    if (!fs::directory_iterator("t/A")->has_value())
    {
        names without = { "!" };
        for (const std::string& name : all)
        {
            if (name.find("t/A/") != 0)
            {
                without.insert(name);
            }
        }
        VX_CHECK(list(fs::recursive_directory_iterator("t")) == without);
    }
    VX_CHECK(fs::permissions("t/A", fs::file_permissions::all));
#endif

    for (const auto* const p : files)
    {
        VX_CHECK(os::fs::remove_file(p));
    }
    for (size_t i = 8; i-- != 0;)
    {
        VX_CHECK(os::fs::remove_directory(directories[i]));
    }
}

int main()
{
    enter();
    const int result = VX_RUN_TESTS();
    leave();
    return result;
}
