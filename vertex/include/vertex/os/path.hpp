#pragma once

#include "vertex/config/os.hpp"
#include "vertex/base/requires.hpp"
#include "vertex/base/traits/is_character.hpp"
#include "vertex/base/types.hpp"
#include "vertex/base/string/character.hpp"
#include "vertex/os/native_string.hpp"

// Non-allocating path parsing and comparison. For any character type, but the rules are always those
// of the platform.
// Every function takes a pointer and a length; results are offsets into that input.

#if defined(VX_DETAIL_TESTING_PATH)

    #if defined(VX_DETAIL_TESTING_WINDOWS_PATH)
        #define VX_DETAIL_OS_WINDOWS_PATH
    #endif

#elif defined(VX_OS_WINDOWS)

    #define VX_DETAIL_OS_WINDOWS_PATH

#endif // VX_DETAIL_TESTING_PATH

namespace vx {
namespace os {
namespace path {

//==============================================================================
// constants
//==============================================================================

#if defined(VX_DETAIL_OS_WINDOWS_PATH)

constexpr bool has_root_names = true;
constexpr native_char preferred_separator = VX_OS_NATIVE_LITERAL('\\');
constexpr native_char path_list_separator = VX_OS_NATIVE_LITERAL(';');

#else

constexpr bool has_root_names = false;
constexpr native_char preferred_separator = VX_OS_NATIVE_LITERAL('/');
constexpr native_char path_list_separator = VX_OS_NATIVE_LITERAL(':');

#endif // VX_DETAIL_OS_WINDOWS_PATH

constexpr native_char separator = VX_OS_NATIVE_LITERAL('/');
constexpr native_char dot = VX_OS_NATIVE_LITERAL('.');
constexpr native_char colon = VX_OS_NATIVE_LITERAL(':');

//==============================================================================
// types
//==============================================================================

struct substring
{
    size_t pos;
    size_t size;
};

//==============================================================================
// characters
//==============================================================================

template <typename C, VX_REQUIRES(traits::is_char<C>::value)>
constexpr bool is_directory_separator(C c) noexcept
{
    return c == C(separator) || c == C(preferred_separator);
}

namespace detail {

template <typename C, VX_REQUIRES(traits::is_char<C>::value)>
constexpr int compare_chars(C c1, C c2) noexcept
{
    return (is_directory_separator(c1) && is_directory_separator(c2)) ? 0 : (static_cast<int>(c1) - static_cast<int>(c2));
}

template <typename C, VX_REQUIRES(traits::is_char<C>::value)>
constexpr bool equal_chars(const C* lhs, const C* rhs, size_t count) noexcept
{
    for (size_t i = 0; i < count; ++i)
    {
        if (lhs[i] != rhs[i])
        {
            return false;
        }
    }

    return true;
}

template <typename C, VX_REQUIRES(traits::is_char<C>::value)>
constexpr const C* skip_separators(const C* first, const C* last) noexcept
{
    while (first != last && is_directory_separator(*first))
    {
        ++first;
    }

    return first;
}

} // namespace detail

template <typename C, VX_REQUIRES(traits::is_char<C>::value)>
constexpr size_t find_separator(const C* p, size_t off, size_t size) noexcept
{
    size_t pos = off;

    while (pos < size && !is_directory_separator(p[pos]))
    {
        ++pos;
    }

    return pos;
}

// Rewrites every separator in place to the preferred separator
template <typename C, VX_REQUIRES(traits::is_char<C>::value)>
constexpr void make_preferred(C* p, size_t size) noexcept
{
    for (size_t i = 0; i < size; ++i)
    {
        if (p[i] == C(separator))
        {
            p[i] = C(preferred_separator);
        }
    }
}

//==============================================================================
// decomposition
//==============================================================================

namespace detail {

// https://github.com/boostorg/filesystem/blob/30b312e5c0335831af61ad16802e888f5fb344ea/src/path.cpp#L983
// https://github.com/microsoft/STL/blob/fc15609a0f2ae2a134c34e7c9a13977994f37367/stl/inc/filesystem#L371

// Returns the start position of the root directory
template <typename C, VX_REQUIRES(traits::is_char<C>::value)>
constexpr size_t find_root_directory_start(
#if defined(VX_DETAIL_OS_WINDOWS_PATH)
    const C* first,
    size_t size
#else
    const C*,
    size_t // unused on non-windows systems
#endif // VX_DETAIL_OS_WINDOWS_PATH
    ) noexcept
{
    // Only windows has root name
#if defined(VX_DETAIL_OS_WINDOWS_PATH)

    // A valid root name requires at least 2 characters (e.g., "C:")
    if (size < 2)
    {
        return 0;
    }

    // Windows drive letter root name (e.g., "C:")
    if (str::is_alpha(first[0]) && first[1] == C(colon))
    {
        return 2;
    }

    // If the first character is not a directory separator, there is no root name
    if (!is_directory_separator(first[0]))
    {
        return 0;
    }

    // https://docs.microsoft.com/en-us/windows/win32/fileio/naming-a-file
    // https://stackoverflow.com/questions/23041983/path-prefixes-and
    // cases "\\?\*", "\\.\*", "\??\*" where * is anything EXCEPT a slash
    const C question = C('?');

    if (size >= 4 && is_directory_separator(first[3]) && (size == 4 || !is_directory_separator(first[4])) // "\**\*"
        && ((is_directory_separator(first[1]) && (first[2] == question || first[2] == C(dot)))            // "\\?\*", "\\.\*"
               || (first[1] == question && first[2] == question)))                                        // "\??\" (NT path prefix)
    {
        // Special case when we have "\\?\C:*" for example
        // fix for https://cplusplus.github.io/LWG/issue3699
        if (size >= 6 && str::is_alpha(first[4]) && first[5] == C(colon))
        {
            return 6;
        }

        return 3;
    }

    // Handle paths starting with double slashes "\\*"
    if (is_directory_separator(first[1]))
    {
        if (size == 2 || is_directory_separator(first[2]))
        {
            // The path is either "\\" or "\\\*", which are both interpreted
            // as a root directory followed by redundant separators
            return 0;
        }
        else
        {
            // case "//server*" (UNC path in Windows, network path in POSIX)
            return find_separator(first, 2, size);
        }
    }

#endif // VX_DETAIL_OS_WINDOWS_PATH

    return 0;
}

} // namespace detail

template <typename C, VX_REQUIRES(traits::is_char<C>::value)>
constexpr substring parse_root_name(const C* p, size_t size) noexcept
{
    return substring{ 0, detail::find_root_directory_start(p, size) };
}

template <typename C, VX_REQUIRES(traits::is_char<C>::value)>
constexpr substring parse_root_directory(const C* p, size_t size) noexcept
{
    const size_t off = detail::find_root_directory_start(p, size);

    // Count consecutive directory separators starting from off
    size_t count = 0;
    while (off + count < size && is_directory_separator(p[off + count]))
    {
        ++count;
    }

    return substring{ off, count };
}

template <typename C, VX_REQUIRES(traits::is_char<C>::value)>
constexpr substring parse_root_path(const C* p, size_t size) noexcept
{
    const auto root_directory = parse_root_directory(p, size);
    return substring{ 0, root_directory.pos + root_directory.size };
}

template <typename C, VX_REQUIRES(traits::is_char<C>::value)>
constexpr substring parse_relative_path(const C* p, size_t size) noexcept
{
    const auto root_path = parse_root_path(p, size);
    return substring{ root_path.size, size - root_path.size };
}

template <typename C, VX_REQUIRES(traits::is_char<C>::value)>
constexpr substring parse_parent_path(const C* p, size_t size) noexcept
{
    const auto relative_path = parse_relative_path(p, size);
    size_t i = relative_path.pos + relative_path.size;

    // case 1: relative-path ends in a directory-separator,
    // remove the separator to remove "magic empty path".
    // example: R"(/cat/dog/\//\)"

    // case 2: relative-path doesn't end in a directory-separator,
    // remove the filename and last directory-separator to prevent
    // creation of a "magic empty path".
    // example: "/cat/dog"

    while (i > relative_path.pos && !is_directory_separator(p[i - 1]))
    {
        // handle case 2 by removing trailing filename, puts us into case 1
        --i;
    }

    while (i > relative_path.pos && is_directory_separator(p[i - 1]))
    {
        // handle case 1 by removing trailing slashes
        --i;
    }

    return substring{ 0, i };
}

template <typename C, VX_REQUIRES(traits::is_char<C>::value)>
constexpr substring parse_filename(const C* p, size_t size) noexcept
{
    const size_t root_name_end = detail::find_root_directory_start(p, size);

    // Start searching backward from the end of the string
    for (size_t i = size; i > root_name_end; --i)
    {
        if (is_directory_separator(p[i - 1]))
        {
            return substring{ i, size - i };
        }
    }

    // If no directory separator is found, the entire string is the filename
    return substring{ root_name_end, size - root_name_end };
}

namespace detail {

template <typename C, VX_REQUIRES(traits::is_char<C>::value)>
constexpr substring find_extension(const C* p, size_t length, size_t filename_start) noexcept
{
#if defined(VX_DETAIL_OS_WINDOWS_PATH)

    // On Windows, file paths can contain alternate data streams (ADS),
    // specified using a colon (e.g., "file.txt:stream"). Since the extension
    // applies only to the main file and not to the stream, we must ensure
    // we stop parsing at the first ':' after the filename.
    size_t size = filename_start;
    while (size < length && p[size] != C(colon))
    {
        ++size;
    }

#else

    const size_t size = length;

#endif // VX_DETAIL_OS_WINDOWS_PATH

    if ((size - filename_start) <= 1)
    {
        return substring{ size, 0 };
    }

    // size >= 2
    size_t i = size;

    // ".." has no extension
    if (size - filename_start == 2 && p[filename_start] == C(dot) && p[filename_start + 1] == C(dot))
    {
        return substring{ size, 0 };
    }
    if (p[--i] == C(dot))
    {
        // "x."
        return substring{ i, 1 };
    }

    // Special case: If the filename starts with a dot (e.g., "/.config"),
    // it has no extension. Because of this, we can skip checking the first
    // character

    while (i > filename_start + 1)
    {
        if (p[--i] == C(dot))
        {
            return substring{ i, size - i };
        }
        else if (is_directory_separator(p[i]))
        {
            break;
        }
    }

    return substring{ size, 0 };
}

} // namespace detail

template <typename C, VX_REQUIRES(traits::is_char<C>::value)>
constexpr substring parse_extension(const C* p, size_t size) noexcept
{
    return detail::find_extension(p, size, parse_filename(p, size).pos);
}

template <typename C, VX_REQUIRES(traits::is_char<C>::value)>
constexpr substring parse_stem(const C* p, size_t size) noexcept
{
    const auto filename = parse_filename(p, size);
    return substring{ filename.pos, detail::find_extension(p, size, filename.pos).pos - filename.pos };
}

// Returns the length of the path after removing its last component
template <typename C, VX_REQUIRES(traits::is_char<C>::value)>
constexpr size_t find_pop_back_end(const C* p, size_t size) noexcept
{
    const auto root_directory = parse_root_directory(p, size);
    const size_t root_path_end = (root_directory.size > 0) ? root_directory.pos + 1 : root_directory.pos;

    size_t new_end = size;
    while (new_end != root_path_end && !is_directory_separator(p[new_end - 1]))
    {
        --new_end;
    }
    while (new_end != root_path_end && is_directory_separator(p[new_end - 1]))
    {
        --new_end;
    }

    return new_end;
}

//==============================================================================
// queries
//==============================================================================

template <typename C, VX_REQUIRES(traits::is_char<C>::value)>
constexpr bool is_dot_or_dotdot(const C* p, size_t size) noexcept
{
    return (size == 1 && p[0] == C(dot)) || (size == 2 && p[0] == C(dot) && p[1] == C(dot));
}

// https://github.com/microsoft/STL/blob/fc15609a0f2ae2a134c34e7c9a13977994f37367/stl/inc/filesystem#L1165
// https://github.com/gcc-mirror/gcc/blob/e8262c9041feddd7446840a9532cf458452f3587/libstdc%2B%2B-v3/include/bits/fs_path.h#L1333

template <typename C, VX_REQUIRES(traits::is_char<C>::value)>
constexpr bool is_absolute(const C* p, size_t size) noexcept
{
#if defined(VX_DETAIL_OS_WINDOWS_PATH)

    // Has drive letter "X:*"
    if (size >= 2 && str::is_alpha(p[0]) && p[1] == C(colon))
    {
        // Check for "X:/cat" but not "X:cat"
        return size >= 3 && is_directory_separator(p[2]);
    }

    return detail::find_root_directory_start(p, size) != 0;

#else

    return size != 0 && is_directory_separator(p[0]);

#endif // VX_DETAIL_OS_WINDOWS_PATH
}

template <typename C, VX_REQUIRES(traits::is_char<C>::value)>
constexpr bool is_dotdot(const C* p, size_t size) noexcept
{
    return size == 2 && is_dot_or_dotdot(p, size);
}

//==============================================================================
// elements
//==============================================================================
// The root name, the root directory (one separator, even if there are more), and then each name:
// "c:/a//b" has "c:", "/", "a" and "b". A separator at the end adds an empty element, like in the
// standard library: "a/" has "a" and "".
//
//     for (substring e = first_element(p, size); e.pos != size; e = next_element(p, size, e))
//==============================================================================

template <typename C, VX_REQUIRES(traits::is_char<C>::value)>
constexpr substring first_element(const C* p, size_t size) noexcept
{
    const auto root_directory = parse_root_directory(p, size);
    if (root_directory.pos != 0)
    {
        return substring{ 0, root_directory.pos };
    }
    if (root_directory.size != 0)
    {
        return substring{ 0, 1 };
    }
    return substring{ 0, find_separator(p, 0, size) };
}

// prev must not be the end
template <typename C, VX_REQUIRES(traits::is_char<C>::value)>
constexpr substring next_element(const C* p, size_t size, substring prev) noexcept
{
    size_t pos = prev.pos + prev.size;

    if (prev.size == 0 || pos == size)
    {
        return substring{ size, 0 };
    }

    if (prev.pos == 0 && detail::find_root_directory_start(p, size) == pos)
    {
        // after the root name
        return is_directory_separator(p[pos]) ? substring{ pos, 1 } : substring{ pos, find_separator(p, pos, size) - pos };
    }

    const bool is_name = !is_directory_separator(p[prev.pos]);
    pos = static_cast<size_t>(detail::skip_separators(p + pos, p + size) - p);

    if (pos == size && is_name)
    {
        // the empty one is at the last separator, because size is the end
        return substring{ size - 1, 0 };
    }
    return substring{ pos, find_separator(p, pos, size) - pos };
}

//==============================================================================
// concatenation
//==============================================================================

// How to join two paths: keep the first `lhs_size` characters of lhs, add a
// preferred separator if `add_separator`, then append rhs from `rhs_start`.
// If `replace` is set, the result is rhs and the other fields are unused.
struct append_info
{
    bool replace;
    size_t lhs_size;
    bool add_separator;
    size_t rhs_start;
};

// https://en.cppreference.com/w/cpp/filesystem/path/append
// https://github.com/microsoft/STL/blob/fec1c8b6a13e5411edebbddc3ad98258f5e282d2/stl/inc/filesystem#L712

template <typename C, VX_REQUIRES(traits::is_char<C>::value)>
constexpr append_info analyze_append(
    const C* lhs,
    size_t lhs_size,
    const C* rhs,
    size_t rhs_size) noexcept
{
    if (is_absolute(rhs, rhs_size))
    {
        return append_info{ true, 0, false, 0 };
    }

#if defined(VX_DETAIL_OS_WINDOWS_PATH)

    const size_t lhs_root_name = parse_root_name(lhs, lhs_size).size;
    const size_t rhs_start = parse_root_name(rhs, rhs_size).size;

    // A different root name replaces lhs
    if (rhs_start != 0 && (rhs_start != lhs_root_name || !detail::equal_chars(lhs, rhs, lhs_root_name)))
    {
        return append_info{ true, 0, false, 0 };
    }

#else

    // No root names on POSIX
    (void)lhs;
    const size_t lhs_root_name = 0;
    const size_t rhs_start = 0;

#endif // VX_DETAIL_OS_WINDOWS_PATH

    // A root directory in rhs drops the root directory and relative path of lhs
    if (rhs_start != rhs_size && is_directory_separator(rhs[rhs_start]))
    {
        return append_info{ false, lhs_root_name, false, rhs_start };
    }

#if defined(VX_DETAIL_OS_WINDOWS_PATH)

    if (lhs_root_name == lhs_size)
    {
        // Only "\\server" style root names (not "X:") take a separator here
        return append_info{ false, lhs_size, lhs_root_name >= 3, rhs_start };
    }

#endif // VX_DETAIL_OS_WINDOWS_PATH

    const bool add_separator = lhs_size != 0 && !is_directory_separator(lhs[lhs_size - 1]);
    return append_info{ false, lhs_size, add_separator, rhs_start };
}

//==============================================================================
// comparison
//==============================================================================

// https://github.com/microsoft/STL/blob/fc15609a0f2ae2a134c34e7c9a13977994f37367/stl/inc/filesystem#L1017

// Returns <0, 0 or >0 as lhs is less than, equal to or greater than rhs.
//
// Compares the text, element by element. Separators are equal however they are written
// ("a//b" and "a/b"), but nothing is resolved: "a/./b" is not "a/b", and case matters. To find out
// if two paths are the same file, use os::fs::equivalent.
template <typename C, VX_REQUIRES(traits::is_char<C>::value)>
constexpr int compare(
    const C* lhs,
    size_t lhs_size,
    const C* rhs,
    size_t rhs_size) noexcept
{
    const auto lhs_root_directory = parse_root_directory(lhs, lhs_size);
    const auto rhs_root_directory = parse_root_directory(rhs, rhs_size);

    const C* lhs_it = lhs;
    const C* rhs_it = rhs;

#if defined(VX_DETAIL_OS_WINDOWS_PATH)

    const C* const lhs_root_name_end = lhs + lhs_root_directory.pos;
    const C* const rhs_root_name_end = rhs + rhs_root_directory.pos;

    // Compare the root names
    while (lhs_it != lhs_root_name_end && rhs_it != rhs_root_name_end)
    {
        const int root_name_cmp = detail::compare_chars(*lhs_it, *rhs_it);
        if (root_name_cmp != 0)
        {
            return root_name_cmp;
        }

        ++lhs_it;
        ++rhs_it;
    }

    if (lhs_it != lhs_root_name_end)
    {
        // lhs is longer, so it is greater
        return 1;
    }
    if (rhs_it != rhs_root_name_end)
    {
        // rhs is longer, so it is greater
        return -1;
    }

#endif // VX_DETAIL_OS_WINDOWS_PATH

    // A path with a root directory is greater than one without
    const int root_directory_cmp = static_cast<int>(lhs_root_directory.size != 0) - static_cast<int>(rhs_root_directory.size != 0);
    if (root_directory_cmp != 0)
    {
        return root_directory_cmp;
    }

    // Compare the relative paths element by element
    const C* const lhs_last = lhs + lhs_size;
    const C* const rhs_last = rhs + rhs_size;

    for (;;)
    {
        const bool lhs_empty = lhs_it == lhs_last;
        const bool rhs_empty = rhs_it == rhs_last;
        const int empty_cmp = static_cast<int>(rhs_empty) - static_cast<int>(lhs_empty);
        if (lhs_empty || empty_cmp != 0)
        {
            return empty_cmp;
        }

        const bool lhs_is_sep = is_directory_separator(*lhs_it);
        const bool rhs_is_sep = is_directory_separator(*rhs_it);
        const int sep_cmp = static_cast<int>(rhs_is_sep) - static_cast<int>(lhs_is_sep);
        if (sep_cmp != 0)
        {
            return sep_cmp;
        }

        if (lhs_is_sep)
        {
            lhs_it = detail::skip_separators(lhs_it + 1, lhs_last);
            rhs_it = detail::skip_separators(rhs_it + 1, rhs_last);
            continue;
        }

        const int cmp = static_cast<int>(*lhs_it) - static_cast<int>(*rhs_it);
        if (cmp != 0)
        {
            return cmp;
        }

        ++lhs_it;
        ++rhs_it;
    }
}

//==============================================================================
// generation
//==============================================================================

// Removes ".", "x/.." and repeated separators, and makes the separators preferred. An empty result
// is ".". Only looks at the text, so the result can be another place if x is a symlink.
//
// Returns the size of the result, which is never more than size. out can be p.
//
// https://en.cppreference.com/w/cpp/filesystem/path (normalization)
template <typename C, VX_REQUIRES(traits::is_char<C>::value)>
constexpr size_t normalize(const C* p, size_t size, C* out) noexcept
{
    const auto root_directory = parse_root_directory(p, size);
    size_t n = 0;

    for (; n < root_directory.pos; ++n)
    {
        out[n] = is_directory_separator(p[n]) ? C(preferred_separator) : p[n];
    }
    if (root_directory.size != 0)
    {
        out[n++] = C(preferred_separator);
    }
    const size_t root_end = n;

    // Every name that is not the last one has a separator after it, in p and in out. Nothing is
    // written past where it was read, so out can be p.
    size_t pos = root_directory.pos + root_directory.size;
    while (pos < size)
    {
        const size_t end = find_separator(p, pos, size);
        const size_t count = end - pos;
        const C* const name = p + pos;

        pos = static_cast<size_t>(detail::skip_separators(p + end, p + size) - p);

        const bool dotdot = is_dotdot(name, count);
        if (count == 1 && is_dot_or_dotdot(name, count))
        {
            continue;
        }
        if (dotdot && n != root_end)
        {
            size_t start = n - 1;
            while (start != root_end && !is_directory_separator(out[start - 1]))
            {
                --start;
            }
            if (!is_dotdot(out + start, n - 1 - start))
            {
                n = start;
                continue;
            }
        }
        else if (dotdot && root_directory.size != 0)
        {
            // the parent of the root is the root
            continue;
        }

        for (size_t i = 0; i < count; ++i)
        {
            out[n++] = name[i];
        }
        if (pos != end)
        {
            out[n++] = C(preferred_separator);
        }
    }

    if (n == 0 && size != 0)
    {
        out[n++] = C(dot);
    }
    else if (n - root_end >= 3 && is_directory_separator(out[n - 1]) && is_dotdot(out + n - 3, 2) && (n - root_end == 3 || is_directory_separator(out[n - 4])))
    {
        // no separator after a ".." at the end
        --n;
    }

    return n;
}

namespace detail {

// How to get from base to a path: `up` times "..", and then the path from `rest`.
// If there is no way, `exists` is false and the other fields are unused.
struct relative_info
{
    bool exists;
    size_t up;
    size_t rest;
};

// Only looks at the text, and does not normalize it.
//
// https://en.cppreference.com/w/cpp/filesystem/path/lexically_normal (lexically_relative)
template <typename C, VX_REQUIRES(traits::is_char<C>::value)>
constexpr relative_info analyze_relative(const C* p, size_t size, const C* base, size_t base_size) noexcept
{
    const auto root = parse_root_directory(p, size);
    const auto base_root = parse_root_directory(base, base_size);

    if (compare(p, root.pos, base, base_root.pos) != 0 || is_absolute(p, size) != is_absolute(base, base_size) || (root.size != 0) != (base_root.size != 0))
    {
        return relative_info{ false, 0, 0 };
    }

    // skip what is the same
    substring a = first_element(p, size);
    substring b = first_element(base, base_size);
    while (a.pos != size && b.pos != base_size && compare(p + a.pos, a.size, base + b.pos, b.size) == 0)
    {
        a = next_element(p, size, a);
        b = next_element(base, base_size, b);
    }

    // every name that is left in base is one up, and every ".." is one less
    size_t up = 0;
    size_t down = 0;
    for (; b.pos != base_size; b = next_element(base, base_size, b))
    {
        if (is_dotdot(base + b.pos, b.size))
        {
            ++down;
        }
        else if (b.size != 0 && !is_dot_or_dotdot(base + b.pos, b.size))
        {
            ++up;
        }
    }

    if (down > up)
    {
        return relative_info{ false, 0, 0 };
    }

    up -= down;
    const bool is_same = up == 0 && a.size == 0;
    return relative_info{ true, up, is_same ? size : a.pos };
}

// The most characters that write_relative writes
constexpr size_t max_relative_size(size_t size, relative_info info) noexcept
{
    return info.up * 3 + (size - info.rest) + 1;
}

// Writes up to capacity characters, and returns the size of the whole result. info must exist, and out
// must not be a part of p.
template <typename C, VX_REQUIRES(traits::is_char<C>::value)>
constexpr size_t write_relative(const C* p, size_t size, relative_info info, C* out, size_t capacity) noexcept
{
    size_t n = 0;
    const auto add = [&](C c)
    {
        if (n < capacity)
        {
            out[n] = c;
        }
        ++n;
    };

    for (size_t i = 0; i < info.up; ++i)
    {
        if (n != 0)
        {
            add(C(preferred_separator));
        }
        add(C(dot));
        add(C(dot));
    }

    if (info.up == 0 && info.rest == size)
    {
        add(C(dot));
        return n;
    }

    // Not like append, where a name such as "c:" would replace everything before it:
    // https://cplusplus.github.io/LWG/issue3070
    bool add_separator = n != 0;
    for (size_t i = info.rest; i < size; ++i)
    {
        if (is_directory_separator(p[i]))
        {
            add_separator = true;
            continue;
        }
        if (add_separator)
        {
            add(C(preferred_separator));
            add_separator = false;
        }
        add(p[i]);
    }
    if (add_separator && info.rest != size)
    {
        add(C(preferred_separator));
    }

    return n;
}

} // namespace detail

} // namespace path
} // namespace os
} // namespace vx
