// Built twice, as test_std_path_posix and test_std_path_windows, like the tests of os/path.hpp.
// Those test the rules. This tests what the types do with them.

#include "vertex_test/test.hpp"

#include "vertex/base/utility.hpp"
#include "vertex/std/container/hash_map.hpp"
#include "vertex/std/file.hpp"
#include "vertex/std/memory/default_allocator.hpp"
#include "vertex/std/path/path.hpp"
#include "vertex/std/string/static_string.hpp"

#include <cstdio>
#include <iterator>
#include <string>
#include <type_traits>

using namespace vx;

#define N(x) VX_OS_NATIVE_LITERAL(x)

#if defined(VX_DETAIL_OS_WINDOWS_PATH)
    #define WINDOWS_RULES 1
    #define SEP "\\"
#else
    #define WINDOWS_RULES 0
    #define SEP "/"
#endif

using u8path = basic_path<char>;
using u8path_view = basic_path_view<char>;

// == ignores how the separators are written. This does not.
template <typename P>
static bool is(const P& p, const char* text)
{
    return std::string(p.data(), p.size()) == text;
}

//=============================================================================
// types
//=============================================================================

static_assert(std::is_same<path::value_type, os::native_char>::value, "");
static_assert(std::is_nothrow_move_constructible<path>::value && std::is_nothrow_move_assignable<path>::value, "");
static_assert(std::is_trivially_copyable<path_view>::value && std::is_trivially_copyable<cpath_view>::value, "");

// the end of a null-terminated path is null-terminated
static_assert(std::is_same<decltype(path().filename()), cpath_view>::value, "");
static_assert(std::is_same<decltype(cpath_view().relative_path()), cpath_view>::value, "");
static_assert(std::is_same<decltype(path_view().filename()), path_view>::value, "");
static_assert(std::is_same<decltype(cpath_view().extension()), path_view>::value, "");

static_assert(std::is_convertible<path, path_view>::value && std::is_convertible<path, cpath_view>::value, "");
static_assert(std::is_convertible<cpath_view, path_view>::value && !std::is_convertible<path_view, cpath_view>::value, "");
static_assert(!std::is_convertible<str::basic_string_view<os::native_char>, cpath_view>::value, "");
static_assert(!std::is_constructible<path_view, decltype(nullptr)>::value && !std::is_constructible<path, decltype(nullptr)>::value, "");
static_assert(!std::is_constructible<path, int>::value, "");

// does not convert to compare
static_assert(!detail::is_path_comparable<u8path, const char16_t*>::value, "");
static_assert(!detail::is_path_comparable<string, string>::value, "");

static_assert(path_view(N("a/b.txt")).filename() == N("b.txt"), "");
static_assert(path_view(N("a/b.txt")).extension() == path_view(N(".txt")), "");

//=============================================================================
// decomposition
//=============================================================================

template <typename P>
static void check_decomposition(const P& p)
{
    VX_CHECK(is(p.root_name(), "") && !p.has_root_name());
    VX_CHECK(is(p.root_directory(), "/") && p.has_root_directory());
    VX_CHECK(is(p.root_path(), "/") && p.has_root_path());
    VX_CHECK(is(p.relative_path(), "a/b.txt") && p.has_relative_path());
    VX_CHECK(is(p.parent_path(), "/a") && p.has_parent_path());
    VX_CHECK(is(p.filename(), "b.txt") && p.has_filename());
    VX_CHECK(is(p.stem(), "b") && p.has_stem());
    VX_CHECK(is(p.extension(), ".txt") && p.has_extension());
    VX_CHECK(p.is_absolute() == !WINDOWS_RULES && p.is_relative() == !p.is_absolute());
    VX_CHECK(!p.empty() && !p.is_dot_or_dotdot());
}

template <typename P>
static void check_empty(const P& p)
{
    VX_CHECK(p.empty() && p.size() == 0);
    VX_CHECK(!p.has_root_name() && !p.has_root_directory() && !p.has_root_path() && !p.has_relative_path());
    VX_CHECK(!p.has_parent_path() && !p.has_filename() && !p.has_stem() && !p.has_extension());
    VX_CHECK(p.is_relative() && p == p);
}

VX_TEST_CASE(test_decomposition)
{
    const char* const text = "/a/b.txt";
    check_decomposition(u8path_view(text));
    check_decomposition(basic_cpath_view<char>(text));
    check_decomposition(u8path(text));

    check_empty(u8path_view());
    check_empty(basic_cpath_view<char>());
    check_empty(u8path());

    const u8path p(text);
    VX_CHECK(p.filename().c_str() == p.c_str() + 3);
    VX_CHECK(u8path_view("..").is_dot_or_dotdot());

#if WINDOWS_RULES
    const u8path_view drive("c:/a.txt:stream");
    VX_CHECK(is(drive.root_name(), "c:") && is(drive.root_path(), "c:/") && drive.is_absolute());
    VX_CHECK(is(drive.extension(), ".txt") && is(drive.filename(), "a.txt:stream"));
#endif
}

//=============================================================================
// construction
//=============================================================================

VX_TEST_CASE(test_sources)
{
    const char* const text = "a/b";
    const string s(text);

    VX_CHECK(is(u8path(text), text));
    VX_CHECK(is(u8path("a/b"), text));
    VX_CHECK(is(u8path(s), text));
    VX_CHECK(is(u8path(string_view("a/b/c", 3)), text));
    VX_CHECK(is(u8path(static_string<8>(text)), text));
    VX_CHECK(is(u8path(std::string(text)), text));
    VX_CHECK(is(u8path(u8path_view(text)), text));
    VX_CHECK(is(u8path(basic_cpath_view<char>(text)), text));
    VX_CHECK(is(u8path(u"a/b"), text)); // converted

    // moved, not copied
    string moved(1000, 'x');
    const char* const data = moved.data();
    u8path p(vx::move(moved));
    VX_CHECK(p.data() == data);
    u8path q = vx::move(p);
    VX_CHECK(q.data() == data);

    p = text;
    VX_CHECK(is(p, text));
    p = u"c";
    VX_CHECK(is(p, "c"));
    p = q;
    VX_CHECK(p == q && p.data() != q.data());

    // other characters
    const basic_path<char16_t> wide("\xC3\xA9/b");
    VX_CHECK(wide.native() == u"\u00E9/b");
    VX_CHECK(is(u8path(wide), "\xC3\xA9/b"));
}

VX_TEST_CASE(test_errors)
{
    const char16_t bad[] = { 'a', 0xD800, 0 };
    VX_CHECK(u8path::create(bad).error() == err::invalid_data);
    VX_CHECK(is(u8path::create(u"a").value(), "a"));

    u8path p("a/b.c");
    VX_CHECK(p.assign(bad) == err::invalid_data);
    VX_CHECK(p.append(bad) == err::invalid_data);
    VX_CHECK(p.concat(bad) == err::invalid_data);
    VX_CHECK(p.replace_filename(bad) == err::invalid_data);
    VX_CHECK(p.replace_extension(bad) == err::invalid_data);
    VX_CHECK(is(p, "a/b.c")); // did not change
}

//=============================================================================
// modifiers
//=============================================================================

VX_TEST_CASE(test_append)
{
    VX_CHECK(is(u8path("a") / "b", "a" SEP "b"));
    VX_CHECK(is(u8path("a/") / "b", "a/b"));
    VX_CHECK(is(u8path("a") / "", "a" SEP));
    VX_CHECK(is(u8path() / "b", "b"));
    VX_CHECK(is(u8path("a") / u"b" / string("c"), "a" SEP "b" SEP "c"));
    VX_CHECK(is("a" / u8path("b"), "a" SEP "b"));
    VX_CHECK(is(u8path("a/b").parent_path() / "c", "a" SEP "c"));
    VX_CHECK(is(u8path("a/b").filename() / u8path("c"), "b" SEP "c"));

#if WINDOWS_RULES
    VX_CHECK(is(u8path("a") / "c:/b", "c:/b"));
    VX_CHECK(is(u8path("c:/long/path") / "/b", "c:/b"));
    VX_CHECK(is(u8path("c:") / "b", "c:b"));
#else
    VX_CHECK(is(u8path("a/long/path") / "/b", "/b"));
#endif

    u8path p("a");
    p += ".b";
    p += u"c";
    VX_CHECK(is(p, "a.bc"));
    VX_CHECK(p.concat("") && is(p, "a.bc"));

    const u8path a("a");
    VX_CHECK(is(a / "b", "a" SEP "b") && is(a, "a"));
}

VX_TEST_CASE(test_modifiers)
{
    u8path p("a/b.txt");
    VX_CHECK(p.replace_extension("c") && is(p, "a/b.c"));
    VX_CHECK(p.replace_extension(".long") && is(p, "a/b.long"));
    VX_CHECK(p.replace_extension("") && is(p, "a/b"));
    VX_CHECK(p.replace_extension("txt") && is(p, "a/b.txt"));
    VX_CHECK(is(p.remove_extension(), "a/b"));
    VX_CHECK(p.replace_filename("longer") && is(p, "a/longer"));
    VX_CHECK(p.replace_filename("c") && is(p, "a/c"));
    VX_CHECK(is(p.remove_filename(), "a/"));
    VX_CHECK(is(p.pop_back(), "a"));
    VX_CHECK(is(p.pop_back(), ""));

    // nothing to remove
    VX_CHECK(is(p.pop_back().remove_filename().remove_extension().make_preferred(), ""));
    VX_CHECK(p.replace_filename("a") && is(p, "a"));
    p.clear();
    VX_CHECK(p.empty() && *p.c_str() == 0);

    VX_CHECK(p.reserve(100) && p.capacity() >= 100 && p.empty());
    const char* const data = p.data();
    p = "a/b";
    VX_CHECK(p.data() == data);
    VX_CHECK(p.release() == string("a/b") && p.empty() && p.capacity() == 0);

    p = "a/b\\c";
    VX_CHECK(is(p.make_preferred(), WINDOWS_RULES ? "a\\b\\c" : "a/b\\c"));
}

// From the tests of the old path
VX_TEST_CASE(test_more_modifiers)
{
    u8path p;
    p += u8path("abc");
    p += "def";
    p += std::string("ghi");
    p += string_view("jkl");
    p += 'm';
    VX_CHECK(is(p, "abcdefghijklm"));

    struct test
    {
        const char* input;
        const char* expected;
    };

    const test filenames[] = {
        { "",                      ""             },
        { "/",                     "/"            },
        { "hello/there/",          "hello/there/" },
        { "hello/there",           "hello/"       },
        { "hello/there.txt",       "hello/"       },
        { "hello/there:extension", "hello/"       },
#if WINDOWS_RULES
        { "c:",                    "c:"           },
        { "c:my_file.",            "c:"           },
        { "c:/",                   "c:/"          },
        { "c:.",                   "c:"           },
        { "c:hello.txt",           "c:"           },
#endif
    };
    for (const test& t : filenames)
    {
        VX_CHECK(is(u8path(t.input).remove_filename(), t.expected));
    }

    // without the extension, and with another one
    struct
    {
        const char* input;
        const char* removed;
        const char* replaced;
    } const extensions[] = {
        { "",                 "",         ".new"         },
        { ".",                ".",        "..new"        },
        { "..",               "..",       "...new"       },
        { "...",              "..",       "...new"       },
        { "/.config",         "/.config", "/.config.new" }, // files that start with a dot are special
        { ".txt",             ".txt",     ".txt.new"     },
        { "hello",            "hello",    "hello.new"    },
        { "hello.txt",        "hello",    "hello.new"    },
        { "/hello.txt:bonus", "/hello",   "/hello.new"   },
    };
    for (const auto& t : extensions)
    {
        VX_CHECK(is(u8path(t.input).remove_extension(), t.removed));
        p = t.input;
        VX_CHECK(p.replace_extension(".new") && is(p, t.replaced));
    }

    VX_CHECK(is(u8path("//").pop_back(), "/") && is(u8path("/cat//dog//").pop_back(), "/cat//dog"));
    VX_CHECK(is(u8path("///a/b\\c").make_preferred(), WINDOWS_RULES ? "\\\\\\a\\b\\c" : "///a/b\\c"));
}

// Arguments that are a part of the path that changes
VX_TEST_CASE(test_alias)
{
    u8path p("a/b.c");
    p /= p;
    VX_CHECK(is(p, "a/b.c" SEP "a/b.c"));
    p = p.filename();
    VX_CHECK(is(p, "b.c"));
    p += p.extension();
    VX_CHECK(is(p, "b.c.c"));
    VX_CHECK(p.replace_extension(p.filename()) && is(p, "b.c.b.c.c"));

    p = "a/file.txt";
    VX_CHECK(p.replace_filename(p.stem()) && is(p, "a/file"));
    VX_CHECK(p.replace_extension(p.filename()) && is(p, "a/file.file"));
    VX_CHECK(p.assign(p) && is(p, "a/file.file"));

    // keeps nothing of the left side
    p = "/long/a";
    p /= u8path_view(p.data() + 5, 2);
    VX_CHECK(is(p, "/a"));
}

//=============================================================================
// compare
//=============================================================================

VX_TEST_CASE(test_compare)
{
    const u8path p("a//b");

    VX_CHECK(p == u8path("a/b") && p == u8path_view("a/b") && p == basic_cpath_view<char>("a/b"));
    VX_CHECK(p == "a/b" && "a/b" == p && p == string("a/b") && std::string("a/b") == p);
    VX_CHECK(u8path_view("a/b") == basic_cpath_view<char>("a//b"));
    VX_CHECK((p == "a\\b") == (WINDOWS_RULES != 0));

    // nothing is resolved
    VX_CHECK(p != "a/./b" && p != "a/b/" && p != "A/b" && p != "/a/b");

    VX_CHECK(p < "a/c" && p <= "a/b" && "a/c" > p && p >= "a/b");
    VX_CHECK(p.compare("a/a") > 0 && p.compare("a/b") == 0 && p.compare("a/b/c") < 0);
    VX_CHECK(u8path("a/b") < "a-b"); // by element, so not like the strings
}

//=============================================================================
// memory
//=============================================================================

static size_t memory_left = 0;
static size_t allocations = 0;

template <typename T>
struct limited_allocator : mem::default_allocator<T>
{
    using base = mem::default_allocator<T>;

    template <typename U>
    struct rebind
    {
        using other = limited_allocator<U>;
    };

    T* allocate(size_t n)
    {
        ++allocations;
        return (n * sizeof(T) <= memory_left) ? base::allocate(n) : nullptr;
    }

    T* reallocate(T* p, size_t old_n, size_t n)
    {
        ++allocations;
        return (n * sizeof(T) <= memory_left) ? base::reallocate(p, old_n, n) : nullptr;
    }
};

VX_TEST_CASE(test_out_of_memory)
{
    using limited_path = basic_path<char, limited_allocator<char>>;
    const std::string text(1000, 'x');

    memory_left = 100;
    VX_CHECK(limited_path::create(text).error() == err::out_of_memory);

    limited_path p("a/b.c");
    VX_CHECK(p.assign(text) == err::out_of_memory);
    VX_CHECK(p.append(text) == err::out_of_memory);
    VX_CHECK(p.concat(text) == err::out_of_memory);
    VX_CHECK(p.replace_filename(text) == err::out_of_memory);
    VX_CHECK(p.replace_extension(text) == err::out_of_memory);
    VX_CHECK(is(p, "a/b.c")); // did not change

    memory_left = 10000;
    VX_CHECK(p.append(text) && p.size() == 1006);
    VX_CHECK(is(limited_path("a") / u8path("b"), "a" SEP "b"));
}

//=============================================================================
// elements
//=============================================================================

static_assert(std::is_same<std::iterator_traits<path::iterator>::iterator_category, std::input_iterator_tag>::value, "");
static_assert(std::is_same<path::iterator::value_type, path_view>::value, "");
static_assert(std::is_same<path::iterator, path_view::iterator>::value, "");

VX_TEST_CASE(test_iterator)
{
    VX_CHECK(u8path::iterator() == u8path::iterator());
    VX_CHECK(u8path().begin() == u8path().end());
    VX_CHECK(u8path_view().begin() == u8path_view().end());

    const u8path p("/a//b/");
    const char* const expected[] = { "/", "a", "b", "" };
    size_t n = 0;
    for (const u8path_view element : p)
    {
        VX_CHECK(n < 4 && is(element, expected[n]));
        ++n;
    }
    VX_CHECK(n == 4);

    auto it = p.begin();
    VX_CHECK(it->has_root_directory() && it != p.end());
    VX_CHECK(is(*it++, "/") && is(*it, "a") && is(*++it, "b"));

    // joined, they are the path again
    u8path joined;
    for (const u8path_view element : p)
    {
        joined /= element;
    }
    VX_CHECK(joined == p);
}

//=============================================================================
// generation
//=============================================================================

VX_TEST_CASE(test_normal)
{
    u8path p("a//b/../c/.");
    VX_CHECK(is(p.lexically_normal().value(), "a" SEP "c" SEP));
    VX_CHECK(is(p, "a//b/../c/."));

    const char* const data = p.data();
    VX_CHECK(is(p.normalize(), "a" SEP "c" SEP));
    VX_CHECK(p.data() == data); // in place

    VX_CHECK(is(u8path().normalize(), "") && is(u8path("a/..").normalize(), "."));
    VX_CHECK(u8path().lexically_normal().value().empty());
}

VX_TEST_CASE(test_relative)
{
    VX_CHECK(is(u8path("a/b/c").lexically_relative("a/x/y").value(), ".." SEP ".." SEP "b" SEP "c"));
    VX_CHECK(is(u8path("a").lexically_relative("a").value(), "."));
    VX_CHECK(u8path("a").lexically_relative("/a").value().empty());

    // a part of the same path
    const u8path p("a/b/c");
    VX_CHECK(is(p.lexically_relative(p.parent_path()).value(), "c"));
}

VX_TEST_CASE(test_proximate)
{
    struct
    {
        const char* input;
        const char* base;
        const char* expected;
    } const tests[] = {
        { "", "", "." },
        { "/a/d", "/a/b/c", "../../d" },
        { "/a/b/c", "/a/d", "../b/c" },
        { "a/b/c", "a", "b/c" },
        { "a/b/c", "a/b/c/x/y", "../.." },
        { "a/b/c", "a/b/c", "." },
        { "a/b", "c/d", "../../a/b" },
#if defined(VX_DETAIL_OS_WINDOWS_PATH)
        { "C:/Temp", "D:/Temp", "C:/Temp" },
        { "C:/Temp", "Temp", "C:/Temp" },
        { "Temp", "C:/Temp", "Temp" },
        { "C:Temp1", "C:Temp2", "../Temp1" },
#else
        { "/Temp", "Temp", "/Temp" },
        { "Temp", "/Temp", "Temp" },
        { "/Temp1", "/Temp2", "../Temp1" },
#endif
        { "one", "/two", "one" },
        { "cat", "../../../meow", "cat" },
        { "cat", "../../../meow/././././.", "cat" },
        { "a/b/c/x/y/z", "a/b/c/d/./e/../f/g", "../../../x/y/z" },
        { "a/b/c/x/y/z", "a/b/c/d/./e/../f/g/../../..", "x/y/z" },
        // https://cplusplus.github.io/LWG/issue3070
        { "/a:/b:", "/a:/c:", "../b:" },
#if defined(VX_DETAIL_OS_WINDOWS_PATH)
        { R"(\\?\a:\meow)", R"(\\?\a:\meow)", "." },
        { R"(\\?\a:\meow\a\b)", R"(\\?\a:\meow)", "a/b" },
        { R"(\\?\a:\meow)", R"(\\?\a:\meow\a\b)", "../.." },
        { R"(a:\meow)", R"(\\?\a:\meow)", R"(a:\meow)" },
        { R"(\\?\a:\meow)", R"(a:\meow)", R"(\\?\a:\meow)" },
#endif
    };

    for (const auto& t : tests)
    {
        VX_CHECK(u8path(t.input).lexically_proximate(t.base).value() == t.expected);
    }
}

// One allocation for the result, and none for anything else
VX_TEST_CASE(test_allocations)
{
    using counted_path = basic_path<char, limited_allocator<char>>;
    memory_left = 10000;

    // too long for a small buffer, if the string gets one
    counted_path p(std::string(300, 'a') + "/./b/../c/d");
    const counted_path base(std::string(300, 'a') + "/x/y");

    allocations = 0;
    VX_CHECK(p.lexically_normal().value().size() == 304);
    VX_CHECK(allocations == 1);

    allocations = 0;
    VX_CHECK(!p.lexically_relative(base).value().empty());
    VX_CHECK(allocations == 1);

    allocations = 0;
    VX_CHECK(!p.lexically_proximate(base).value().empty());
    VX_CHECK(p.lexically_proximate("/").value() == p);
    VX_CHECK(allocations == 2);

    allocations = 0;
    size_t n = 0;
    for (const u8path_view element : p)
    {
        n += element.size();
    }
    VX_CHECK(n == 306 && p.normalize().size() == 304);
    VX_CHECK(allocations == 0);

    memory_left = 10;
    VX_CHECK(p.lexically_normal().error() == err::out_of_memory);
    VX_CHECK(p.lexically_relative(base).error() == err::out_of_memory);
    VX_CHECK(p.lexically_proximate("/").error() == err::out_of_memory);
}

//=============================================================================
// hash
//=============================================================================

VX_TEST_CASE(test_hash)
{
    const auto hash_of = [](const char* p)
    {
        const hash_t h = hash<u8path_view>()(u8path_view(p));
        VX_SOFT_CHECK(h == hash<u8path>()(u8path(p)) && h == hash<basic_cpath_view<char>>()(basic_cpath_view<char>(p)));
        return h;
    };

    // the same for equal paths, and almost surely not for others
    const char* const paths[] = { "", "/", "//", "a", "/a", "//a", "a/", "a//", "a/b", "a//b", "a\\b", "ab", "b/a", "A", "c:", "c:/", "c:\\", "c:a", "c:/a", "//s/a", "\\\\s\\a", "//s", "a/./b", "." };
    for (const char* const a : paths)
    {
        for (const char* const b : paths)
        {
            VX_CHECK((hash_of(a) == hash_of(b)) == (u8path_view(a) == b));
        }
    }

    flat_map<u8path, int> map;
    map[u8path("a/b")] = 1;
    map[u8path("a//b")] = 2;
    VX_CHECK(map.size() == 1 && map[u8path("a/b")] == 2);
}

//=============================================================================
// with the system
//=============================================================================

VX_TEST_CASE(test_open_file)
{
    const path p(N("vx_test_path.tmp"));

    file f;
    VX_CHECK(f.open(p, file::mode::write));
    VX_CHECK(f.reopen(cpath_view(p), file::mode::read));
    VX_CHECK(f.reopen(path_view(N("vx_test_path.tmpxx"), 16), file::mode::read)); // not null-terminated
    VX_CHECK(f.reopen(u8path("vx_test_path.tmp"), file::mode::read));
    f.close();
    std::remove("vx_test_path.tmp");

    // no copy
    VX_STATIC_CHECK(sizeof(native_cstring_arg<path>) == sizeof(void*));
    VX_STATIC_CHECK(sizeof(native_cstring_arg<cpath_view>) == sizeof(void*));
}

int main()
{
    return VX_RUN_TESTS();
}
