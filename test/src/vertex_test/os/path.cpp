// Built twice, as test_os_path_posix and test_os_path_windows, so that both sets of rules are
// tested on every platform. They can't be in one program: the rules are picked by a macro, and
// the functions have the same names for both. Only the native character depends on the platform.

#include "vertex_test/os/tools.hpp"

#include "vertex/base/traits/bool_constant.hpp"
#include "vertex/base/traits/declval.hpp"
#include "vertex/base/traits/make_void.hpp"
#include "vertex/os/path.hpp"

using namespace vx;
using namespace vx::os;

#if defined(VX_DETAIL_OS_WINDOWS_PATH)
    #define WINDOWS_RULES 1
#else
    #define WINDOWS_RULES 0
#endif

//=============================================================================
// helpers
//=============================================================================

static native_string get(const native_string& p, path::substring s)
{
    return p.substr(s.pos, s.size);
}

// Says which row of a table failed
static bool report(bool passed, const native_string& a, const native_string& b, const char* what)
{
    if (!passed)
    {
        std::printf("    \"%s\" \"%s\": wrong %s\n", narrow(a).c_str(), narrow(b).c_str(), what);
    }
    return passed;
}

static int sign(int x)
{
    return (x > 0) - (x < 0);
}

// The same text in other characters. Only for ASCII.
template <typename C>
static std::basic_string<C> convert(const native_string& s)
{
    std::basic_string<C> result;
    for (const native_char c : s)
    {
        result += static_cast<C>(c);
    }
    return result;
}

static bool operator==(path::substring a, path::substring b)
{
    return a.pos == b.pos && a.size == b.size;
}

// The rules don't depend on the type of the characters
template <typename C>
static bool parses_the_same(const native_string& native)
{
    const std::basic_string<C> other = convert<C>(native);
    const native_cstring a = native.c_str();
    const C* const b = other.c_str();
    const size_t n = native.size();

    return path::parse_root_name(a, n) == path::parse_root_name(b, n) &&
        path::parse_root_directory(a, n) == path::parse_root_directory(b, n) &&
        path::parse_root_path(a, n) == path::parse_root_path(b, n) &&
        path::parse_relative_path(a, n) == path::parse_relative_path(b, n) &&
        path::parse_parent_path(a, n) == path::parse_parent_path(b, n) &&
        path::parse_filename(a, n) == path::parse_filename(b, n) &&
        path::parse_stem(a, n) == path::parse_stem(b, n) &&
        path::parse_extension(a, n) == path::parse_extension(b, n) &&
        path::find_pop_back_end(a, n) == path::find_pop_back_end(b, n) &&
        path::is_absolute(a, n) == path::is_absolute(b, n);
}

template <typename C>
static int compare_as(const native_string& lhs, const native_string& rhs)
{
    const std::basic_string<C> l = convert<C>(lhs);
    const std::basic_string<C> r = convert<C>(rhs);
    return sign(path::compare(l.c_str(), l.size(), r.c_str(), r.size()));
}

//=============================================================================
// decomposition
//=============================================================================

// Most of the tables come from the tests of the MSVC STL:
// https://github.com/microsoft/STL/blob/fc15609a0f2ae2a134c34e7c9a13977994f37367/tests/std/tests/P0218R1_filesystem/test.cpp#L217

struct decomposition
{
    native_cstring input;
    native_cstring root_name;
    native_cstring root_directory;
    native_cstring relative_path;
    native_cstring parent_path;
    native_cstring filename;
    bool absolute;
};

// clang-format off
static const decomposition decompositions[] = {
    // basic empty path
    { N(""), N(""), N(""), N(""), N(""), N(""), false },
    // basic short relative path
    { N("h"), N(""), N(""), N("h"), N(""), N("h"), false },
    // basic relative path
    { N("hi"), N(""), N(""), N("hi"), N(""), N("hi"), false },
    // empty drive-relative path
#if defined(VX_DETAIL_OS_WINDOWS_PATH)
    { N("c:"), N("c:"), N(""), N(""), N("c:"), N(""), false },
    { N("C:"), N("C:"), N(""), N(""), N("C:"), N(""), false },
#else
    { N("c:"), N(""), N(""), N("c:"), N(""), N("c:"), false },
    { N("C:"), N(""), N(""), N("C:"), N(""), N("C:"), false },
#endif
    // non-empty drive-relative path
#if defined(VX_DETAIL_OS_WINDOWS_PATH)
    { N("c:dog"), N("c:"), N(""), N("dog"), N("c:"), N("dog"), false },
#else
    { N("c:dog"), N(""), N(""), N("c:dog"), N(""), N("c:dog"), false },
#endif
    // malformed drive
    { N("cc:dog"), N(""), N(""), N("cc:dog"), N(""), N("cc:dog"), false },
    { N("::dog"), N(""), N(""), N("::dog"), N(""), N("::dog"), false },
    { N(" :dog"), N(""), N(""), N(" :dog"), N(""), N(" :dog"), false },
    { N(":dog"), N(""), N(""), N(":dog"), N(""), N(":dog"), false },
#if defined(VX_DETAIL_OS_WINDOWS_PATH)
    { N(R"(\:dog)"), N(""), N(R"(\)"), N(":dog"), N(R"(\)"), N(":dog"), false },
    { N(R"(\:\dog)"), N(""), N(R"(\)"), N(R"(:\dog)"), N(R"(\:)"), N("dog"), false },
    { N(R"(1:\dog)"), N(""), N(""), N(R"(1:\dog)"), N(R"(1:)"), N("dog"), false },
#else
    { N(R"(\:dog)"), N(""), N(""), N(R"(\:dog)"), N(""), N(R"(\:dog)"), false },
    { N(R"(\:\dog)"), N(""), N(""), N(R"(\:\dog)"), N(""), N(R"(\:\dog)"), false },
    { N(R"(1:\dog)"), N(""), N(""), N(R"(1:\dog)"), N(""), N(R"(1:\dog)"), false },
#endif
    // current drive root relative path
    { N("Dev/msvc"), N(""), N(""), N("Dev/msvc"), N("Dev"), N("msvc"), false },
#if defined(VX_DETAIL_OS_WINDOWS_PATH)
    { N(R"(\Dev\msvc)"), N(""), N(R"(\)"), N(R"(Dev\msvc)"), N(R"(\Dev)"), N("msvc"), false },
    { N(R"(\Dev\msvc\)"), N(""), N(R"(\)"), N(R"(Dev\msvc\)"), N(R"(\Dev\msvc)"), N(""), false },
#else
    { N("Dev/msvc/"), N(""), N(""), N("Dev/msvc/"), N("Dev/msvc"), N(""), false },
#endif
    // absolute path
#if defined(VX_DETAIL_OS_WINDOWS_PATH)
    { N(R"(c:\)"), N("c:"), N(R"(\)"), N(""), N(R"(c:\)"), N(""), true },
    { N("c:/"), N("c:"), N("/"), N(""), N("c:/"), N(""), true },
#else
    { N("/"), N(""), N("/"), N(""), N("/"), N(""), true },
    { N(R"(\)"), N(""), N(""), N(R"(\)"), N(""), N(R"(\)"), false },
#endif
    // usual path form
#if defined(VX_DETAIL_OS_WINDOWS_PATH)
    { N(R"(c:\cat\dog\elk)"), N("c:"), N(R"(\)"), N(R"(cat\dog\elk)"), N(R"(c:\cat\dog)"), N("elk"), true },
    { N(R"(c:\cat\dog\elk\)"), N("c:"), N(R"(\)"), N(R"(cat\dog\elk\)"), N(R"(c:\cat\dog\elk)"), N(""), true },
    { N(R"(c:/cat\dog\elk)"), N("c:"), N(R"(/)"), N(R"(cat\dog\elk)"), N(R"(c:/cat\dog)"), N("elk"), true },
    { N(R"(c:\cat\dog/elk/)"), N("c:"), N(R"(\)"), N(R"(cat\dog/elk/)"), N(R"(c:\cat\dog/elk)"), N(""), true },
#else
    { N("/cat/dog/elk"), N(""), N("/"), N("cat/dog/elk"), N("/cat/dog"), N("elk"), true},
    { N("/cat/dog/elk/"), N(""), N("/"), N("cat/dog/elk/"), N("/cat/dog/elk"), N(""), true },
#endif
    // extra long root-directory
#if defined(VX_DETAIL_OS_WINDOWS_PATH)
    { N(R"(c:\\\\\cat\dog\elk)"), N("c:"), N(R"(\\\\\)"), N(R"(cat\dog\elk)"), N(R"(c:\\\\\cat\dog)"), N("elk"), true },
#else
    { N("//////cat/dog/elk"), N(""), N("//////"), N("cat/dog/elk"), N("//////cat/dog"), N("elk"), true },
#endif
    // Special cases
#if defined(VX_DETAIL_OS_WINDOWS_PATH)
    // "\\?\"
    { N(R"(\\?\)"), N(R"(\\?)"), N(R"(\)"), N(""), N(R"(\\?\)"), N(""), true },
    { N(R"(\\?\x)"), N(R"(\\?)"), N(R"(\)"), N("x"), N(R"(\\?\)"), N("x"), true },
    // with extra trailing \, not the special prefix any longer, but becomes the \\server form:
    { N(R"(\\?\\)"), N(R"(\\?)"), N(R"(\\)"), N(""), N(R"(\\?\\)"), N(""), true },
    // also "\\.\" special prefix
    { N(R"(\\.\x)"), N(R"(\\.)"), N(R"(\)"), N("x"), N(R"(\\.\)"), N("x"), true },
    // also "\??\" special prefix
    { N(R"(\??\x)"), N(R"(\??)"), N(R"(\)"), N("x"), N(R"(\??\)"), N("x"), true },
    // adding an extra trailing \ to this one makes it become a root relative path:
    { N(R"(\??\\)"), N(""), N(R"(\)"), N(R"(??\\)"), N(R"(\??)"), N(""), false },
    // not special (more follow)
    { N(R"(\x?\x)"), N(""), N(R"(\)"), N(R"(x?\x)"), N(R"(\x?)"), N("x"), false },
    { N(R"(\?x\x)"), N(""), N(R"(\)"), N(R"(?x\x)"), N(R"(\?x)"), N("x"), false },
    { N(R"(\\x\x)"), N(R"(\\x)"), N(R"(\)"), N(R"(x)"), N(R"(\\x\)"), N("x"), true },
    { N(R"(\??)"), N(R"()"), N(R"(\)"), N(R"(??)"), N(R"(\)"), N("??"), false },
    { N(R"(\???)"), N(R"()"), N(R"(\)"), N(R"(???)"), N(R"(\)"), N("???"), false },
    { N(R"(\????)"), N(R"()"), N(R"(\)"), N(R"(????)"), N(R"(\)"), N("????"), false },
    // became \\server form
    { N(R"(\\.xx)"), N(R"(\\.xx)"), N(""), N(""), N(R"(\\.xx)"), N(""), true },
#else
    { N(R"(\\?\)"), N(""), N(""), N(R"(\\?\)"), N(""), N(R"(\\?\)"), false },
    { N(R"(\\.\)"), N(""), N(""), N(R"(\\.\)"), N(""), N(R"(\\.\)"), false },
    { N(R"(\??\)"), N(""), N(""), N(R"(\??\)"), N(""), N(R"(\??\)"), false },
#endif
    // network path
#if defined(VX_DETAIL_OS_WINDOWS_PATH)
    { N(R"(\\server\share)"), N(R"(\\server)"), N(R"(\)"), N("share"), N(R"(\\server\)"), N("share"), true },
    { N(R"(/\server\share)"), N(R"(/\server)"), N(R"(\)"), N("share"), N(R"(/\server\)"), N("share"), true },
    { N(R"(/\server/share)"), N(R"(/\server)"), N(R"(/)"), N("share"), N(R"(/\server/)"), N("share"), true },
    { N(R"(//server\share)"), N(R"(//server)"), N(R"(\)"), N("share"), N(R"(//server\)"), N("share"), true },
    { N(R"(//server/share)"), N(R"(//server)"), N(R"(/)"), N("share"), N(R"(//server/)"), N("share"), true },
    { N(R"(\/server\share)"), N(R"(\/server)"), N(R"(\)"), N("share"), N(R"(\/server\)"), N("share"), true },
    { N(R"(\/server/share)"), N(R"(\/server)"), N(R"(/)"), N("share"), N(R"(\/server/)"), N("share"), true },
    // \\\ doesn't fall into \\server, becomes a current drive root relative path:
    { N(R"(\\\\)"), N(""), N(R"(\\\\)"), N(""), N(R"(\\\\)"), N(""), false },
    { N(R"(\\\dog)"), N(""), N(R"(\\\)"), N("dog"), N(R"(\\\)"), N("dog"), false },
#else
    { N(R"(\\server)"), N(""), N(""), N(R"(\\server)"), N(""), N(R"(\\server)"), false },
#endif
    // document that we don't treat \\?\UNC special even if MSDN does:
#if defined(VX_DETAIL_OS_WINDOWS_PATH)
    { N(R"(\\?\UNC\server\share)"), N(R"(\\?)"), N(R"(\)"), N(R"(UNC\server\share)"), N(R"(\\?\UNC\server)"), N("share"), true },
    // other similar cases
    { N(R"(\\?\UNC)"), N(R"(\\?)"), N(R"(\)"), N(R"(UNC)"), N(R"(\\?\)"), N("UNC"), true },
    { N(R"(\\?\UNC\server)"), N(R"(\\?)"), N(R"(\)"), N(R"(UNC\server)"), N(R"(\\?\UNC)"), N("server"), true },
    { N(R"(\\?\UNC\server\)"), N(R"(\\?)"), N(R"(\)"), N(R"(UNC\server\)"), N(R"(\\?\UNC\server)"), N(""), true },
    { N(R"(\\?\UNC\\)"), N(R"(\\?)"), N(R"(\)"), N(R"(UNC\\)"), N(R"(\\?\UNC)"), N(""), true },
#endif
    // driver letter after special prefix
    // https://cplusplus.github.io/LWG/issue3699
#if defined(VX_DETAIL_OS_WINDOWS_PATH)
    { N(R"(\\.\C:\attempt_at_relative)"), N(R"(\\.\C:)"), N(R"(\)"), N(R"(attempt_at_relative)"), N(R"(\\.\C:\)"), N("attempt_at_relative"), true },
    { N(R"(\\.\C:attempt_at_relative)"), N(R"(\\.\C:)"), N(R"()"), N(R"(attempt_at_relative)"), N(R"(\\.\C:)"), N("attempt_at_relative"), true },
    { N(R"(\\?\C:\attempt_at_relative)"), N(R"(\\?\C:)"), N(R"(\)"), N(R"(attempt_at_relative)"), N(R"(\\?\C:\)"), N("attempt_at_relative"), true },
    { N(R"(\\?\C:attempt_at_relative)"), N(R"(\\?\C:)"), N(R"()"), N(R"(attempt_at_relative)"), N(R"(\\?\C:)"), N("attempt_at_relative"), true },
    { N(R"(\??\C:\attempt_at_relative)"), N(R"(\??\C:)"), N(R"(\)"), N(R"(attempt_at_relative)"), N(R"(\??\C:\)"), N("attempt_at_relative"), true },
    { N(R"(\??\C:attempt_at_relative)"), N(R"(\??\C:)"), N(R"()"), N(R"(attempt_at_relative)"), N(R"(\??\C:)"), N("attempt_at_relative"), true },
#endif
    // other interesting user-submitted test cases:
#if defined(VX_DETAIL_OS_WINDOWS_PATH)
    { N(R"(\)"), N(""), N(R"(\)"), N(""), N(R"(\)"), N(""), false },
    { N(R"(\\)"), N(""), N(R"(\\)"), N(""), N(R"(\\)"), N(""), false },
    { N(R"(\\\)"), N(""), N(R"(\\\)"), N(""), N(R"(\\\)"), N(""), false },
    { N(R"(\\\.)"), N(""), N(R"(\\\)"), N("."), N(R"(\\\)"), N("."), false },
    { N(R"(\\\..)"), N(""), N(R"(\\\)"), N(".."), N(R"(\\\)"), N(".."), false },
    { N(R"(\\\.\)"), N(""), N(R"(\\\)"), N(R"(.\)"), N(R"(\\\.)"), N(""), false },
    { N(R"(\\\..\)"), N(""), N(R"(\\\)"), N(R"(..\)"), N(R"(\\\..)"), N(""), false },
    { N("/"), N(""), N("/"), N(""), N("/"), N(""), false },
    { N("//"), N(""), N("//"), N(""), N("//"), N(""), false },
    { N("///"), N(""), N("///"), N(""), N("///"), N(""), false },
    { N(R"(\/)"), N(""), N(R"(\/)"), N(""), N(R"(\/)"), N(""), false },
    { N("/c"), N(""), N("/"), N("c"), N("/"), N("c"), false },
    { N("/c:"), N(""), N("/"), N("c:"), N("/"), N("c:"), false },
    { N(".."), N(""), N(""), N(".."), N(""), N(".."), false },
    { N(R"(\.)"), N(""), N(R"(\)"), N("."), N(R"(\)"), N("."), false },
    { N("/."), N(""), N("/"), N("."), N("/"), N("."), false },
    { N(R"(\..)"), N(""), N(R"(\)"), N(".."), N(R"(\)"), N(".."), false },
    { N(R"(\..\..)"), N(""), N(R"(\)"), N(R"(..\..)"), N(R"(\..)"), N(".."), false },
    { N(R"(c:\..)"), N("c:"), N(R"(\)"), N(".."), N(R"(c:\)"), N(".."), true },
    { N("c:.."), N("c:"), N(""), N(".."), N("c:"), N(".."), false },
    { N(R"(c:..\..)"), N("c:"), N(""), N(R"(..\..)"), N(R"(c:..)"), N(".."), false },
    { N(R"(c:\..\..)"), N("c:"), N(R"(\)"), N(R"(..\..)"), N(R"(c:\..)"), N(".."), true },
    { N(R"(\\server\..)"), N(R"(\\server)"), N(R"(\)"), N(R"(..)"), N(R"(\\server\)"), N(".."), true },
    { N(R"(\\server\share\..\..)"), N(R"(\\server)"), N(R"(\)"), N(R"(share\..\..)"), N(R"(\\server\share\..)"), N(".."), true },
    { N(R"(\\server\.\share)"), N(R"(\\server)"), N(R"(\)"), N(R"(.\share)"), N(R"(\\server\.)"), N("share"), true },
    { N(R"(\\server\.\..\share)"), N(R"(\\server)"), N(R"(\)"), N(R"(.\..\share)"), N(R"(\\server\.\..)"), N("share"), true },
    { N(R"(\..\../)"), N(""), N(R"(\)"), N(R"(..\../)"), N(R"(\..\..)"), N(""), false },
    { N(R"(\\..\../)"), N(R"(\\..)"), N(R"(\)"), N(R"(../)"), N(R"(\\..\..)"), N(""), true },
    { N(R"(\\\..\../)"), N(""), N(R"(\\\)"), N(R"(..\../)"), N(R"(\\\..\..)"), N(""), false },
    { N(R"(\\?/)"), N(R"(\\?)"), N(R"(/)"), N(""), N(R"(\\?/)"), N(""), true },
    { N(R"(\/?/)"), N(R"(\/?)"), N(R"(/)"), N(""), N(R"(\/?/)"), N(""), true },
    { N("//?/"), N("//?"), N("/"), N(""), N("//?/"), N(""), true },
    { N("//server"), N("//server"), N(""), N(""), N("//server"), N(""), true },
    { N("[:/abc"), N(""), N(""), N("[:/abc"), N("[:"), N("abc"), false },
#else
    { N("//"), N(""), N("//"), N(""), N("//"), N(""), true },
    { N("///"), N(""), N("///"), N(""), N("///"), N(""), true },
    { N(R"(\/)"), N(""), N(""), N(R"(\/)"), N(R"(\)"), N(""), false },
    { N(R"(/\)"), N(""), N("/"), N(R"(\)"), N("/"), N(R"(\)"), true },
    { N("/c"), N(""), N("/"), N("c"), N("/"), N("c"), true },
    { N("/c:"), N(""), N("/"), N("c:"), N("/"), N("c:"), true },
    { N(".."), N(""), N(""), N(".."), N(""), N(".."), false },
    { N("/."), N(""), N("/"), N("."), N("/"), N("."), true },
    { N("/.."), N(""), N("/"), N(".."), N("/"), N(".."), true },
    { N("/../.."), N(""), N("/"), N("../.."), N("/.."), N(".."), true },
    { N("/../../"), N(""), N("/"), N("../../"), N("/../.."), N(""), true },
    { N("//../../"), N(""), N("//"), N("../../"), N("//../.."), N(""), true },
#endif
#if defined(VX_DETAIL_OS_WINDOWS_PATH)
    // a letter is only a drive with a colon after it
    { N(R"(ab\c)"), N(""), N(""), N(R"(ab\c)"), N("ab"), N("c"), false },
    { N("ab/c"), N(""), N(""), N("ab/c"), N("ab"), N("c"), false },
    { N("c:."), N("c:"), N(""), N("."), N("c:"), N("."), false },
    { N("c:my_file."), N("c:"), N(""), N("my_file."), N("c:"), N("my_file."), false },
#endif
    { N("hello/there/"), N(""), N(""), N("hello/there/"), N("hello/there"), N(""), false },
    { N("hello/there.txt"), N(""), N(""), N("hello/there.txt"), N("hello"), N("there.txt"), false },
    { N("hello/there:extension"), N(""), N(""), N("hello/there:extension"), N("hello"), N("there:extension"), false },
};
// clang-format on

VX_TEST_CASE(test_decomposition)
{
    for (const decomposition& t : decompositions)
    {
        const native_string p = t.input;
        const native_cstring s = p.c_str();
        const size_t n = p.size();

        VX_SOFT_CHECK(report(parses_the_same<char>(p) && parses_the_same<char16_t>(p) && parses_the_same<char32_t>(p), p, N(""), "result for other characters"));
        VX_SOFT_CHECK(report(get(p, path::parse_root_name(s, n)) == t.root_name, p, N(""), "root name"));
        VX_SOFT_CHECK(report(get(p, path::parse_root_directory(s, n)) == t.root_directory, p, N(""), "root directory"));
        VX_SOFT_CHECK(report(get(p, path::parse_root_path(s, n)) == native_string(t.root_name) + t.root_directory, p, N(""), "root path"));
        VX_SOFT_CHECK(report(get(p, path::parse_relative_path(s, n)) == t.relative_path, p, N(""), "relative path"));
        VX_SOFT_CHECK(report(get(p, path::parse_parent_path(s, n)) == t.parent_path, p, N(""), "parent path"));
        VX_SOFT_CHECK(report(get(p, path::parse_filename(s, n)) == t.filename, p, N(""), "filename"));
        VX_SOFT_CHECK(report(path::is_absolute(s, n) == t.absolute, p, N(""), "is_absolute"));
    }
}

struct extension
{
    native_cstring input;
    native_cstring stem;
    native_cstring extension;
};

// clang-format off
static const extension extensions[] = {
    // . and .. special cases
    { N("."), N("."), N("") },
    { N(".."), N(".."), N("") },
    { N("..."), N(".."), N(".") },
    // filenames with 1 leading period are special
    { N(".config"), N(".config"), N("") },
    // 2 periods aren't special anymore
    { N("..config"), N("."), N(".config") },
    { N("...config"), N(".."), N(".config") },
    { N("classic_textfile.txt"), N("classic_textfile"), N(".txt") },
    { N("cat.dog.elk.tar"), N("cat.dog.elk"), N(".tar") },
    { N("cat.dog.elk"), N("cat.dog"), N(".elk") },
    { N("cat.dog"), N("cat"), N(".dog") },
    { N("cat"), N("cat"), N("") },
    { N("cat."), N("cat"), N(".") },
    // all of the above with alternate data streams
#if defined(VX_DETAIL_OS_WINDOWS_PATH)
    { N(".:alternate_meow"), N("."), N("") },
    { N("..:alternate_dog"), N(".."), N("") },
    { N(".config:alternate_elk"), N(".config"), N("") },
    { N("..config:alternate_other_things"), N("."), N(".config") },
    { N("...config:alternate_other_things"), N(".."), N(".config") },
    { N("classic_textfile.txt:$DATA"), N("classic_textfile"), N(".txt") },
    { N("cat.dog.elk.tar:pay_no_attention"), N("cat.dog.elk"), N(".tar") },
    { N("cat.dog.elk:to behind this curtain"), N("cat.dog"), N(".elk") },
    { N("cat.dog:even:if:this:curtain:is:malformed"), N("cat"), N(".dog") },
    { N("cat:what?"), N("cat"), N("") },
    { N("cat.:alternate_fun"), N("cat"), N(".") },
#else
    { N(".:alternate_meow"), N(".:alternate_meow"), N("") },
    { N("..:alternate_dog"), N("."), N(".:alternate_dog") },
    { N(".config:alternate_elk"), N(".config:alternate_elk"), N("") },
    { N("..config:alternate_other_things"), N("."), N(".config:alternate_other_things") },
    { N("...config:alternate_other_things"), N(".."), N(".config:alternate_other_things") },
    { N("classic_textfile.txt:$DATA"), N("classic_textfile"), N(".txt:$DATA") },
    { N("cat.dog.elk.tar:pay_no_attention"), N("cat.dog.elk"), N(".tar:pay_no_attention") },
    { N("cat.dog.elk:to behind this curtain"), N("cat.dog"), N(".elk:to behind this curtain") },
    { N("cat.dog:even:if:this:curtain:is:malformed"), N("cat"), N(".dog:even:if:this:curtain:is:malformed") },
    { N("cat:what?"), N("cat:what?"), N("") },
    { N("cat.:alternate_fun"), N("cat"), N(".:alternate_fun") },
#endif
    { N(""), N(""), N("") },
};
// clang-format on

VX_TEST_CASE(test_extension)
{
    for (const extension& t : extensions)
    {
        // a directory must not change the result, even one with a dot
        for (const native_cstring directory : { N(""), N("/"), N("dir.d/") })
        {
            const native_string p = native_string(directory) + t.input;
            VX_SOFT_CHECK(report(get(p, path::parse_stem(p.c_str(), p.size())) == t.stem, p, N(""), "stem"));
            VX_SOFT_CHECK(report(get(p, path::parse_extension(p.c_str(), p.size())) == t.extension, p, N(""), "extension"));
        }
    }
}

VX_TEST_CASE(test_pop_back)
{
    struct
    {
        native_cstring input;
        native_cstring expected;
    } const tests[] = {
        { N(""),                 N("")            },
        { N("cat"),              N("")            },
        { N("cat/dog"),          N("cat")         },
        { N("cat//dog"),         N("cat")         },
        { N("cat/dog/"),         N("cat/dog")     },
        { N("/"),                N("/")           },
        { N("//"),               N("/")           },
#if WINDOWS_RULES
        { N("c:/cat/dog"),       N("c:/cat")      },
        { N("c:cat"),            N("c:")          },
        { N("c:/"),              N("c:/")         },
        { N("c:/cat"),           N("c:/")         },
        { N("c:/cat/"),          N("c:/cat")      },
        { N("c:/cat///////dog"), N("c:/cat")      },
        { N("c:///////dog"),     N("c:/")         },
        { N("//share/"),         N("//share/")    },
        { N("//share//////"),    N("//share/")    },
        { N("//share/cat"),      N("//share/")    },
        { N("//share/cat/dog"),  N("//share/cat") },
#else
        { N("/a"), N("/") },
        { N("/a/b"), N("/a") },
        { N("/cat/dog/"), N("/cat/dog") },
        { N("/cat/dog/bird"), N("/cat/dog") },
        { N("/cat//dog//"), N("/cat//dog") },
#endif
    };

    for (const auto& t : tests)
    {
        const native_string p = t.input;
        VX_SOFT_CHECK(report(p.substr(0, path::find_pop_back_end(p.c_str(), p.size())) == t.expected, p, N(""), "pop_back"));
    }
}

VX_TEST_CASE(test_characters)
{
    VX_CHECK(path::is_directory_separator(N('/')));
    VX_CHECK(path::is_directory_separator(N('\\')) == (WINDOWS_RULES != 0));
    VX_CHECK(!path::is_directory_separator(N(':')));

    VX_CHECK(path::is_dot_or_dotdot(N("."), 1));
    VX_CHECK(path::is_dot_or_dotdot(N(".."), 2));
    VX_CHECK(!path::is_dot_or_dotdot(N("..."), 3));
    VX_CHECK(!path::is_dot_or_dotdot(N(".a"), 2));
    VX_CHECK(!path::is_dot_or_dotdot(N(""), 0));

    VX_CHECK(path::find_separator(N("ab/cd/"), 0, 6) == 2);
    VX_CHECK(path::find_separator(N("ab/cd/"), 3, 6) == 5);
    VX_CHECK(path::find_separator(N("ab"), 0, 2) == 2);

    native_string p = N("//?/a\\b/c");
    path::make_preferred(&p[0], p.size());
    VX_CHECK(p == (WINDOWS_RULES ? N(R"(\\?\a\b\c)") : N("//?/a\\b/c")));
}

//=============================================================================
// append
//=============================================================================

struct append
{
    native_cstring lhs;
    native_cstring rhs;
    native_cstring expected;
};

// clang-format off
static const append appends[] = {
    { N(""), N(""), N("") },
#if defined(VX_DETAIL_OS_WINDOWS_PATH)
    { N("relative"), N("other"), N(R"(relative\other)") },
    { N("//server"), N("share"), N(R"(//server\share)") },
    { N("//server"), N("share"), N(R"(//server\share)") },
    { N("//server/"), N("share"), N(R"(//server/share)") },
    { N("cat"), N("c:/dog"), N("c:/dog") },
    { N("cat"), N("c:"), N("c:") },
    { N("cat"), N(""), N(R"(cat\)")}, // note addition of "magic empty path" in decomposition
#else
    { N("relative"), N("other"), N("relative/other") },
    { N("//server"), N("share"), N("//server/share") },
    { N("//server/"), N("share"), N("//server/share") },
    { N("cat"), N("/dog"), N("/dog") },
    { N("cat"), N("/"), N("/") },
    { N("cat"), N(""), N("cat/")}, // note addition of "magic empty path" in decomposition
#endif
    { N(""), N("cat"), N("cat") },
    { N("./"), N("cat"), N("./cat") },
#if defined(VX_DETAIL_OS_WINDOWS_PATH)
    { N("c:"), N(""), N("c:") },
    { N("c:"), N("dog"), N("c:dog") },
    { N("c:cat"), N("/dog"), N("c:/dog") },
    { N("c:/cat"), N("/dog"), N("c:/dog") },
    { N("c:cat"), N("c:dog"), N(R"(c:cat\dog)") },
    { N("c:cat"), N("d:dog"), N("d:dog") },
    { N("c:abc"), N("def"), N(R"(c:abc\def)") },
    { N("c:abc"), N("dog/def"), N(R"(c:abc\dog/def)") },
    { N("//?/frobinate"), N(R"(\that's strange)"), N(R"(//?\that's strange)") },
    { N("//?/"), N(R"(\that's strange)"), N(R"(//?\that's strange)") },
#endif
#if defined(VX_DETAIL_OS_WINDOWS_PATH)
    { N("cat"), N("ab/c"), N(R"(cat\ab/c)") }, // rhs is not absolute
#endif
};
// clang-format on

VX_TEST_CASE(test_append)
{
    for (const append& t : appends)
    {
        const native_string lhs = t.lhs;
        const native_string rhs = t.rhs;
        const path::append_info info = path::analyze_append(lhs.c_str(), lhs.size(), rhs.c_str(), rhs.size());

        native_string result = rhs;
        if (!info.replace)
        {
            result = lhs.substr(0, info.lhs_size);
            if (info.add_separator)
            {
                result += path::preferred_separator;
            }
            result += rhs.substr(info.rhs_start);
        }

        VX_SOFT_CHECK(report(result == t.expected, lhs, rhs, "append"));
    }
}

//=============================================================================
// compare
//=============================================================================

struct comparison
{
    native_cstring lhs;
    native_cstring rhs;
    int expected;
};

// clang-format off
static const comparison comparisons[] = {
    // basic tests:
    { N(""), N(""), 0 },
    { N(""), N("anything"), -1 },
    { N("anything"), N(""), 1 },
    { N("c:"), N("c:"), 0 },
    // different root_directory values compare equal:
    { N("/"), N("//"), 0 },
    { N("//////"), N("//"), 0 },
    // different counts of /s and different kinds compare:
#if defined(VX_DETAIL_OS_WINDOWS_PATH)
    { N("c://a/b"), N("c:/a//b"), 0 },
    { N("c://a/b"), N(R"(c:/a/\b)"), 0 },
    { N("c:/a/b///c"), N("c:/a///b/c"), 0 },
    { N(R"(c:/a/b\//c)"), N(R"(c:/a//\b/c)"), 0 },
#else
    { N("//a/b"), N("/a//b"), 0 },
    { N("//a/b"), N(R"(/a/\b)"), 1 },
    { N("/a/b///c"), N("/a///b/c"), 0 },
    { N(R"(/a/b\//c)"), N(R"(/a//\b/c)"), 1 },
#endif
    // comparing root_name:
#if defined(VX_DETAIL_OS_WINDOWS_PATH)
    { N(R"(\\server\share)"), N("C:/a"), 1 },
    { N(R"(//server\share)"), N("C:/a"), -1 },
    { N("//server/share"), N("\\\\server/share"), 0 },
    // doesn't actually get to has_root_name test, since root_name comparison differs:
    { N(R"(c:a)"), N(R"(C:\a)"), 1 },
#endif
    // different values of has_root_directory():
#if defined(VX_DETAIL_OS_WINDOWS_PATH)
    { N("c:/"), N("c:"), 1 },
    { N("c:"), N("c:/"), -1 },
    { N("c:////"), N("c://"), 0 },
    { N(R"(c:\a)"), N(R"(c:a)"), 1 },
    { N(R"(c:a)"), N(R"(c:\a)"), -1 },
#else
    { N("/"), N(""), 1 },
    { N(""), N("/"), -1 },
    { N("/a"), N("a"), 1},
    { N("a"), N("/a"), -1},
#endif
    // fewer path elements compare less:
    { N("/a"), N("/a/b"), -1 },
    { N("/a/b"), N("/a"), 1 },
    { N("/a/"), N("/a/b"), -1 },
    { N("/a/b"), N("/a/"), 1 },
    // trailing empty element
    { N("/a/b"), N("/a/b/"), -1 },
    { N("/a/b/"), N("/a/b"), 1 },
    // comparisons inside path elements, note assumption L'A' < L'a':
    { N("/CASEMATTERS"), N("/casematters"), -1 },
    { N("/abcdefg"), N("/hijklmn"), -1 },
    { N("/casematters"), N("/CASEMATTERS"), 1 },
    { N("/hijklmn"), N("/abcdefg"), 1 },
    // separators between elements, and a separator is less than any other character:
    { N("a//b"), N("a/b"), 0 },
    { N("a/b"), N("a-b"), -1 },
    { N("a/b"), N("a b"), -1 },
    { N("a\\b"), N("a/b"), WINDOWS_RULES ? 0 : 1 },
    // nothing is resolved:
    { N("a/./b"), N("a/b"), -1 },
    { N("./a"), N("a"), -1 },
    { N("a/b/../c"), N("a/c"), -1 },
    { N("a/."), N("a"), 1 },
    { N("a/"), N("a"), 1 },
    { N("File.txt"), N("file.txt"), -1 },
    { N("C:/a"), N("c:/a"), -1 },
    // differ only in where the / goes:
    { N("/ap/ple"), N("/app/le"), -1 },
#if defined(VX_DETAIL_OS_WINDOWS_PATH)
    { N(R"(c:/ap\ple)"), N(R"(c:/app\le)"), -1 },
    { N("c:/ap/ple"), N(R"(c:/app\le)"), -1 },
    { N(R"(c:/ap\ple)"), N("c:/app/le"), -1 },
#endif
};
// clang-format on

VX_TEST_CASE(test_compare)
{
    for (const comparison& t : comparisons)
    {
        const native_string lhs = t.lhs;
        const native_string rhs = t.rhs;

        VX_SOFT_CHECK(report(sign(path::compare(lhs.c_str(), lhs.size(), rhs.c_str(), rhs.size())) == t.expected, lhs, rhs, "compare"));
        VX_SOFT_CHECK(report(sign(path::compare(rhs.c_str(), rhs.size(), lhs.c_str(), lhs.size())) == -t.expected, rhs, lhs, "compare"));
        VX_SOFT_CHECK(report(path::compare(lhs.c_str(), lhs.size(), lhs.c_str(), lhs.size()) == 0, lhs, lhs, "compare"));
        VX_SOFT_CHECK(report(compare_as<char>(lhs, rhs) == t.expected && compare_as<char16_t>(lhs, rhs) == t.expected && compare_as<char32_t>(lhs, rhs) == t.expected, lhs, rhs, "compare for other characters"));
    }
}

//=============================================================================
// elements
//=============================================================================

// "[a][b]"
template <typename C>
static std::string list_elements(const std::basic_string<C>& p)
{
    std::string result;
    for (auto e = path::first_element(p.c_str(), p.size()); e.pos != p.size(); e = path::next_element(p.c_str(), p.size(), e))
    {
        result += '[';
        for (size_t i = 0; i < e.size; ++i)
        {
            result += static_cast<char>(p[e.pos + i]);
        }
        result += ']';
    }
    return result;
}

VX_TEST_CASE(test_elements)
{
    struct
    {
        native_cstring input;
        const char* expected;
    } const tests[] = {
        { N(""),                   ""                   },
        { N("hello"),              "[hello]"            },
        { N("hello world"),        "[hello world]"      },
        { N("/"),                  "[/]"                },
        { N("///"),                "[/]"                },
        { N("/cat"),               "[/][cat]"           },
        { N("/////cat"),           "[/][cat]"           },
        { N("/cat/"),              "[/][cat][]"         },
        { N("a/"),                 "[a][]"              },
        { N("a/b//c////d////e///"), "[a][b][c][d][e][]" },
        { N("./../."),             "[.][..][.]"         },
#if WINDOWS_RULES
        { N("c:"),                 "[c:]"               },
        { N("c:/"),                "[c:][/]"            },
        { N("c:/cat"),             "[c:][/][cat]"       },
        { N("c:/cat\\"),         "[c:][/][cat][]"     },
        { N("c:cat/dog"),          "[c:][cat][dog]"     },
        { N("c://///cat"),         "[c:][/][cat]"       },
        { N("//?/x:/a"),           "[//?/x:][/][a]"     },
        { N("//server"),           "[//server]"         },
        { N("//server//share/"),   "[//server][/][share][]" },
#else
        { N("c:/cat"),             "[c:][cat]"          },
        { N("//server/share"),     "[/][server][share]" },
#endif
    };

    for (const auto& t : tests)
    {
        const native_string p = t.input;
        VX_SOFT_CHECK(report(list_elements(p) == t.expected, p, N(""), "elements"));
        VX_SOFT_CHECK(report(list_elements(convert<char16_t>(p)) == t.expected, p, N(""), "elements for other characters"));
    }

    // together they are the path again
    for (const decomposition& t : decompositions)
    {
        const native_string p = t.input;
        size_t pos = 0;
        for (auto e = path::first_element(p.c_str(), p.size()); e.pos != p.size(); e = path::next_element(p.c_str(), p.size(), e))
        {
            for (; pos < e.pos; ++pos)
            {
                VX_SOFT_CHECK(report(path::is_directory_separator(p[pos]), p, N(""), "elements"));
            }
            pos = e.pos + e.size;
        }
        for (; pos < p.size(); ++pos)
        {
            VX_SOFT_CHECK(report(path::is_directory_separator(p[pos]), p, N(""), "elements"));
        }
    }
}

//=============================================================================
// generation
//=============================================================================

// with the separators that the results have
static native_string preferred(native_string p)
{
    path::make_preferred(&p[0], p.size());
    return p;
}

template <typename C>
static std::basic_string<C> normalize(const std::basic_string<C>& p)
{
    std::basic_string<C> result(p.size(), C('!'));
    result.resize(path::normalize(p.c_str(), p.size(), &result[0]));
    return result;
}

struct normalization
{
    native_cstring input;
    native_cstring expected;
};

// clang-format off
static const normalization normalizations[] = {
    { N(""), N("") },
    { N("cat/./dog/.."), N("cat/") },
    { N("cat/.///dog/../"), N("cat/") },
#if defined(VX_DETAIL_OS_WINDOWS_PATH)
    { N("C:"), N("C:") },
    { N("C:drive_relative"), N("C:drive_relative") },
    { N("C:/"), N("C:/") },
    { N("C:\\"), N("C:\\") },
    { N("C:////"), N("C:/") },
    { N("C:\\\\\\\\"), N("C:\\") },
    { N("C:/absolute"), N("C:/absolute") },
    { N("C://///absolute"), N("C:/absolute") },
#endif
    { N("/root_relative"), N("/root_relative") },
    { N("////root_relative"), N("/root_relative") },
#if defined(VX_DETAIL_OS_WINDOWS_PATH)
    { N("//server/share"), N("//server/share") },
    { N("//server///share"), N("//server/share") },
#else
    { N("//server/share"), N("/server/share") },
    { N("//server///share"), N("/server/share") },
#endif
#if defined(VX_DETAIL_OS_WINDOWS_PATH)
    { N("//?/device"), N("//?/device") },
    { N(R"(/??/device)"), N(R"(/??/device)") },
    { N("//./device"), N("//./device") },
    { N("//?/UNC/server/share"), N("//?/UNC/server/share") },
#endif
    { N("/a/b//c//d//e//f"), N("/a/b/c/d/e/f") },
    { N("/meow/"), N("/meow/") },
    { N("/meow//"), N("/meow/") },
    { N("/a/./b/././c/././."), N("/a/b/c/") },
    { N("/a/./b/././c/./././"), N("/a/b/c/") },
    { N("."), N(".") },
    { N("./"), N(".") },
    { N("./."), N(".") },
    { N("././"), N(".") },
    { N("/a/b/c/d/e/../f/../../../g/h"), N("/a/b/g/h") },
    { N("/a/b/c/d/e/../f/../../../g/h/.."), N("/a/b/g/") },
    { N("/a/b/c/d/e/../f/../../../g/h/../"), N("/a/b/g/") },
    { N("../../.."), N("../../..") },
    { N("../../../"), N("../../..") },
    { N("../../../a/b/c"), N("../../../a/b/c") },
    { N("/../../.."), N("/") },
    { N("/../../../"), N("/") },
    { N("/../../../a/b/c"), N("/a/b/c") },
    { N("a/.."), N(".") },
    { N("a/../"), N(".") },
    { N("/////hello//world//a//b/c/././d/../../../..//..///other/x/y//z/.././../file.txt"), N("/hello/other/x/file.txt") },
    { N("a"), N("a") },
    { N("a/"), N("a/") },
    { N(".a/..b/..."), N(".a/..b/...") },
    { N("..a/../b"), N("b") },
    { N("a/b/.."), N("a/") },
    { N("../a/.."), N("..") },
    { N("../a/../"), N("..") },
    { N("../../a/../../b"), N("../../../b") },
    { N("a/../.."), N("..") },
    { N("a../"), N("a../") },
    { N("/a../"), N("/a../") },
#if defined(VX_DETAIL_OS_WINDOWS_PATH)
    { N("c:/.."), N("c:/") },
    { N("c:.."), N("c:..") },
    { N("c:../"), N("c:..") },
    { N("c:a/.."), N("c:") },
    { N("c:a/../b"), N("c:b") },
    { N("//server/../a"), N("//server/a") },
    { N(R"(a/.\b\../c)"), N("a/c") },
#endif
};
// clang-format on

VX_TEST_CASE(test_normalize)
{
    for (const normalization& t : normalizations)
    {
        const native_string p = t.input;
        const native_string expected = preferred(t.expected);

        VX_SOFT_CHECK(report(normalize(p) == expected, p, N(""), "normalize"));
        VX_SOFT_CHECK(report(normalize(convert<char16_t>(p)) == convert<char16_t>(expected), p, N(""), "normalize for other characters"));
        VX_SOFT_CHECK(report(normalize(expected) == expected, p, N(""), "normalize of the result"));

        native_string same = p;
        same.resize(path::normalize(same.c_str(), same.size(), &same[0]));
        VX_SOFT_CHECK(report(same == expected, p, N(""), "normalize in place"));
    }

    // in place is also the same for every other path here
    for (const decomposition& t : decompositions)
    {
        native_string same = t.input;
        const native_string expected = normalize(same);
        same.resize(path::normalize(same.c_str(), same.size(), &same[0]));
        VX_SOFT_CHECK(report(same == expected, t.input, N(""), "normalize in place"));
    }
}

template <typename C>
static std::basic_string<C> get_relative(const std::basic_string<C>& p, const std::basic_string<C>& base)
{
    const path::detail::relative_info info = path::detail::analyze_relative(p.c_str(), p.size(), base.c_str(), base.size());
    std::basic_string<C> result;
    if (info.exists)
    {
        const size_t capacity = path::detail::max_relative_size(p.size(), info);
        result.resize(capacity);
        const size_t size = path::detail::write_relative(p.c_str(), p.size(), info, &result[0], capacity);
        VX_SOFT_CHECK(size <= capacity);
        VX_SOFT_CHECK(path::detail::write_relative(p.c_str(), p.size(), info, &result[0], 1) == size); // too small
        VX_SOFT_CHECK(path::detail::write_relative(p.c_str(), p.size(), info, &result[0], size) == size);
        result.resize(size);
    }
    return result;
}

struct relative
{
    native_cstring input;
    native_cstring base;
    native_cstring expected; // empty if there is no way
};

// clang-format off
static const relative relatives[] = {
    { N(""), N(""), N(".") },
    { N("/a/d"), N("/a/b/c"), N("../../d") },
    { N("/a/b/c"), N("/a/d"), N("../b/c") },
    { N("a/b/c"), N("a"), N("b/c") },
    { N("a/b/c"), N("a/b/c/x/y"), N("../..") },
    { N("a/b/c"), N("a/b/c"), N(".") },
    { N("a/b"), N("c/d"), N("../../a/b") },
#if defined(VX_DETAIL_OS_WINDOWS_PATH)
    { N("C:/Temp"), N("D:/Temp"), N("") },
    { N("C:/Temp"), N("Temp"), N("") },
    { N("Temp"), N("C:/Temp"), N("") },
    { N("C:Temp1"), N("C:Temp2"), N("../Temp1") },
#else
    { N("/Temp"), N("Temp"), N("") },
    { N("Temp"), N("/Temp"), N("") },
    { N("/Temp1"), N("/Temp2"), N("../Temp1") },
#endif
    { N("one"), N("/two"), N("") },
    { N("cat"), N("../../../meow"), N("") },
    { N("cat"), N("../../../meow/././././."), N("") },
    { N("a/b/c/x/y/z"), N("a/b/c/d/./e/../f/g"), N("../../../x/y/z") },
    { N("a/b/c/x/y/z"), N("a/b/c/d/./e/../f/g/../../.."), N("x/y/z") },
    // https://cplusplus.github.io/LWG/issue3070
    { N("/a:/b:"), N("/a:/c:"), N("../b:") },
#if defined(VX_DETAIL_OS_WINDOWS_PATH)
    { N(R"(\\?\a:\meow)"), N(R"(\\?\a:\meow)"), N(".") },
    { N(R"(\\?\a:\meow\a\b)"), N(R"(\\?\a:\meow)"), N("a/b") },
    { N(R"(\\?\a:\meow)"), N(R"(\\?\a:\meow\a\b)"), N("../..") },
    // UNC/DOS together should return an empty path
    { N(R"(a:\meow)"), N(R"(\\?\a:\meow)"), N("") },
    { N(R"(\\?\a:\meow)"), N(R"(a:\meow)"), N("") },
#endif
    { N("a/b/"), N("a"), N("b/") },
    { N("a/"), N("a"), N(".") },
    { N("a"), N("a/"), N(".") },
    { N("a/"), N("a/b"), N("../") },
    { N("a//b///c"), N("a"), N("b/c") },
    { N("a"), N(""), N("a") },
    { N(""), N("a"), N("..") },
    { N("/"), N("/a/b"), N("../..") },
    { N("/a"), N("/"), N("a") },
#if defined(VX_DETAIL_OS_WINDOWS_PATH)
    { N("c:/a/c:"), N("c:/a"), N("c:") },
    { N("/a"), N("a"), N("") }, // the root directory is that of the current drive
#endif
};
// clang-format on

VX_TEST_CASE(test_relative)
{
    for (const relative& t : relatives)
    {
        const native_string p = t.input;
        const native_string base = t.base;
        const native_string expected = preferred(t.expected);
        VX_SOFT_CHECK(report(get_relative(p, base) == expected, p, base, "relative"));
        VX_SOFT_CHECK(report(get_relative(convert<char16_t>(p), convert<char16_t>(base)) == convert<char16_t>(expected), p, base, "relative for other characters"));
    }
}

// Only for characters
template <typename C, typename = void>
struct can_parse : traits::false_type
{};

template <typename C>
struct can_parse<C, traits::void_t<decltype(path::parse_filename(traits::declval<const C*>(), size_t{}))>> : traits::true_type
{};

static_assert(can_parse<char>::value && can_parse<wchar_t>::value && can_parse<char16_t>::value && can_parse<char32_t>::value, "");
static_assert(!can_parse<int>::value && !can_parse<unsigned char>::value && !can_parse<void>::value, "");

// All of it can run at compile time
static_assert(path::parse_filename(N("a/bc"), 4).pos == 2, "");
static_assert(path::parse_extension(N("a.b"), 3).pos == 1, "");
static_assert(path::compare(N("a"), 1, N("b"), 1) < 0, "");

int main()
{
    return VX_RUN_TESTS();
}
