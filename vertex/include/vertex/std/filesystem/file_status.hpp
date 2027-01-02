#pragma once

#include "vertex/base/error/expected.hpp"
#include "vertex/base/error/return_macros.hpp"
#include "vertex/base/requires.hpp"
#include "vertex/base/types.hpp"
#include "vertex/os/filesystem.hpp"
#include "vertex/std/string/string_arg.hpp"

namespace vx {
namespace fs {

using os::fs::file_permissions;
using os::fs::file_time;
using os::fs::file_type;

using file_status = os::fs::file_stat;

namespace detail {

inline expected<file_status, os::error_info> check_missing(os::native_cstring p, const expected<file_status, os::error_info>& result)
{
    if (!result)
    {
        const auto exists = os::fs::exists(p);
        if (exists && !exists.value())
        {
            file_status missing{};
            missing.type = file_type::not_found;
            return missing;
        }
    }
    return result;
}

} // namespace detail

//=============================================================================
// status
//=============================================================================

// Follows symlinks. If there is no file this is not an error, but the type is not_found.
template <typename S, VX_REQUIRES(traits::is_cstring_arg<S, os::native_char>::value)>
expected<file_status, os::error_info> status(const S& p)
{
    const native_cstring_arg<S> arg(p);
    VX_RET_UNEXPECTED_IF(!arg, arg.get_error());
    return detail::check_missing(arg.c_str(), os::fs::stat(arg.c_str()));
}

// status, but of the symlink itself if p is one
template <typename S, VX_REQUIRES(traits::is_cstring_arg<S, os::native_char>::value)>
expected<file_status, os::error_info> symlink_status(const S& p)
{
    const native_cstring_arg<S> arg(p);
    VX_RET_UNEXPECTED_IF(!arg, arg.get_error());
    return detail::check_missing(arg.c_str(), os::fs::lstat(arg.c_str()));
}

//=============================================================================
// types
//=============================================================================

inline bool exists(const file_status& s) noexcept
{
    return s.type != file_type::none && s.type != file_type::not_found;
}

inline bool is_regular_file(const file_status& s) noexcept
{
    return s.type == file_type::regular;
}

inline bool is_directory(const file_status& s) noexcept
{
    return s.type == file_type::directory;
}

inline bool is_symlink(const file_status& s) noexcept
{
    return s.type == file_type::symlink;
}

inline bool is_block_file(const file_status& s) noexcept
{
    return s.type == file_type::block;
}

inline bool is_character_file(const file_status& s) noexcept
{
    return s.type == file_type::character;
}

inline bool is_fifo(const file_status& s) noexcept
{
    return s.type == file_type::fifo;
}

inline bool is_socket(const file_status& s) noexcept
{
    return s.type == file_type::socket;
}

// a device, a pipe, a socket or something unknown
inline bool is_other(const file_status& s) noexcept
{
    return exists(s) && !is_regular_file(s) && !is_directory(s) && !is_symlink(s);
}

// With a path these get the status first. All but is_symlink follow symlinks. If you need more than
// one of them, get the status only once.

template <typename S, VX_REQUIRES(traits::is_cstring_arg<S, os::native_char>::value)>
expected<bool, os::error_info> exists(const S& p)
{
    const native_cstring_arg<S> arg(p);
    VX_RET_UNEXPECTED_IF(!arg, arg.get_error());
    return os::fs::exists(arg.c_str());
}

template <typename S, VX_REQUIRES(traits::is_cstring_arg<S, os::native_char>::value)>
expected<bool, os::error_info> is_regular_file(const S& p)
{
    const auto s = status(p);
    VX_RET_UNEXPECTED_IF(!s, s.error());
    return is_regular_file(s.value());
}

template <typename S, VX_REQUIRES(traits::is_cstring_arg<S, os::native_char>::value)>
expected<bool, os::error_info> is_directory(const S& p)
{
    const auto s = status(p);
    VX_RET_UNEXPECTED_IF(!s, s.error());
    return is_directory(s.value());
}

template <typename S, VX_REQUIRES(traits::is_cstring_arg<S, os::native_char>::value)>
expected<bool, os::error_info> is_symlink(const S& p)
{
    const auto s = symlink_status(p);
    VX_RET_UNEXPECTED_IF(!s, s.error());
    return is_symlink(s.value());
}

template <typename S, VX_REQUIRES(traits::is_cstring_arg<S, os::native_char>::value)>
expected<bool, os::error_info> is_block_file(const S& p)
{
    const auto s = status(p);
    VX_RET_UNEXPECTED_IF(!s, s.error());
    return is_block_file(s.value());
}

template <typename S, VX_REQUIRES(traits::is_cstring_arg<S, os::native_char>::value)>
expected<bool, os::error_info> is_character_file(const S& p)
{
    const auto s = status(p);
    VX_RET_UNEXPECTED_IF(!s, s.error());
    return is_character_file(s.value());
}

template <typename S, VX_REQUIRES(traits::is_cstring_arg<S, os::native_char>::value)>
expected<bool, os::error_info> is_fifo(const S& p)
{
    const auto s = status(p);
    VX_RET_UNEXPECTED_IF(!s, s.error());
    return is_fifo(s.value());
}

template <typename S, VX_REQUIRES(traits::is_cstring_arg<S, os::native_char>::value)>
expected<bool, os::error_info> is_socket(const S& p)
{
    const auto s = status(p);
    VX_RET_UNEXPECTED_IF(!s, s.error());
    return is_socket(s.value());
}

template <typename S, VX_REQUIRES(traits::is_cstring_arg<S, os::native_char>::value)>
expected<bool, os::error_info> is_other(const S& p)
{
    const auto s = status(p);
    VX_RET_UNEXPECTED_IF(!s, s.error());
    return is_other(s.value());
}

//=============================================================================
// properties
//=============================================================================

// Here it is an error if there is no file.

// not for directories
template <typename S, VX_REQUIRES(traits::is_cstring_arg<S, os::native_char>::value)>
expected<uint64_t, os::error_info> file_size(const S& p)
{
    const native_cstring_arg<S> arg(p);
    VX_RET_UNEXPECTED_IF(!arg, arg.get_error());
    return os::fs::file_size(arg.c_str());
}

template <typename S, VX_REQUIRES(traits::is_cstring_arg<S, os::native_char>::value)>
expected<uint64_t, os::error_info> hard_link_count(const S& p)
{
    const native_cstring_arg<S> arg(p);
    VX_RET_UNEXPECTED_IF(!arg, arg.get_error());
    const auto s = os::fs::stat(arg.c_str());
    VX_RET_UNEXPECTED_IF(!s, s.error());
    return s.value().hard_links;
}

template <typename S, VX_REQUIRES(traits::is_cstring_arg<S, os::native_char>::value)>
expected<file_time, os::error_info> last_write_time(const S& p)
{
    const native_cstring_arg<S> arg(p);
    VX_RET_UNEXPECTED_IF(!arg, arg.get_error());
    const auto s = os::fs::stat(arg.c_str());
    VX_RET_UNEXPECTED_IF(!s, s.error());
    return s.value().modified;
}

template <typename S, VX_REQUIRES(traits::is_cstring_arg<S, os::native_char>::value)>
os::success_info last_write_time(const S& p, file_time t)
{
    const native_cstring_arg<S> arg(p);
    VX_RET_ERR_IF(!arg, arg.get_error());
    return os::fs::set_modified_time(arg.c_str(), t);
}

//=============================================================================
// permissions
//=============================================================================

enum class perm_options
{
    replace,
    add,
    remove
};

template <typename S, VX_REQUIRES(traits::is_cstring_arg<S, os::native_char>::value)>
os::success_info permissions(const S& p, file_permissions perms, perm_options options = perm_options::replace, bool follow_symlinks = true)
{
    const native_cstring_arg<S> arg(p);
    VX_RET_ERR_IF(!arg, arg.get_error());

    if (options != perm_options::replace)
    {
        const auto old = follow_symlinks ? os::fs::stat(arg.c_str()) : os::fs::lstat(arg.c_str());
        VX_RET_IF_UL(!old, old.error());
        perms = options == perm_options::add ? old.value().permissions | perms : old.value().permissions & ~perms;
    }
    return os::fs::set_permissions(arg.c_str(), perms, follow_symlinks);
}

//=============================================================================
// equivalent
//=============================================================================

// True if both are the same file, also if the paths are different. Follows symlinks.
template <typename S1, typename S2, VX_REQUIRES(traits::is_cstring_arg<S1, os::native_char>::value&& traits::is_cstring_arg<S2, os::native_char>::value)>
expected<bool, os::error_info> equivalent(const S1& p1, const S2& p2)
{
    const native_cstring_arg<S1> arg1(p1);
    VX_RET_UNEXPECTED_IF(!arg1, arg1.get_error());
    const native_cstring_arg<S2> arg2(p2);
    VX_RET_UNEXPECTED_IF(!arg2, arg2.get_error());
    return os::fs::equivalent(arg1.c_str(), arg2.c_str());
}

} // namespace fs
} // namespace vx
