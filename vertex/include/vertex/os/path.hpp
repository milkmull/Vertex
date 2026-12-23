#pragma once

#include "vertex/config/os.hpp"
#include "vertex/core/types.hpp"
#include "vertex/os/native_string.hpp"

// Non-allocating path parsing and comparison using the native character type.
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

inline constexpr bool is_directory_separator(native_char c) noexcept
{
    return c == separator || c == preferred_separator;
}

namespace detail {

inline constexpr bool is_letter(native_char c) noexcept
{
    return (c >= VX_OS_NATIVE_LITERAL('A') && c <= VX_OS_NATIVE_LITERAL('Z')) || (c >= VX_OS_NATIVE_LITERAL('a') && c <= VX_OS_NATIVE_LITERAL('z'));
}

inline constexpr int compare_chars(native_char c1, native_char c2) noexcept
{
    return (is_directory_separator(c1) && is_directory_separator(c2)) ? 0 : (c1 - c2);
}

inline constexpr bool equal_chars(native_cstring lhs, native_cstring rhs, size_t count) noexcept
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

inline constexpr native_cstring skip_separators(native_cstring first, native_cstring last) noexcept
{
    while (first != last && is_directory_separator(*first))
    {
        ++first;
    }

    return first;
}

} // namespace detail

inline constexpr size_t find_separator(native_cstring p, size_t off, size_t size) noexcept
{
    size_t pos = off;

    while (pos < size && !is_directory_separator(p[pos]))
    {
        ++pos;
    }

    return pos;
}

// Rewrites every separator in place to the preferred separator
inline constexpr void make_preferred(native_buffer p, size_t size) noexcept
{
    for (size_t i = 0; i < size; ++i)
    {
        if (p[i] == separator)
        {
            p[i] = preferred_separator;
        }
    }
}

//==============================================================================
// decomposition
//==============================================================================

// https://github.com/boostorg/filesystem/blob/30b312e5c0335831af61ad16802e888f5fb344ea/src/path.cpp#L983
// https://github.com/microsoft/STL/blob/fc15609a0f2ae2a134c34e7c9a13977994f37367/stl/inc/filesystem#L371

// Returns the start position of the root directory
inline constexpr size_t find_root_directory_start(
#if defined(VX_DETAIL_OS_WINDOWS_PATH)
    native_cstring first,
    size_t size
#else
    native_cstring,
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
    if (detail::is_letter(first[0]) && first[1] == colon)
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
    const native_char question = VX_OS_NATIVE_LITERAL('?');

    if (size >= 4 && is_directory_separator(first[3]) && (size == 4 || !is_directory_separator(first[4])) // "\**\*"
        && ((is_directory_separator(first[1]) && (first[2] == question || first[2] == dot))               // "\\?\*", "\\.\*"
               || (first[1] == question && first[2] == question)))                                        // "\??\" (NT path prefix)
    {
        // Special case when we have "\\?\C:*" for example
        // fix for https://cplusplus.github.io/LWG/issue3699
        if (size >= 6 && detail::is_letter(first[4]) && first[5] == colon)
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

inline constexpr substring parse_root_name(native_cstring p, size_t size) noexcept
{
    return substring{ 0, find_root_directory_start(p, size) };
}

inline constexpr substring parse_root_directory(native_cstring p, size_t size) noexcept
{
    const size_t off = find_root_directory_start(p, size);

    // Count consecutive directory separators starting from off
    size_t count = 0;
    while (off + count < size && is_directory_separator(p[off + count]))
    {
        ++count;
    }

    return substring{ off, count };
}

inline constexpr substring parse_root_path(native_cstring p, size_t size) noexcept
{
    const auto root_directory = parse_root_directory(p, size);
    return substring{ 0, root_directory.pos + root_directory.size };
}

inline constexpr substring parse_relative_path(native_cstring p, size_t size) noexcept
{
    const auto root_path = parse_root_path(p, size);
    return substring{ root_path.size, size - root_path.size };
}

inline constexpr substring parse_parent_path(native_cstring p, size_t size) noexcept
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

inline constexpr substring parse_filename(native_cstring p, size_t size) noexcept
{
    const size_t root_name_end = find_root_directory_start(p, size);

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

inline constexpr substring find_extension(native_cstring p, size_t length, size_t filename_start) noexcept
{
#if defined(VX_DETAIL_OS_WINDOWS_PATH)

    // On Windows, file paths can contain alternate data streams (ADS),
    // specified using a colon (e.g., "file.txt:stream"). Since the extension
    // applies only to the main file and not to the stream, we must ensure
    // we stop parsing at the first ':' after the filename.
    size_t size = filename_start;
    while (size < length && p[size] != colon)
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
    if (size - filename_start == 2 && p[filename_start] == dot && p[filename_start + 1] == dot)
    {
        return substring{ size, 0 };
    }
    if (p[--i] == dot)
    {
        // "x."
        return substring{ i, 1 };
    }

    // Special case: If the filename starts with a dot (e.g., "/.config"),
    // it has no extension. Because of this, we can skip checking the first
    // character

    while (i > filename_start + 1)
    {
        if (p[--i] == dot)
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

inline constexpr substring parse_extension(native_cstring p, size_t size) noexcept
{
    return find_extension(p, size, parse_filename(p, size).pos);
}

inline constexpr substring parse_stem(native_cstring p, size_t size) noexcept
{
    const auto filename = parse_filename(p, size);
    return substring{ filename.pos, find_extension(p, size, filename.pos).pos - filename.pos };
}

// Returns the length of the path after removing its last component
inline constexpr size_t find_pop_back_end(native_cstring p, size_t size) noexcept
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

inline constexpr bool is_dot_or_dotdot(native_cstring p, size_t size) noexcept
{
    return (size == 1 && p[0] == dot) || (size == 2 && p[0] == dot && p[1] == dot);
}

// https://github.com/microsoft/STL/blob/fc15609a0f2ae2a134c34e7c9a13977994f37367/stl/inc/filesystem#L1165
// https://github.com/gcc-mirror/gcc/blob/e8262c9041feddd7446840a9532cf458452f3587/libstdc%2B%2B-v3/include/bits/fs_path.h#L1333

inline constexpr bool is_absolute(native_cstring p, size_t size) noexcept
{
#if defined(VX_DETAIL_OS_WINDOWS_PATH)

    // Has drive letter "X:*"
    if (size >= 2 && detail::is_letter(p[0]))
    {
        // Check for "X:/cat" but not "X:cat"
        return size >= 3 && is_directory_separator(p[2]);
    }

    return find_root_directory_start(p, size) != 0;

#else

    return size != 0 && is_directory_separator(p[0]);

#endif // VX_DETAIL_OS_WINDOWS_PATH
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

inline constexpr append_info analyze_append(
    native_cstring lhs,
    size_t lhs_size,
    native_cstring rhs,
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

// Returns <0, 0 or >0 as lhs is less than, equal to or greater than rhs
inline constexpr int compare(
    native_cstring lhs,
    size_t lhs_size,
    native_cstring rhs,
    size_t rhs_size) noexcept
{
    const auto lhs_root_directory = parse_root_directory(lhs, lhs_size);
    const auto rhs_root_directory = parse_root_directory(rhs, rhs_size);

    native_cstring lhs_it = lhs;
    native_cstring rhs_it = rhs;

#if defined(VX_DETAIL_OS_WINDOWS_PATH)

    const native_cstring lhs_root_name_end = lhs + lhs_root_directory.pos;
    const native_cstring rhs_root_name_end = rhs + rhs_root_directory.pos;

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
    const native_cstring lhs_last = lhs + lhs_size;
    const native_cstring rhs_last = rhs + rhs_size;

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

} // namespace path
} // namespace os
} // namespace vx
