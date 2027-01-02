#pragma once

#include "vertex/base/error/assert.hpp"
#include "vertex/base/error/expected.hpp"
#include "vertex/base/error/return_macros.hpp"
#include "vertex/base/memory.hpp"
#include "vertex/base/requires.hpp"
#include "vertex/base/types.hpp"
#include "vertex/os/filesystem.hpp"
#include "vertex/os/path.hpp"
#include "vertex/std/filesystem/_common/get_path.hpp"
#include "vertex/std/path/path.hpp"
#include "vertex/std/string/string_arg.hpp"

namespace vx {
namespace fs {

using os::fs::user_folder;

// There are three versions of each function:
//
//     canonical(p)                            returns a new path
//     canonical_into(p, out)                  writes into the capacity of out, and only allocates if the
//                                             path does not fit. Good for a loop.
//     canonical_into(p, buffer, capacity)     writes into the buffer and returns the size. If that is not
//                                             less than capacity it did not fit, like in os/filesystem.hpp.
//
// If one of the last two fails, there is no path in out or the buffer. p must not be a part of them.

//=============================================================================
// helpers
//=============================================================================

namespace detail {

// for asserts
inline bool is_part_of(os::native_cstring p, const path& out) noexcept
{
    return out.capacity() != 0 && out.data() <= p && p <= out.data() + out.size();
}

// an empty path is the current one
inline os::native_cstring or_current(os::native_cstring p) noexcept
{
    return *p != 0 ? p : VX_OS_NATIVE_LITERAL(".");
}

} // namespace detail

//=============================================================================
// current_path
//=============================================================================

inline expected<path, os::error_info> current_path()
{
    return detail::get_path(os::fs::current_directory);
}

inline os::success_info current_path_into(path& out)
{
    return detail::get_path_into(out, os::fs::current_directory);
}

inline expected<size_t, os::error_info> current_path_into(os::native_char* buffer, size_t capacity)
{
    return os::fs::current_directory(buffer, capacity);
}

// For the whole process, so this also changes what relative paths mean for the other threads
template <typename S, VX_REQUIRES(traits::is_cstring_arg<S, os::native_char>::value)>
os::success_info current_path(const S& p)
{
    const native_cstring_arg<S> arg(p);
    VX_RET_ERR_IF(!arg, arg.get_error());
    return os::fs::set_current_directory(arg.c_str());
}

//=============================================================================
// temp_directory_path
//=============================================================================

inline expected<path, os::error_info> temp_directory_path()
{
    return detail::get_path(os::fs::temp_directory);
}

inline os::success_info temp_directory_path_into(path& out)
{
    return detail::get_path_into(out, os::fs::temp_directory);
}

inline expected<size_t, os::error_info> temp_directory_path_into(os::native_char* buffer, size_t capacity)
{
    return os::fs::temp_directory(buffer, capacity);
}

//=============================================================================
// user_directory
//=============================================================================

inline expected<path, os::error_info> user_directory(user_folder folder)
{
    return detail::get_path(os::fs::user_directory, folder);
}

inline os::success_info user_directory_into(user_folder folder, path& out)
{
    return detail::get_path_into(out, os::fs::user_directory, folder);
}

inline expected<size_t, os::error_info> user_directory_into(user_folder folder, os::native_char* buffer, size_t capacity)
{
    return os::fs::user_directory(folder, buffer, capacity);
}

//=============================================================================
// read_symlink
//=============================================================================

// Where a symlink points to, as it is written in the symlink
template <typename S, VX_REQUIRES(traits::is_cstring_arg<S, os::native_char>::value)>
expected<path, os::error_info> read_symlink(const S& p)
{
    const native_cstring_arg<S> arg(p);
    VX_RET_UNEXPECTED_IF(!arg, arg.get_error());
    return detail::get_path(os::fs::read_symlink, arg.c_str());
}

template <typename S, VX_REQUIRES(traits::is_cstring_arg<S, os::native_char>::value)>
os::success_info read_symlink_into(const S& p, path& out)
{
    const native_cstring_arg<S> arg(p);
    VX_RET_ERR_IF(!arg, arg.get_error());
    VX_ASSERT(!detail::is_part_of(arg.c_str(), out));
    return detail::get_path_into(out, os::fs::read_symlink, arg.c_str());
}

template <typename S, VX_REQUIRES(traits::is_cstring_arg<S, os::native_char>::value)>
expected<size_t, os::error_info> read_symlink_into(const S& p, os::native_char* buffer, size_t capacity)
{
    const native_cstring_arg<S> arg(p);
    VX_RET_UNEXPECTED_IF(!arg, arg.get_error());
    return os::fs::read_symlink(arg.c_str(), buffer, capacity);
}

//=============================================================================
// absolute
//=============================================================================

// Puts the current path before p if it is relative, so an empty path is the current one. Does not
// resolve symlinks, and there can be no file.
template <typename S, VX_REQUIRES(traits::is_cstring_arg<S, os::native_char>::value)>
expected<path, os::error_info> absolute(const S& p)
{
    const native_cstring_arg<S> arg(p);
    VX_RET_UNEXPECTED_IF(!arg, arg.get_error());
    if (*arg.c_str() == 0)
    {
        return current_path();
    }
    return detail::get_path(os::fs::absolute, arg.c_str());
}

template <typename S, VX_REQUIRES(traits::is_cstring_arg<S, os::native_char>::value)>
os::success_info absolute_into(const S& p, path& out)
{
    const native_cstring_arg<S> arg(p);
    VX_RET_ERR_IF(!arg, arg.get_error());
    VX_ASSERT(!detail::is_part_of(arg.c_str(), out));
    if (*arg.c_str() == 0)
    {
        return current_path_into(out);
    }
    return detail::get_path_into(out, os::fs::absolute, arg.c_str());
}

template <typename S, VX_REQUIRES(traits::is_cstring_arg<S, os::native_char>::value)>
expected<size_t, os::error_info> absolute_into(const S& p, os::native_char* buffer, size_t capacity)
{
    const native_cstring_arg<S> arg(p);
    VX_RET_UNEXPECTED_IF(!arg, arg.get_error());
    if (*arg.c_str() == 0)
    {
        return current_path_into(buffer, capacity);
    }
    return os::fs::absolute(arg.c_str(), buffer, capacity);
}

//=============================================================================
// canonical
//=============================================================================

// The one absolute path without symlinks, "." or "..". The file must exist.
template <typename S, VX_REQUIRES(traits::is_cstring_arg<S, os::native_char>::value)>
expected<path, os::error_info> canonical(const S& p)
{
    const native_cstring_arg<S> arg(p);
    VX_RET_UNEXPECTED_IF(!arg, arg.get_error());
    return detail::get_path(os::fs::canonical, arg.c_str());
}

template <typename S, VX_REQUIRES(traits::is_cstring_arg<S, os::native_char>::value)>
os::success_info canonical_into(const S& p, path& out)
{
    const native_cstring_arg<S> arg(p);
    VX_RET_ERR_IF(!arg, arg.get_error());
    VX_ASSERT(!detail::is_part_of(arg.c_str(), out));
    return detail::get_path_into(out, os::fs::canonical, arg.c_str());
}

template <typename S, VX_REQUIRES(traits::is_cstring_arg<S, os::native_char>::value)>
expected<size_t, os::error_info> canonical_into(const S& p, os::native_char* buffer, size_t capacity)
{
    const native_cstring_arg<S> arg(p);
    VX_RET_UNEXPECTED_IF(!arg, arg.get_error());
    return os::fs::canonical(arg.c_str(), buffer, capacity);
}

//=============================================================================
// weakly_canonical
//=============================================================================

// canonical for as much of p as there is, and then the rest normalized. Unlike in the standard
// library, the result is always absolute.
template <typename S, VX_REQUIRES(traits::is_cstring_arg<S, os::native_char>::value)>
expected<path, os::error_info> weakly_canonical(const S& p)
{
    const native_cstring_arg<S> arg(p);
    VX_RET_UNEXPECTED_IF(!arg, arg.get_error());
    return detail::get_path(os::fs::weakly_canonical, detail::or_current(arg.c_str()));
}

template <typename S, VX_REQUIRES(traits::is_cstring_arg<S, os::native_char>::value)>
os::success_info weakly_canonical_into(const S& p, path& out)
{
    const native_cstring_arg<S> arg(p);
    VX_RET_ERR_IF(!arg, arg.get_error());
    VX_ASSERT(!detail::is_part_of(arg.c_str(), out));
    return detail::get_path_into(out, os::fs::weakly_canonical, detail::or_current(arg.c_str()));
}

template <typename S, VX_REQUIRES(traits::is_cstring_arg<S, os::native_char>::value)>
expected<size_t, os::error_info> weakly_canonical_into(const S& p, os::native_char* buffer, size_t capacity)
{
    const native_cstring_arg<S> arg(p);
    VX_RET_UNEXPECTED_IF(!arg, arg.get_error());
    return os::fs::weakly_canonical(detail::or_current(arg.c_str()), buffer, capacity);
}

//=============================================================================
// relative
//=============================================================================

// These resolve both paths first, which allocates, and then write the result like the others. So p can be
// a part of out.

namespace detail {

// Writes like the functions of os::fs
inline expected<size_t, os::error_info> write_relative(const path& p, const path& base, bool proximate, os::native_char* buffer, size_t capacity)
{
    const auto info = os::path::detail::analyze_relative(p.data(), p.size(), base.data(), base.size());

    size_t size = 0;
    if (info.exists)
    {
        size = os::path::detail::write_relative(p.data(), p.size(), info, buffer, capacity);
    }
    else if (proximate)
    {
        size = p.size();
        if (size < capacity)
        {
            mem::copy(buffer, p.data(), size * sizeof(*buffer));
        }
    }

    if (size < capacity)
    {
        buffer[size] = 0;
    }
    return size;
}

struct relative_paths
{
    path p;
    path base;

    template <typename S1, typename S2>
    os::success_info resolve(const S1& p_arg, const S2& base_arg)
    {
        const os::success_info result = fs::weakly_canonical_into(p_arg, p);
        VX_RET_IF_UL(!result, result);
        return fs::weakly_canonical_into(base_arg, base);
    }
};

} // namespace detail

// How to get from base to p. Resolves symlinks first, unlike lexically_relative. Empty if there is no
// way. Neither has to exist. Without a base it is the current path.
template <typename S1, typename S2, VX_REQUIRES(traits::is_cstring_arg<S1, os::native_char>::value&& traits::is_cstring_arg<S2, os::native_char>::value)>
expected<path, os::error_info> relative(const S1& p, const S2& base)
{
    detail::relative_paths paths;
    const os::error_info e = paths.resolve(p, base);
    VX_RET_UNEXPECTED_IF(e, e);
    return detail::get_path(detail::write_relative, paths.p, paths.base, false);
}

template <typename S1, typename S2, VX_REQUIRES(traits::is_cstring_arg<S1, os::native_char>::value&& traits::is_cstring_arg<S2, os::native_char>::value)>
os::success_info relative_into(const S1& p, const S2& base, path& out)
{
    detail::relative_paths paths;
    const os::success_info result = paths.resolve(p, base);
    VX_RET_IF_UL(!result, result);
    return detail::get_path_into(out, detail::write_relative, paths.p, paths.base, false);
}

template <typename S1, typename S2, VX_REQUIRES(traits::is_cstring_arg<S1, os::native_char>::value&& traits::is_cstring_arg<S2, os::native_char>::value)>
expected<size_t, os::error_info> relative_into(const S1& p, const S2& base, os::native_char* buffer, size_t capacity)
{
    detail::relative_paths paths;
    const os::error_info e = paths.resolve(p, base);
    VX_RET_UNEXPECTED_IF(e, e);
    return detail::write_relative(paths.p, paths.base, false, buffer, capacity);
}

template <typename S, VX_REQUIRES(traits::is_cstring_arg<S, os::native_char>::value)>
expected<path, os::error_info> relative(const S& p)
{
    return fs::relative(p, VX_OS_NATIVE_LITERAL("."));
}

template <typename S, VX_REQUIRES(traits::is_cstring_arg<S, os::native_char>::value)>
os::success_info relative_into(const S& p, path& out)
{
    return fs::relative_into(p, VX_OS_NATIVE_LITERAL("."), out);
}

template <typename S, VX_REQUIRES(traits::is_cstring_arg<S, os::native_char>::value)>
expected<size_t, os::error_info> relative_into(const S& p, os::native_char* buffer, size_t capacity)
{
    return fs::relative_into(p, VX_OS_NATIVE_LITERAL("."), buffer, capacity);
}

//=============================================================================
// proximate
//=============================================================================

// relative, or the absolute path if there is no way
template <typename S1, typename S2, VX_REQUIRES(traits::is_cstring_arg<S1, os::native_char>::value&& traits::is_cstring_arg<S2, os::native_char>::value)>
expected<path, os::error_info> proximate(const S1& p, const S2& base)
{
    detail::relative_paths paths;
    const os::error_info e = paths.resolve(p, base);
    VX_RET_UNEXPECTED_IF(e, e);
    return detail::get_path(detail::write_relative, paths.p, paths.base, true);
}

template <typename S1, typename S2, VX_REQUIRES(traits::is_cstring_arg<S1, os::native_char>::value&& traits::is_cstring_arg<S2, os::native_char>::value)>
os::success_info proximate_into(const S1& p, const S2& base, path& out)
{
    detail::relative_paths paths;
    const os::success_info result = paths.resolve(p, base);
    VX_RET_IF_UL(!result, result);
    return detail::get_path_into(out, detail::write_relative, paths.p, paths.base, true);
}

template <typename S1, typename S2, VX_REQUIRES(traits::is_cstring_arg<S1, os::native_char>::value&& traits::is_cstring_arg<S2, os::native_char>::value)>
expected<size_t, os::error_info> proximate_into(const S1& p, const S2& base, os::native_char* buffer, size_t capacity)
{
    detail::relative_paths paths;
    const os::error_info e = paths.resolve(p, base);
    VX_RET_UNEXPECTED_IF(e, e);
    return detail::write_relative(paths.p, paths.base, true, buffer, capacity);
}

template <typename S, VX_REQUIRES(traits::is_cstring_arg<S, os::native_char>::value)>
expected<path, os::error_info> proximate(const S& p)
{
    return fs::proximate(p, VX_OS_NATIVE_LITERAL("."));
}

template <typename S, VX_REQUIRES(traits::is_cstring_arg<S, os::native_char>::value)>
os::success_info proximate_into(const S& p, path& out)
{
    return fs::proximate_into(p, VX_OS_NATIVE_LITERAL("."), out);
}

template <typename S, VX_REQUIRES(traits::is_cstring_arg<S, os::native_char>::value)>
expected<size_t, os::error_info> proximate_into(const S& p, os::native_char* buffer, size_t capacity)
{
    return fs::proximate_into(p, VX_OS_NATIVE_LITERAL("."), buffer, capacity);
}

} // namespace fs
} // namespace vx
