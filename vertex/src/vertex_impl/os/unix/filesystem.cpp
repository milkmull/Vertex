#include "vertex/os/filesystem.hpp"
#include "vertex/base/error/assert.hpp"
#include "vertex/base/limits.hpp"
#include "vertex/base/memory.hpp"
#include "vertex/base/string/cstring.hpp"
#include "vertex/os/heap.hpp"
#include "vertex/os/io.hpp" // set_file_size
#include "vertex/os/stream.hpp"

#include "vertex_impl/os/failure.hpp"
#include "vertex_impl/os/scoped.hpp"
#include "vertex_impl/os/unix/line_reader.hpp"
#include "vertex_impl/os/unix/unix.hpp"

#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <pwd.h>
#include <stdio.h>  // rename
#include <stdlib.h> // getenv, realpath
#include <sys/stat.h>
#include <sys/statvfs.h>
#include <unistd.h>

#if defined(VX_OS_LINUX)
    #include <linux/fs.h> // FICLONE
    #include <sys/ioctl.h>
    #include <sys/sendfile.h>
#endif

namespace vx {
namespace os {
namespace fs {

namespace {

// Stack storage with a heap fallback. Never throws; grow() reports failure instead.
class char_buffer
{
public:

    char_buffer() noexcept = default;

    ~char_buffer()
    {
        release();
    }

    char_buffer(const char_buffer&) = delete;
    char_buffer& operator=(const char_buffer&) = delete;

    // Doubles the capacity. Existing contents are NOT preserved.
    bool grow() noexcept
    {
        if (m_capacity > mem::max_array_size<char>() / 2)
        {
            return false;
        }

        char* const p = static_cast<char*>(heap::allocate(m_capacity * 2));
        if (!p)
        {
            return false;
        }

        release();
        m_data = p;
        m_capacity *= 2;
        return true;
    }

    char* data() noexcept
    {
        return m_data;
    }

    size_t capacity() const noexcept
    {
        return m_capacity;
    }

private:

    void release() noexcept
    {
        if (m_data != m_stack)
        {
            heap::deallocate(m_data, m_capacity);
        }
    }

    static constexpr size_t stack_capacity = 1024;

    char m_stack[stack_capacity];
    char* m_data = m_stack;
    size_t m_capacity = stack_capacity;
};

} // namespace

//=============================================================================
// Small helpers
//=============================================================================

// Writes s[0..n) + NUL into buf if it fits. Always returns n.
static size_t emit(native_char* buf, size_t cap, const char* s, size_t n)
{
    if (n < cap)
    {
        mem::copy(buf, s, n);
        buf[n] = '\0';
    }
    return n;
}

// Length of s without trailing separators, but keeps a root "/"
static size_t trim_separators(const char* s, size_t n)
{
    while (n > 1 && s[n - 1] == '/')
    {
        --n;
    }
    return n;
}

static bool is_dot_or_dotdot(const char* name)
{
    return name[0] == '.' && (name[1] == '\0' || (name[1] == '.' && name[2] == '\0'));
}

static success_info check(int result)
{
    return result == 0 ? success_info{} : success_info(fail());
}

// The value of an environment variable, or null if it is not set or empty
static const char* get_variable(const char* name)
{
    const char* const value = ::getenv(name);
    return (value && *value != '\0') ? value : nullptr;
}

//=============================================================================
// Type / permission / time mapping
//=============================================================================

static_assert(S_IRUSR == 0400 && S_IWGRP == 020 && S_IXOTH == 01 && S_ISUID == 04000 && S_ISGID == 02000,
    "file_permissions must match mode_t");

static mode_t to_mode(file_permissions p)
{
    return static_cast<mode_t>((p & file_permissions::mask));
}

static file_type type_from_mode(mode_t mode)
{
    switch (mode & S_IFMT)
    {
        case S_IFREG:
        {
            return file_type::regular;
        }
        case S_IFDIR:
        {
            return file_type::directory;
        }
        case S_IFLNK:
        {
            return file_type::symlink;
        }
        case S_IFBLK:
        {
            return file_type::block;
        }
        case S_IFCHR:
        {
            return file_type::character;
        }
        case S_IFIFO:
        {
            return file_type::fifo;
        }
        case S_IFSOCK:
        {
            return file_type::socket;
        }
        default:
        {
            return file_type::unknown;
        }
    }
}

static file_time to_file_time(const struct timespec& ts)
{
    return file_time{ time::seconds(ts.tv_sec) + time::nanoseconds(ts.tv_nsec) };
}

static file_stat to_file_stat(const struct stat& s)
{
    file_stat st{};
    st.type = type_from_mode(s.st_mode);
    st.permissions = file_permissions(static_cast<unsigned int>(s.st_mode) & static_cast<unsigned int>(file_permissions::mask));
    st.size = static_cast<uint64_t>(s.st_size);
    st.hard_links = static_cast<uint64_t>(s.st_nlink);

#if defined(VX_OS_APPLE)
    st.modified = to_file_time(s.st_mtimespec);
    st.accessed = to_file_time(s.st_atimespec);
    st.changed = to_file_time(s.st_ctimespec);
#else
    st.modified = to_file_time(s.st_mtim);
    st.accessed = to_file_time(s.st_atim);
    st.changed = to_file_time(s.st_ctim);
#endif

    st.id.device = static_cast<uint64_t>(s.st_dev);
    st.id.index = static_cast<uint64_t>(s.st_ino);
    return st;
}

// times[0] is the access time, which is left unchanged
static void to_times(file_time t, struct timespec (&times)[2])
{
    const int64_t total = t.time_since_epoch().as_nanoseconds();
    int64_t seconds = total / time::nanoseconds_per_second;
    int64_t ns = total % time::nanoseconds_per_second;

    if (ns < 0) // before 1970
    {
        ns += time::nanoseconds_per_second;
        --seconds;
    }

    times[0].tv_sec = 0;
    times[0].tv_nsec = UTIME_OMIT;
    times[1].tv_sec = static_cast<time_t>(seconds);
    times[1].tv_nsec = static_cast<long>(ns);
}

//=============================================================================
// metadata
//=============================================================================

expected<file_stat, error_info> stat(const native_cstring p)
{
    struct stat s{};
    if (::stat(p, &s) != 0)
    {
        return fail();
    }

    return to_file_stat(s);
}

expected<file_stat, error_info> lstat(const native_cstring p)
{
    struct stat s{};
    if (::lstat(p, &s) != 0)
    {
        return fail();
    }

    return to_file_stat(s);
}

expected<file_stat, error_info> fstat(native_handle h)
{
    struct stat s{};
    if (::fstat(h, &s) != 0)
    {
        return fail();
    }

    return to_file_stat(s);
}

success_info set_permissions(const native_cstring p, file_permissions mode, bool follow_symlinks)
{
    if (follow_symlinks)
    {
        return check(::chmod(p, to_mode(mode)));
    }

    if (::fchmodat(AT_FDCWD, p, to_mode(mode), AT_SYMLINK_NOFOLLOW) == 0)
    {
        return success_info{};
    }

    const failure f = fail();
    if (to_error_code(f.value.native()) != err::unsupported_operation)
    {
        return f;
    }

    // Either p is a link, which has no permissions of its own here, or the C library is
    // too old to support the flag at all.
    struct stat s{};
    if (::lstat(p, &s) != 0)
    {
        return fail();
    }

    return S_ISLNK(s.st_mode) ? success_info{} : check(::chmod(p, to_mode(mode)));
}

success_info set_permissions(native_handle h, file_permissions mode)
{
    return check(posix::retry_eintr([&]
        { return ::fchmod(h, to_mode(mode)); }));
}

success_info set_modified_time(const native_cstring p, file_time t)
{
    struct timespec times[2];
    to_times(t, times);
    return check(::utimensat(AT_FDCWD, p, times, 0));
}

success_info set_modified_time(native_handle h, file_time t)
{
    struct timespec times[2];
    to_times(t, times);
    return check(::futimens(h, times));
}

expected<uint64_t, error_info> file_size(const native_cstring p)
{
    struct stat s{};
    if (::stat(p, &s) != 0)
    {
        return fail();
    }

    if (S_ISDIR(s.st_mode))
    {
        return fail_with(err::invalid_argument);
    }
    if (!S_ISREG(s.st_mode))
    {
        return fail_with(err::unsupported_operation); // st_size means nothing here
    }

    return static_cast<uint64_t>(s.st_size);
}

success_info resize_file(const native_cstring p, uint64_t size)
{
    return check(posix::retry_eintr([&]
        { return ::truncate(p, static_cast<off_t>(size)); }));
}

//=============================================================================
// files and directories
//=============================================================================

expected<bool, error_info> exists(const native_cstring p)
{
    struct stat s{};
    if (::stat(p, &s) == 0)
    {
        return true;
    }

    // ENOTDIR: part of the path is a file, so nothing can be below it
    if (errno == ENOENT || errno == ENOTDIR)
    {
        return false;
    }

    return fail();
}

success_info create_directory(const native_cstring p, file_permissions mode)
{
    return check(::mkdir(p, to_mode(mode))); // filtered by the umask
}

success_info remove_file(const native_cstring p)
{
    return check(::unlink(p));
}

success_info remove_directory(const native_cstring p)
{
    return check(::rmdir(p));
}

success_info rename(const native_cstring from, const native_cstring to)
{
    return check(::rename(from, to));
}

//=============================================================================
// directory iteration
//=============================================================================

success_info open_directory(directory_data& d, const native_cstring p)
{
    VX_ASSERT(!is_directory_open(d));

    d._stream = ::opendir(p);
    return d._stream ? success_info{} : success_info(fail());
}

static file_type get_entry_type(DIR* stream, const struct dirent& e)
{
#if defined(DT_UNKNOWN)

    switch (e.d_type)
    {
        case DT_REG:
        {
            return file_type::regular;
        }
        case DT_DIR:
        {
            return file_type::directory;
        }
        case DT_LNK:
        {
            return file_type::symlink;
        }
        case DT_BLK:
        {
            return file_type::block;
        }
        case DT_CHR:
        {
            return file_type::character;
        }
        case DT_FIFO:
        {
            return file_type::fifo;
        }
        case DT_SOCK:
        {
            return file_type::socket;
        }
        default:
        {
            break; // not every file system reports the type
        }
    }

#endif

    struct stat s{};
    if (::fstatat(::dirfd(stream), e.d_name, &s, AT_SYMLINK_NOFOLLOW) != 0)
    {
        return file_type::unknown; // e.g. removed in the meantime
    }

    return type_from_mode(s.st_mode);
}

expected<bool, error_info> read_directory(directory_data& d, directory_entry& entry)
{
    VX_ASSERT(is_directory_open(d));
    DIR* const stream = static_cast<DIR*>(d._stream);

    for (;;)
    {
        errno = 0; // null means either the end or an error
        const struct dirent* const e = ::readdir(stream);

        if (!e)
        {
            if (errno != 0)
            {
                return fail();
            }

            return false;
        }

        if (is_dot_or_dotdot(e->d_name))
        {
            continue;
        }

        entry.name = e->d_name; // valid until the next read_directory / close_directory
        entry.type = get_entry_type(stream, *e);
        return true;
    }
}

success_info close_directory(directory_data& d)
{
    DIR* const stream = static_cast<DIR*>(d._stream);
    d._stream = nullptr;

    return stream ? check(::closedir(stream)) : success_info{};
}

//=============================================================================
// links
//=============================================================================

success_info create_symlink(const native_cstring target, const native_cstring link, bool /*target_is_directory*/)
{
    return check(::symlink(target, link));
}

success_info create_hard_link(const native_cstring target, const native_cstring link)
{
    return check(::link(target, link));
}

expected<size_t, error_info> read_symlink(const native_cstring p, native_char* buf, size_t cap)
{
    char_buffer scratch;

    for (;;)
    {
        // does not terminate the result, and cuts it short without an error
        const ssize_t n = ::readlink(p, scratch.data(), scratch.capacity());
        if (n < 0)
        {
            return fail(); // EINVAL (invalid_argument) if p is not a link
        }

        if (static_cast<size_t>(n) < scratch.capacity())
        {
            return emit(buf, cap, scratch.data(), static_cast<size_t>(n));
        }

        if (!scratch.grow())
        {
            return fail_with(err::out_of_memory);
        }
    }
}

//=============================================================================
// path resolution
//=============================================================================

expected<size_t, error_info> canonical(const native_cstring p, native_char* buf, size_t cap)
{
    // allocates, because PATH_MAX is not a reliable limit
    char* const resolved = ::realpath(p, nullptr);
    if (!resolved)
    {
        return fail();
    }

    const size_t n = emit(buf, cap, resolved, str::length(resolved));
    ::free(resolved);
    return n;
}

static success_info get_current_directory(char_buffer& out)
{
    while (!::getcwd(out.data(), out.capacity()))
    {
        if (errno != ERANGE)
        {
            return fail();
        }
        if (!out.grow())
        {
            return fail_with(err::out_of_memory);
        }
    }

    return success_info{};
}

expected<size_t, error_info> absolute(const native_cstring p, native_char* buf, size_t cap)
{
    const size_t size = str::length(p);
    if (size == 0)
    {
        return fail_with(err::invalid_argument);
    }

    if (p[0] == '/')
    {
        return emit(buf, cap, p, size);
    }

    char_buffer cwd;
    const success_info result = get_current_directory(cwd);
    if (!result)
    {
        return unexpected<error_info>{ error_info(result) };
    }

    const size_t cwd_size = str::length(cwd.data());
    const bool needs_sep = cwd.data()[cwd_size - 1] != '/'; // only the root ends with one
    const size_t prefix = cwd_size + (needs_sep ? 1 : 0);
    const size_t total = prefix + size;

    if (total < cap)
    {
        // p goes first, in case it is inside buf
        mem::move(buf + prefix, p, size);
        mem::copy(buf, cwd.data(), cwd_size);
        buf[prefix - 1] = '/';
        buf[total] = '\0';
    }

    return total;
}

expected<size_t, error_info> current_directory(native_char* buf, size_t cap)
{
    char_buffer cwd;
    const success_info result = get_current_directory(cwd);
    if (!result)
    {
        return unexpected<error_info>{ error_info(result) };
    }

    return emit(buf, cap, cwd.data(), str::length(cwd.data()));
}

success_info set_current_directory(const native_cstring p)
{
    return check(::chdir(p));
}

expected<size_t, error_info> temp_directory(native_char* buf, size_t cap)
{
#if defined(VX_OS_ANDROID)
    const char* path = "/data/local/tmp";
#else
    const char* path = "/tmp";
#endif

    const char* const variables[] = { "TMPDIR", "TMP", "TEMP", "TEMPDIR" };
    for (const char* variable : variables)
    {
        if (const char* const value = get_variable(variable))
        {
            path = value;
            break;
        }
    }

    struct stat s{};
    if (::stat(path, &s) != 0)
    {
        return fail();
    }
    if (!S_ISDIR(s.st_mode))
    {
        return fail_with(err::invalid_argument);
    }

    return emit(buf, cap, path, trim_separators(path, str::length(path)));
}

//=============================================================================
// user directories
//=============================================================================

static success_info get_home_directory(char_buffer& out)
{
    if (const char* const home = get_variable("HOME"))
    {
        const size_t size = str::length(home);
        while (size >= out.capacity())
        {
            if (!out.grow())
            {
                return fail_with(err::out_of_memory);
            }
        }

        emit(out.data(), out.capacity(), home, trim_separators(home, size));
        return success_info{};
    }

    // not set, e.g. in a service
    for (;;)
    {
        struct passwd entry;
        struct passwd* found = nullptr;
        const int error = ::getpwuid_r(::getuid(), &entry, out.data(), out.capacity(), &found);

        if (error == 0)
        {
            if (!found || !found->pw_dir || *found->pw_dir == '\0')
            {
                return fail_with(err::resource_not_found);
            }

            // pw_dir points into the buffer
            const size_t size = trim_separators(found->pw_dir, str::length(found->pw_dir));
            mem::move(out.data(), found->pw_dir, size);
            out.data()[size] = '\0';
            return success_info{};
        }

        if (error != ERANGE)
        {
            return fail_native(static_cast<native_error>(error));
        }
        if (!out.grow())
        {
            return fail_with(err::out_of_memory);
        }
    }
}

// Writes "<directory>/<name>"
static size_t emit_joined(native_char* buf, size_t cap, const char* directory, const char* name, size_t name_size)
{
    size_t size = str::length(directory);
    if (size == 1) // "/"
    {
        size = 0;
    }

    const size_t total = size + 1 + name_size;
    if (total < cap)
    {
        mem::copy(buf, directory, size);
        buf[size] = '/';
        mem::copy(buf + size + 1, name, name_size);
        buf[total] = '\0';
    }

    return total;
}

#if !defined(VX_OS_APPLE)

// The path in a line of the form XDG_<key>_DIR="$HOME/Music" or ="/srv/music", with the
// escapes removed. in_home is set if it is relative to the home directory.
// https://www.freedesktop.org/wiki/Software/xdg-user-dirs/
static bool parse_user_directory(const char* line, size_t size, const char* key, char (&path)[posix::line_reader::max_line], size_t& path_size, bool& in_home)
{
    const char* const end = line + size;
    const char* p = line;

    while (p != end && (*p == ' ' || *p == '\t'))
    {
        ++p;
    }

    const auto skip = [&](const char* text)
    {
        const size_t n = str::length(text);
        if (static_cast<size_t>(end - p) < n || mem::compare(p, text, n) != 0)
        {
            return false;
        }
        p += n;
        return true;
    };

    if (!skip("XDG_") || !skip(key) || !skip("_DIR=\""))
    {
        return false;
    }

    in_home = skip("$HOME");
    if (p == end || (*p != '/' && !(in_home && *p == '"')))
    {
        return false; // only absolute paths are allowed
    }

    path_size = 0;
    for (; p != end && *p != '"'; ++p)
    {
        if (*p == '\\' && p + 1 != end)
        {
            ++p;
        }
        path[path_size++] = *p; // never longer than the line
    }

    return p != end;
}

// Returns false if the user has no setting for this directory
static bool find_user_directory(const char* home, const char* key, native_char* buf, size_t cap, size_t& length)
{
    constexpr const char file_name[] = "user-dirs.dirs";
    constexpr const char default_name[] = ".config/user-dirs.dirs";

    const char* const config = get_variable("XDG_CONFIG_HOME");
    const char* const directory = config ? config : home;
    const char* const name = config ? file_name : default_name;
    const size_t name_size = str::length(name);

    char_buffer file_path;
    while (emit_joined(file_path.data(), file_path.capacity(), directory, name, name_size) >= file_path.capacity())
    {
        if (!file_path.grow())
        {
            return false;
        }
    }

    posix::line_reader file(file_path.data());
    const char* line = nullptr;
    size_t size = 0;
    bool found = false;

    // The file is a shell script, so the last assignment is the one that counts
    while (file.next(line, size))
    {
        char path[posix::line_reader::max_line];
        size_t path_size = 0;
        bool in_home = false;

        if (!parse_user_directory(line, size, key, path, path_size, in_home))
        {
            continue;
        }

        found = true;

        if (!in_home)
        {
            length = emit(buf, cap, path, trim_separators(path, path_size));
            continue;
        }

        // path is empty or starts with '/'
        path_size = path_size != 0 ? trim_separators(path, path_size) : 0;
        length = path_size > 1 ? emit_joined(buf, cap, home, path + 1, path_size - 1) : emit(buf, cap, home, str::length(home));
    }

    return found;
}

#endif // !VX_OS_APPLE

expected<size_t, error_info> user_directory(user_folder folder, native_char* buf, size_t cap)
{
    const char* key = nullptr;  // in user-dirs.dirs
    const char* name = nullptr; // default, below the home directory

    switch (folder)
    {
        case user_folder::home:
        {
            break;
        }
        case user_folder::desktop:
        {
            key = "DESKTOP";
            name = "Desktop";
            break;
        }
        case user_folder::documents:
        {
            key = "DOCUMENTS";
            name = "Documents";
            break;
        }
        case user_folder::downloads:
        {
            key = "DOWNLOAD";
            name = "Downloads";
            break;
        }
        case user_folder::music:
        {
            key = "MUSIC";
            name = "Music";
            break;
        }
        case user_folder::pictures:
        {
            key = "PICTURES";
            name = "Pictures";
            break;
        }
        case user_folder::videos:
        {
            key = "VIDEOS";
#if defined(VX_OS_APPLE)
            name = "Movies";
#else
            name = "Videos";
#endif
            break;
        }
        default:
        {
            return fail_with(err::invalid_argument);
        }
    }

    char_buffer home;
    const success_info result = get_home_directory(home);
    if (!result)
    {
        return unexpected<error_info>{ error_info(result) };
    }

    if (!name)
    {
        return emit(buf, cap, home.data(), str::length(home.data()));
    }

#if !defined(VX_OS_APPLE)

    size_t length = 0;
    if (find_user_directory(home.data(), key, buf, cap, length))
    {
        return length;
    }

#else

    VX_UNUSED(key);

#endif

    return emit_joined(buf, cap, home.data(), name, str::length(name));
}

//=============================================================================
// space and copy
//=============================================================================

expected<space_info, error_info> space(const native_cstring p)
{
    struct statvfs s{};
    if (posix::retry_eintr([&]
            { return ::statvfs(p, &s); }) != 0)
    {
        return fail();
    }

    const uint64_t block = s.f_frsize != 0 ? s.f_frsize : s.f_bsize;

    space_info info{};
    info.capacity = static_cast<uint64_t>(s.f_blocks) * block;
    info.free = static_cast<uint64_t>(s.f_bfree) * block;
    info.available = static_cast<uint64_t>(s.f_bavail) * block;
    return info;
}

#if defined(VX_OS_LINUX)

// Errors that mean "not for these files", rather than that the copy went wrong
static bool is_unsupported_copy(int e)
{
    return e == EXDEV || e == EINVAL || e == ENOSYS || e == ENOTTY || e == ENOTSUP || e == EOPNOTSUPP || e == EPERM || e == EBADF;
}

// Has the kernel do the copy. Returns err::unsupported_operation if it can't, in which case
// nothing was copied yet.
static success_info copy_in_kernel(int from, int to)
{
    // shares the blocks, on file systems such as Btrfs and XFS
    #if defined(FICLONE)
    if (::ioctl(to, FICLONE, from) == 0)
    {
        return success_info{};
    }
    #endif

    constexpr size_t max_chunk = 0x7FFFF000; // the most that one call transfers
    bool started = false;

    #if defined(HAVE_COPY_FILE_RANGE)

    for (;;)
    {
        const ssize_t n = posix::retry_eintr([&]
            { return ::copy_file_range(from, nullptr, to, nullptr, max_chunk, 0); });

        if (n > 0)
        {
            started = true;
            continue;
        }

        if (n == 0)
        {
            // The end. But some kernels also report this for files such as the ones in
            // /proc, so if nothing was copied then sendfile has to confirm it.
            if (started)
            {
                return success_info{};
            }
            break;
        }

        if (started || !is_unsupported_copy(errno))
        {
            return fail();
        }
        break;
    }

    #endif

    for (;;)
    {
        const ssize_t n = posix::retry_eintr([&]
            { return ::sendfile(to, from, nullptr, max_chunk); });

        if (n > 0)
        {
            started = true;
            continue;
        }

        if (n == 0)
        {
            return success_info{};
        }

        const failure f = fail();
        if (!started && is_unsupported_copy(static_cast<int>(f.value.native())))
        {
            return success_info(err::unsupported_operation, f.value.native());
        }
        return f;
    }
}

#endif // VX_OS_LINUX

static success_info copy_contents(int from, int to)
{
#if defined(VX_OS_LINUX)
    const success_info result = copy_in_kernel(from, to);
    if (result != err::unsupported_operation)
    {
        return result;
    }
#endif

    uint8_t buffer[32768];

    for (;;)
    {
        const rw_result in = os::read(from, buffer, sizeof(buffer));
        const rw_result out = os::write(to, buffer, in.bytes);

        if (out.bytes != in.bytes)
        {
            return out.err;
        }
        if (in.err)
        {
            return in.err == err::eof ? success_info{} : success_info(in.err);
        }
    }
}

success_info copy_file(const native_cstring from, const native_cstring to, copy_options options)
{
    const scoped_handle source{ posix::retry_eintr([&]
        { return ::open(from, O_RDONLY | O_CLOEXEC); }) };
    if (!source.is_valid())
    {
        return fail();
    }

    struct stat s{};
    if (::fstat(source.get(), &s) != 0)
    {
        return fail();
    }
    if (!S_ISREG(s.st_mode))
    {
        return fail_with(S_ISDIR(s.st_mode) ? err::invalid_argument : err::unsupported_operation);
    }

    // O_EXCL first, to know if the file is ours to remove when the copy fails
    const mode_t mode = s.st_mode & 0777;
    bool created = true;
    scoped_handle target{ posix::retry_eintr([&]
        { return ::open(to, O_WRONLY | O_CREAT | O_EXCL | O_CLOEXEC, mode); }) };

    if (!target.is_valid() && errno == EEXIST && options == copy_options::overwrite_existing)
    {
        created = false;
        target = scoped_handle{ posix::retry_eintr([&]
            { return ::open(to, O_WRONLY | O_CREAT | O_CLOEXEC, mode); }) };
    }
    if (!target.is_valid())
    {
        return fail();
    }

    if (!created)
    {
        // Check before emptying the target, in case both are the same file
        struct stat t{};
        if (::fstat(target.get(), &t) != 0)
        {
            return fail();
        }
        if (s.st_dev == t.st_dev && s.st_ino == t.st_ino)
        {
            return fail_with(err::invalid_argument);
        }

        const success_info result = set_file_size(target.get(), 0);
        if (!result)
        {
            return result;
        }
    }

    success_info result = copy_contents(source.get(), target.get());

    // Undoes the umask. Not fatal: some file systems have no permissions, and an existing
    // target can belong to someone else.
    if (result)
    {
        (void)posix::retry_eintr([&]
            { return ::fchmod(target.get(), mode); });
    }

    // Some file systems only report a failed write here. Never retried: after EINTR the
    // descriptor is already closed on Linux.
    if (::close(target.release()) != 0 && errno != EINTR && result)
    {
        result = fail();
    }

    if (!result && created)
    {
        ::unlink(to);
    }

    return result;
}

} // namespace fs
} // namespace os
} // namespace vx
