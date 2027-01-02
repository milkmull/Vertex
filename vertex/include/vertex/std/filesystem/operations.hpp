#pragma once

#include "vertex/base/error/assert.hpp"
#include "vertex/base/error/expected.hpp"
#include "vertex/base/error/return_macros.hpp"
#include "vertex/base/flags.hpp"
#include "vertex/base/requires.hpp"
#include "vertex/base/types.hpp"
#include "vertex/base/utility.hpp"
#include "vertex/os/filesystem.hpp"
#include "vertex/os/io.hpp"
#include "vertex/std/container/vector.hpp"
#include "vertex/std/filesystem/directory_iterator.hpp"
#include "vertex/std/filesystem/file_status.hpp"
#include "vertex/std/filesystem/paths.hpp"
#include "vertex/std/path/path.hpp"
#include "vertex/std/string/string_arg.hpp"

// Functions that return an expected<bool> say if they did something: it is false, and not an error, if
// there was nothing to do. So test for an error with if (!result), and use result.value() for the rest.

namespace vx {
namespace fs {

using os::fs::space_info;

//=============================================================================
// create
//=============================================================================

// An empty file. If there is a file already, it does not change.
template <typename S, VX_REQUIRES(traits::is_cstring_arg<S, os::native_char>::value)>
os::success_info create_file(const S& p)
{
    const native_cstring_arg<S> arg(p);
    VX_RET_ERR_IF(!arg, arg.get_error());

    os::native_handle h;
    const os::success_info result = os::open(h, arg.c_str(), os::rw_mode::append);
    VX_RET_IF_UL(!result, result);
    os::close(h);
    return result;
}

namespace detail {

inline expected<bool, os::error_info> create_directory(os::native_cstring p, file_permissions perms)
{
    const os::error_info e = os::fs::create_directory(p, perms);
    if (e)
    {
        // For some directories that exist the error is another one, such as the root of a drive
        const auto s = os::fs::stat(p);
        VX_RET_UNEXPECTED_IF(!s || !fs::is_directory(s.value()), e);
    }
    return !e;
}

inline expected<bool, os::error_info> create_directories(os::native_cstring p)
{
    const auto result = detail::create_directory(p, file_permissions::all);
    if (result || result.error() != err::resource_not_found)
    {
        return result;
    }

    // one after the other from the root, also for paths such as "a/../b"
    const cpath_view all(p);
    path current;
    success ok = current.reserve(all.size() + 1);
    VX_RET_UNEXPECTED_ERR_IF(!ok, ok);
    ok = current.assign(all.root_path());
    VX_RET_UNEXPECTED_ERR_IF(!ok, ok);

    bool created = false;
    for (const path_view name : all.relative_path())
    {
        if (name.empty())
        {
            continue; // after a separator at the end
        }

        ok = current.append(name);
        VX_RET_UNEXPECTED_ERR_IF(!ok, ok);
        const auto next = detail::create_directory(current.c_str(), file_permissions::all);
        VX_RET_UNEXPECTED_IF(!next, next.error());
        created = next.value();
    }

    VX_RET_UNEXPECTED_IF(all.empty(), result.error());
    return created;
}

} // namespace detail

// False if it exists already. The directory that it is in must exist.
template <typename S, VX_REQUIRES(traits::is_cstring_arg<S, os::native_char>::value)>
expected<bool, os::error_info> create_directory(const S& p, file_permissions perms = file_permissions::all)
{
    const native_cstring_arg<S> arg(p);
    VX_RET_UNEXPECTED_IF(!arg, arg.get_error());
    return detail::create_directory(arg.c_str(), perms);
}

// Also the directories that it is in
template <typename S, VX_REQUIRES(traits::is_cstring_arg<S, os::native_char>::value)>
expected<bool, os::error_info> create_directories(const S& p)
{
    const native_cstring_arg<S> arg(p);
    VX_RET_UNEXPECTED_IF(!arg, arg.get_error());
    return detail::create_directories(arg.c_str());
}

//=============================================================================
// links
//=============================================================================

// target is relative to the directory of link, and does not have to exist. Windows has other symlinks for
// directories, so use create_directory_symlink for those.
template <typename S1, typename S2, VX_REQUIRES(traits::is_cstring_arg<S1, os::native_char>::value&& traits::is_cstring_arg<S2, os::native_char>::value)>
os::success_info create_symlink(const S1& target, const S2& link)
{
    const native_cstring_arg<S1> target_arg(target);
    VX_RET_ERR_IF(!target_arg, target_arg.get_error());
    const native_cstring_arg<S2> link_arg(link);
    VX_RET_ERR_IF(!link_arg, link_arg.get_error());
    return os::fs::create_symlink(target_arg.c_str(), link_arg.c_str(), false);
}

template <typename S1, typename S2, VX_REQUIRES(traits::is_cstring_arg<S1, os::native_char>::value&& traits::is_cstring_arg<S2, os::native_char>::value)>
os::success_info create_directory_symlink(const S1& target, const S2& link)
{
    const native_cstring_arg<S1> target_arg(target);
    VX_RET_ERR_IF(!target_arg, target_arg.get_error());
    const native_cstring_arg<S2> link_arg(link);
    VX_RET_ERR_IF(!link_arg, link_arg.get_error());
    return os::fs::create_symlink(target_arg.c_str(), link_arg.c_str(), true);
}

template <typename S1, typename S2, VX_REQUIRES(traits::is_cstring_arg<S1, os::native_char>::value&& traits::is_cstring_arg<S2, os::native_char>::value)>
os::success_info create_hard_link(const S1& target, const S2& link)
{
    const native_cstring_arg<S1> target_arg(target);
    VX_RET_ERR_IF(!target_arg, target_arg.get_error());
    const native_cstring_arg<S2> link_arg(link);
    VX_RET_ERR_IF(!link_arg, link_arg.get_error());
    return os::fs::create_hard_link(target_arg.c_str(), link_arg.c_str());
}

// Makes another symlink with the same target. If that is relative, it can be another file from there.
template <typename S1, typename S2, VX_REQUIRES(traits::is_cstring_arg<S1, os::native_char>::value&& traits::is_cstring_arg<S2, os::native_char>::value)>
os::success_info copy_symlink(const S1& from, const S2& to)
{
    const auto target = fs::read_symlink(from);
    VX_RET_IF_UL(!target, target.error());
    const auto to_directory = fs::is_directory(from);
    VX_RET_IF_UL(!to_directory, to_directory.error());
    return to_directory.value() ? fs::create_directory_symlink(target.value(), to) : fs::create_symlink(target.value(), to);
}

//=============================================================================
// rename and resize_file
//=============================================================================

// Replaces a file at to. Not to another volume.
template <typename S1, typename S2, VX_REQUIRES(traits::is_cstring_arg<S1, os::native_char>::value&& traits::is_cstring_arg<S2, os::native_char>::value)>
os::success_info rename(const S1& from, const S2& to)
{
    const native_cstring_arg<S1> from_arg(from);
    VX_RET_ERR_IF(!from_arg, from_arg.get_error());
    const native_cstring_arg<S2> to_arg(to);
    VX_RET_ERR_IF(!to_arg, to_arg.get_error());
    return os::fs::rename(from_arg.c_str(), to_arg.c_str());
}

template <typename S, VX_REQUIRES(traits::is_cstring_arg<S, os::native_char>::value)>
os::success_info resize_file(const S& p, uint64_t size)
{
    const native_cstring_arg<S> arg(p);
    VX_RET_ERR_IF(!arg, arg.get_error());
    return os::fs::resize_file(arg.c_str(), size);
}

//=============================================================================
// remove
//=============================================================================

namespace detail {

// False if there is nothing
inline expected<bool, os::error_info> remove(os::native_cstring p, file_type type)
{
    const os::error_info e = type == file_type::directory ? os::fs::remove_directory(p) : os::fs::remove_file(p);
    VX_RET_UNEXPECTED_IF(e && e != err::resource_not_found, e);
    return !e;
}

// Nothing but a root, such as "/" or "c:\\"
inline bool is_root(path_view p) noexcept
{
    return !p.empty() && !p.has_relative_path();
}

inline expected<uint64_t, os::error_info> remove_all(os::native_cstring p)
{
    // surely a mistake
    VX_RET_UNEXPECTED_IF(is_root(p), err::invalid_argument);

    const auto s = fs::symlink_status(p);
    VX_RET_UNEXPECTED_IF(!s, s.error());
    if (!fs::exists(s.value()))
    {
        return uint64_t(0);
    }
    if (!fs::is_directory(s.value()))
    {
        const auto removed = detail::remove(p, s.value().type);
        VX_RET_UNEXPECTED_IF(!removed, removed.error());
        return uint64_t(removed.value());
    }

    path current;
    success ok = current.assign(p);
    VX_RET_UNEXPECTED_ERR_IF(!ok, ok);
    ok = current.reserve(current.size() + 256);
    VX_RET_UNEXPECTED_ERR_IF(!ok, ok);

    // the directories that current is in
    basic_vector<directory, mem::default_allocator<directory>> parents;
    uint64_t count = 0;
    bool enter = true;

    do
    {
        if (enter)
        {
            directory d;
            const os::error_info e = d.open(current.c_str());
            VX_RET_UNEXPECTED_IF(e, e);
            const auto pushed = parents.push_back(vx::move(d));
            VX_RET_UNEXPECTED_IF(!pushed, pushed.error());
        }

        directory& d = parents.back();
        os::fs::directory_entry entry;
        const auto found = d.read(entry);
        VX_RET_UNEXPECTED_IF(!found, found.error());

        file_type type = file_type::directory;
        if (found.value())
        {
            ok = d.has_entry ? current.replace_filename(entry.name) : current.append(entry.name);
            VX_RET_UNEXPECTED_ERR_IF(!ok, ok);
            d.has_entry = true;
            type = entry.type;
        }
        else
        {
            // it is empty now
            if (d.has_entry)
            {
                current.pop_back();
            }
            parents.pop_back(); // closes it first
        }

        enter = found.value() && type == file_type::directory;
        if (!enter)
        {
            const auto removed = detail::remove(current.c_str(), type);
            VX_RET_UNEXPECTED_IF(!removed, removed.error());
            count += removed.value();
        }
    } while (!parents.empty());

    return count;
}

} // namespace detail

// A file, a symlink (not what it points to) or an empty directory. False if there is nothing.
template <typename S, VX_REQUIRES(traits::is_cstring_arg<S, os::native_char>::value)>
expected<bool, os::error_info> remove(const S& p)
{
    const native_cstring_arg<S> arg(p);
    VX_RET_UNEXPECTED_IF(!arg, arg.get_error());

    const auto s = fs::symlink_status(arg.c_str());
    VX_RET_UNEXPECTED_IF(!s, s.error());
    return fs::exists(s.value()) ? detail::remove(arg.c_str(), s.value().type) : false;
}

// Also everything in a directory. Does not follow symlinks, but removes them. Returns how many files and
// directories it removed, and stops at the first error. An error if p is the root.
//
// Don't use this where other users can write: they can replace a directory with a symlink at the same time.
template <typename S, VX_REQUIRES(traits::is_cstring_arg<S, os::native_char>::value)>
expected<uint64_t, os::error_info> remove_all(const S& p)
{
    const native_cstring_arg<S> arg(p);
    VX_RET_UNEXPECTED_IF(!arg, arg.get_error());
    return detail::remove_all(arg.c_str());
}

//=============================================================================
// copy
//=============================================================================

VX_FLAGS_DECLARE_BEGIN(copy_options)
{
    none = 0,

    // For a file that exists already. Only one of them, and without one it is an error.
    skip_existing = VX_BIT(0),
    overwrite_existing = VX_BIT(1),
    update_existing = VX_BIT(2), // overwrite it if it is older

    // For copy: also the directories in a directory
    recursive = VX_BIT(3),

    // For copy: without one of them, it copies what a symlink points to
    copy_symlinks = VX_BIT(4),
    skip_symlinks = VX_BIT(5),

    // For copy: no files
    directories_only = VX_BIT(6)
}
VX_FLAGS_DECLARE_END(copy_options)

namespace detail {

inline bool has_option(copy_options options, copy_options::enum_type option) noexcept
{
    return (options.raw() & option) != 0;
}

inline os::success_info to_success(const expected<bool, os::error_info>& result) noexcept
{
    return result ? os::error_info() : result.error();
}

inline expected<bool, os::error_info> copy_file(os::native_cstring from, os::native_cstring to, copy_options options)
{
    const bool skip = has_option(options, copy_options::skip_existing);
    const bool update = has_option(options, copy_options::update_existing);
    const bool overwrite = has_option(options, copy_options::overwrite_existing);
    VX_ASSERT(skip + update + overwrite <= 1);

    if (skip || update)
    {
        const auto target = fs::status(to);
        VX_RET_UNEXPECTED_IF(!target, target.error());
        if (fs::exists(target.value()))
        {
            VX_RET_UNEXPECTED_IF(!fs::is_regular_file(target.value()), err::resource_already_exists);
            const auto source = os::fs::stat(from);
            VX_RET_UNEXPECTED_IF(!source, source.error());
            if (skip || source.value().modified <= target.value().modified)
            {
                return false;
            }
        }
    }

    const os::error_info e = os::fs::copy_file(from, to, (update || overwrite) ? os::fs::copy_options::overwrite_existing : os::fs::copy_options::fail_if_exists);
    VX_RET_UNEXPECTED_IF(e, e);
    return true;
}

// With the same permissions, but so that files can be copied into it
inline os::success_info copy_empty_directory(const file_status& from, os::native_cstring to)
{
    return detail::to_success(detail::create_directory(to, (from.permissions & file_permissions::all) | file_permissions::owner_all));
}

inline os::success_info copy_directory(os::native_cstring from, const file_status& from_status, const path& to, copy_options options)
{
    // it would never end
    relative_paths paths;
    os::success_info result = paths.resolve(to, from);
    VX_RET_IF_UL(!result, result);
    const auto relative = os::path::detail::analyze_relative(paths.p.data(), paths.p.size(), paths.base.data(), paths.base.size());
    VX_RET_ERR_IF(relative.exists && relative.up == 0, err::invalid_argument);

    result = detail::copy_empty_directory(from_status, to.c_str());
    VX_RET_IF_UL(!result, result);

    const bool keep_symlinks = has_option(options, copy_options::copy_symlinks) || has_option(options, copy_options::skip_symlinks);
    const size_t from_size = str::length(from);
    path target;

    recursive_directory_iterator it(from, keep_symlinks ? directory_options::none : directory_options::follow_directory_symlink);
    for (const auto& entry : it)
    {
        VX_RET_IF_UL(!entry, entry.error());
        const cpath_view source = entry.value().path();
        const auto status = keep_symlinks ? fs::symlink_status(source) : fs::status(source);
        VX_RET_IF_UL(!status, status.error());

        // the path in from, and not only the name
        const auto* const last = source.data() + source.size();
        const auto* const rest = os::path::detail::skip_separators(source.data() + from_size, last);
        success ok = target.assign(to);
        VX_RET_IF_UL(!ok, ok);
        ok = target.append(path_view(rest, static_cast<size_t>(last - rest)));
        VX_RET_IF_UL(!ok, ok);

        if (fs::is_directory(status.value()))
        {
            if (has_option(options, copy_options::recursive))
            {
                result = detail::copy_empty_directory(status.value(), target.c_str());
            }
            else
            {
                it.disable_recursion_pending();
            }
        }
        else if (fs::is_symlink(status.value()))
        {
            if (has_option(options, copy_options::copy_symlinks))
            {
                result = fs::copy_symlink(source, target);
            }
        }
        else if (fs::is_regular_file(status.value()))
        {
            if (!has_option(options, copy_options::directories_only))
            {
                result = detail::to_success(detail::copy_file(source.c_str(), target.c_str(), options));
            }
        }
        else
        {
            result = fs::exists(status.value()) ? err::unsupported_operation : err::resource_not_found;
        }
        VX_RET_IF_UL(!result, result);
    }

    return result;
}

inline os::success_info copy(os::native_cstring from, const path& to, copy_options options)
{
    const bool keep_symlinks = has_option(options, copy_options::copy_symlinks) || has_option(options, copy_options::skip_symlinks);
    const auto s = keep_symlinks ? fs::symlink_status(from) : fs::status(from);
    VX_RET_IF_UL(!s, s.error());

    if (fs::is_directory(s.value()))
    {
        return detail::copy_directory(from, s.value(), to, options);
    }
    if (fs::is_symlink(s.value()))
    {
        return has_option(options, copy_options::copy_symlinks) ? fs::copy_symlink(from, to) : os::success_info();
    }
    VX_RET_ERR_IF(!fs::exists(s.value()), err::resource_not_found);
    VX_RET_ERR_IF(!fs::is_regular_file(s.value()), err::unsupported_operation);
    if (has_option(options, copy_options::directories_only))
    {
        return {};
    }

    const auto into = fs::is_directory(to);
    VX_RET_IF_UL(!into, into.error());
    path target;
    success ok = target.assign(to);
    VX_RET_IF_UL(!ok, ok);
    if (into.value())
    {
        ok = target.append(cpath_view(from).filename());
        VX_RET_IF_UL(!ok, ok);
    }

    return detail::to_success(detail::copy_file(from, target.c_str(), options));
}

} // namespace detail

// The contents and the permissions of a file. False if an option says not to. Only the options for a file
// that exists already are used.
template <typename S1, typename S2, VX_REQUIRES(traits::is_cstring_arg<S1, os::native_char>::value&& traits::is_cstring_arg<S2, os::native_char>::value)>
expected<bool, os::error_info> copy_file(const S1& from, const S2& to, copy_options options = copy_options::none)
{
    const native_cstring_arg<S1> from_arg(from);
    VX_RET_UNEXPECTED_IF(!from_arg, from_arg.get_error());
    const native_cstring_arg<S2> to_arg(to);
    VX_RET_UNEXPECTED_IF(!to_arg, to_arg.get_error());
    return detail::copy_file(from_arg.c_str(), to_arg.c_str(), options);
}

// A file, to a file or into a directory, or a directory and the files in it. With recursive also the
// directories in it. Stops at the first error, and then keeps what it copied so far.
//
// Unlike in the standard library, the options for files that exist also work for a directory without
// recursive, and it is an error to copy a directory into itself.
template <typename S1, typename S2, VX_REQUIRES(traits::is_cstring_arg<S1, os::native_char>::value&& traits::is_cstring_arg<S2, os::native_char>::value)>
os::success_info copy(const S1& from, const S2& to, copy_options options = copy_options::none)
{
    const native_cstring_arg<S1> from_arg(from);
    VX_RET_ERR_IF(!from_arg, from_arg.get_error());
    const native_cstring_arg<S2> to_arg(to);
    VX_RET_ERR_IF(!to_arg, to_arg.get_error());

    path to_path;
    const success ok = to_path.assign(to_arg.c_str());
    VX_RET_IF_UL(!ok, ok);
    return detail::copy(from_arg.c_str(), to_path, options);
}

//=============================================================================
// is_empty and space
//=============================================================================

// A directory without files in it, or a file without a size. An error if there is nothing.
template <typename S, VX_REQUIRES(traits::is_cstring_arg<S, os::native_char>::value)>
expected<bool, os::error_info> is_empty(const S& p)
{
    const native_cstring_arg<S> arg(p);
    VX_RET_UNEXPECTED_IF(!arg, arg.get_error());

    const auto s = os::fs::stat(arg.c_str());
    VX_RET_UNEXPECTED_IF(!s, s.error());
    if (!is_directory(s.value()))
    {
        return s.value().size == 0;
    }

    detail::directory d;
    const os::error_info e = d.open(arg.c_str());
    VX_RET_UNEXPECTED_IF(e, e);
    os::fs::directory_entry entry;
    const auto found = d.read(entry);
    VX_RET_UNEXPECTED_IF(!found, found.error());
    return !found.value();
}

// Of the volume that p is on, which must exist
template <typename S, VX_REQUIRES(traits::is_cstring_arg<S, os::native_char>::value)>
expected<space_info, os::error_info> space(const S& p)
{
    const native_cstring_arg<S> arg(p);
    VX_RET_UNEXPECTED_IF(!arg, arg.get_error());

    const auto s = os::fs::stat(arg.c_str());
    VX_RET_UNEXPECTED_IF(!s, s.error());
    if (is_directory(s.value()))
    {
        return os::fs::space(arg.c_str());
    }

    // Windows only takes a directory
    auto file = fs::canonical(arg.c_str());
    VX_RET_UNEXPECTED_IF(!file, file.error());
    return os::fs::space(file.value().remove_filename().c_str());
}

} // namespace fs
} // namespace vx
