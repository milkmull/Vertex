#pragma once

#include "vertex/base/flags.hpp"
#include "vertex/base/types.hpp"
#include "vertex/config/export.hpp"
#include "vertex/base/error/expected.hpp"
#include "vertex/base/error/return_macros.hpp"
#include "vertex/base/time/time_point.hpp"
#include "vertex/os/error_info.hpp"
#include "vertex/os/handle.hpp"
#include "vertex/os/native_string.hpp"

namespace vx {
namespace os {
namespace fs {

//=============================================================================
// Conventions
//
// Errors:  every function reports failure as an error_info. Its portable code
//          says what went wrong (resource_not_found, permission_denied, ...) and
//          native() holds the OS error, or no_error() if this layer detected the
//          failure itself.
//
// Buffers: functions that produce a path take (native_char* buf, size_t cap) and
//          return the length of the result, excluding the terminating NUL. If the
//          returned length is >= cap the result did not fit and the contents of
//          buf are unspecified: call again with at least length + 1 characters.
//
// Paths:   paths are passed to the OS as given. Nothing is normalized, and no
//          long path prefix is added.
//=============================================================================

//=============================================================================
// File Types
//=============================================================================

enum class file_type
{
    none, // not queried
    not_found,
    regular,
    directory,
    symlink,
    block,
    character,
    fifo,
    socket,
    unknown
};

//=============================================================================
// File Permissions
//=============================================================================

// https://en.cppreference.com/w/cpp/filesystem/file_permissions

VX_FLAGS_UT_DECLARE_BEGIN(file_permissions, unsigned int)
{
    none = 0, // No permissions

    owner_read = 0400,  // Owner has read permission
    owner_write = 0200, // Owner has write permission
    owner_exec = 0100,  // Owner has execute permission
    owner_all = 0700,   // Owner has all permissions

    group_read = 040,  // Group has read permission
    group_write = 020, // Group has write permission
    group_exec = 010,  // Group has execute permission
    group_all = 070,   // Group has all permissions

    others_read = 04,  // Others have read permission
    others_write = 02, // Others have write permission
    others_exec = 01,  // Others have execute permission
    others_all = 07,   // Others have all permissions

    all_read = owner_read | group_read | others_read,     // All users have read permission
    all_write = owner_write | group_write | others_write, // All users have write permission
    all_read_write = all_read | all_write,                // All users have read and write permissions
    all_exec = owner_exec | group_exec | others_exec,     // All users have execute permission

    all = 0777, // All permissions for owner, group, and others

    set_uid = 04000, // Set user ID on execution
    set_gid = 02000, // Set group ID on execution

    mask = 07777,    // Bitmask for all permissions and special bits
    unknown = 0xffff // Unknown or invalid permissions

} VX_FLAGS_DECLARE_END(file_permissions);

//=============================================================================
// File Info
//=============================================================================

using file_time = time::time_point;

// Identifies a file on a volume. Used to implement equivalent().
struct file_id
{
    uint64_t device;     // st_dev / volume serial number
    uint64_t index;      // st_ino / low 64 bits of the file id
    uint64_t index_high; // high 64 bits of a 128-bit file id (ReFS), 0 where ids are 64-bit

    bool operator==(const file_id& o) const noexcept
    {
        return device == o.device && index == o.index && index_high == o.index_high;
    }
};

struct file_stat
{
    file_type type;
    file_permissions permissions;
    uint64_t size;
    uint64_t hard_links;
    file_time modified;
    file_time accessed;
    file_time changed; // ctime on POSIX, change time on Windows
    file_id id;
};

//=========================================================================
// metadata
//=========================================================================

VX_API expected<file_stat, error_info> stat(const native_cstring p);  // follows symlinks
VX_API expected<file_stat, error_info> lstat(const native_cstring p); // does not follow symlinks
VX_API expected<file_stat, error_info> fstat(native_handle h);

// If p is a symlink and is not followed, this does nothing on systems where links have no
// permissions of their own (Linux).
VX_API success_info set_permissions(const native_cstring p, file_permissions mode, bool follow_symlinks = true);
VX_API success_info set_permissions(native_handle h, file_permissions mode);

VX_API success_info set_modified_time(const native_cstring p, file_time t);
VX_API success_info set_modified_time(native_handle h, file_time t);

// Path versions of the handle operations in io.hpp. Follow symlinks.
VX_API expected<uint64_t, error_info> file_size(const native_cstring p); // directories are invalid_argument
VX_API success_info resize_file(const native_cstring p, uint64_t size);

//=========================================================================
// files and directories
//=========================================================================

// Follows symlinks, so a dangling symlink does not exist. A missing path is
// false, not an error. Errors are for failing to find out (e.g. permission_denied).
VX_API expected<bool, error_info> exists(const native_cstring p);


// True if both are the same file, also if the paths are different. Follows symlinks. Both must exist.
inline expected<bool, error_info> equivalent(const native_cstring p1, const native_cstring p2)
{
    const auto s1 = stat(p1);
    VX_RET_UNEXPECTED_IF(!s1, s1.error());
    const auto s2 = stat(p2);
    VX_RET_UNEXPECTED_IF(!s2, s2.error());
    return s1.value().id == s2.value().id;
}

VX_API success_info create_directory(const native_cstring p, file_permissions mode = file_permissions::all); // single level, an existing directory is resource_already_exists
VX_API success_info remove_file(const native_cstring p);                                                     // unlink, not for directories
VX_API success_info remove_directory(const native_cstring p);                                                // rmdir, must be empty

// Replaces an existing file at `to`. Windows cannot replace a directory or a file
// that is open elsewhere, and does not rename across volumes.
VX_API success_info rename(const native_cstring from, const native_cstring to);

//=========================================================================
// directory iteration
//=========================================================================

// Plain data, no allocation. It can be moved to another place while it is open, but then don't use the old
// one: only one of them can be closed.
// The fields start with an underscore because only the functions below may use them.
struct directory_data
{
#if defined(VX_OS_WINDOWS)
    void* _find = nullptr; // HANDLE
    bool _pending = false; // _data holds an entry that was not returned yet
    bool _done = false;

    // WIN32_FIND_DATAW. Verified against the real type by static_assert in the .cpp.
    // An array of uint32_t for the alignment.
    uint32_t _data[148];
#else
    void* _stream = nullptr; // DIR*
#endif
};

struct directory_entry
{
    native_cstring name; // valid until the next read_directory / close_directory
    file_type type;
};

VX_API success_info open_directory(directory_data& d, const native_cstring p);           // d must not be open
VX_API expected<bool, error_info> read_directory(directory_data& d, directory_entry& entry); // false at end, never yields "." or ".."
VX_API success_info close_directory(directory_data& d);                                  // leaves d empty, also on failure

inline bool is_directory_open(const directory_data& d) noexcept
{
#if defined(VX_OS_WINDOWS)
    return d._done || is_valid_handle(d._find);
#else
    return d._stream != nullptr;
#endif
}

//=========================================================================
// links
//=========================================================================

VX_API success_info create_symlink(const native_cstring target, const native_cstring link, bool target_is_directory);
VX_API success_info create_hard_link(const native_cstring target, const native_cstring link);

// Symlinks and, on Windows, junctions. Anything else is invalid_argument.
VX_API expected<size_t, error_info> read_symlink(const native_cstring p, native_char* buf, size_t cap);

//=========================================================================
// path resolution
//=========================================================================

// Resolves symlinks. The path must exist.
VX_API expected<size_t, error_info> canonical(const native_cstring p, native_char* buf, size_t cap);

// canonical for as much of p as exists, and then the rest normalized. The result is always absolute.
// This works in buf, which needs room for the absolute path, so the returned size can be more than that
// of the result if it did not fit.
VX_API expected<size_t, error_info> weakly_canonical(const native_cstring p, native_char* buf, size_t cap);

// Lexical only: no symlink resolution, and the path need not exist. Windows also resolves
// "." and "..". POSIX keeps them, because "a/.." is not always "." if a is a symlink.
VX_API expected<size_t, error_info> absolute(const native_cstring p, native_char* buf, size_t cap);

VX_API expected<size_t, error_info> current_directory(native_char* buf, size_t cap);
VX_API success_info set_current_directory(const native_cstring p);

// Without a trailing separator, except for a root.
VX_API expected<size_t, error_info> temp_directory(native_char* buf, size_t cap);

enum class user_folder
{
    home,
    desktop,
    documents,
    downloads,
    music,
    pictures,
    videos
};

VX_API expected<size_t, error_info> user_directory(user_folder folder, native_char* buf, size_t cap);

//=========================================================================
// Space
//=========================================================================

struct space_info
{
    uint64_t capacity;
    uint64_t free;
    uint64_t available; // free space available to the calling user
};

VX_API expected<space_info, error_info> space(const native_cstring p);

//=========================================================================
// copy
//=========================================================================

enum class copy_options
{
    none,
    overwrite_existing,
    fail_if_exists
};

// Copies the contents and permissions of a regular file. Follows symlinks. Lets the system
// do the copy where it can (reflink, copy_file_range, sendfile, CopyFileEx).
// If it fails, a file that this created is removed again, but an existing file that was
// being overwritten is lost.
VX_API success_info copy_file(const native_cstring from, const native_cstring to, copy_options options);

} // namespace fs
} // namespace os
} // namespace vx
