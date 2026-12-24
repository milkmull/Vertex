#include "vertex/os/filesystem.hpp"
#include "vertex/core/memory.hpp"
#include "vertex/core/offsetof.hpp"
#include "vertex/core/string.hpp"
#include "vertex/os/error_code.hpp"
#include "vertex/os/io.hpp" // set_file_size

#include "vertex_impl/os/failure.hpp"
#include "vertex_impl/os/windows/time_helpers.hpp"
#include "vertex_impl/os/windows/windows.hpp"

#include <shlobj_core.h> // SHGetKnownFolderPath
#include <wchar.h>       // _wcsicmp
#include <winioctl.h>    // FSCTL_GET_REPARSE_POINT

// Not defined by older SDKs
#if !defined(SYMBOLIC_LINK_FLAG_ALLOW_UNPRIVILEGED_CREATE)
    #define SYMBOLIC_LINK_FLAG_ALLOW_UNPRIVILEGED_CREATE 0x2
#endif

namespace vx {
namespace os {
namespace fs {

using file_guard = handle_guard;

// Same leading layout as the symlink buffer, but without the Flags member
struct mount_point_reparse_buffer
{
    ULONG ReparseTag;
    USHORT ReparseDataLength;
    USHORT Reserved;
    USHORT SubstituteNameOffset;
    USHORT SubstituteNameLength;
    USHORT PrintNameOffset;
    USHORT PrintNameLength;
    WCHAR PathBuffer[1];
};

struct symlink_reparse_buffer
{
    ULONG ReparseTag;
    USHORT ReparseDataLength;
    USHORT Reserved;
    USHORT SubstituteNameOffset;
    USHORT SubstituteNameLength;
    USHORT PrintNameOffset;
    USHORT PrintNameLength;
    ULONG Flags;
    WCHAR PathBuffer[1];
};

// FILE_ID_INFO, declared here because it needs a Windows 8 SDK target
struct file_id_info
{
    ULONGLONG VolumeSerialNumber;
    BYTE FileId[16];
};

constexpr int k_file_id_info_class = 18; // FileIdInfo

// Stack storage with a heap fallback. Never throws; reserve() reports failure instead.
template <size_t StackCount>
class wide_buffer
{
public:

    wide_buffer() noexcept
        : m_data(m_stack)
        , m_capacity(StackCount)
    {}

    ~wide_buffer()
    {
        release();
    }

    wide_buffer(const wide_buffer&) = delete;
    wide_buffer& operator=(const wide_buffer&) = delete;

    // Ensures room for at least count characters. Existing contents are NOT preserved.
    bool reserve(size_t count) noexcept
    {
        if (count <= m_capacity)
        {
            return true;
        }

        if (count > mem::max_array_size<wchar_t>())
        {
            return false;
        }

        wchar_t* p = static_cast<wchar_t*>(mem::allocate(count * sizeof(wchar_t)));
        if (!p)
        {
            return false;
        }

        release();
        m_data = p;
        m_capacity = count;

        return true;
    }

    wchar_t* data() noexcept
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
            mem::deallocate_raw(m_data);
        }
    }

    wchar_t m_stack[StackCount];
    wchar_t* m_data;
    size_t m_capacity;
};

using path_buffer = wide_buffer<512>;

//=============================================================================
// Small helpers
//=============================================================================

// Opens an existing file or directory with full sharing. Follows symlinks unless
// FILE_FLAG_OPEN_REPARSE_POINT is passed in extra_flags.
static file_guard open_path(native_cstring p, DWORD access, DWORD extra_flags = 0)
{
    return file_guard{ ::CreateFileW(
        p,
        access,
        FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
        NULL,
        OPEN_EXISTING,
        FILE_FLAG_BACKUP_SEMANTICS | extra_flags,
        NULL) };
}

static bool is_sep(wchar_t c)
{
    return c == L'\\' || c == L'/';
}

static bool is_letter(wchar_t c)
{
    return (c >= L'a' && c <= L'z') || (c >= L'A' && c <= L'Z');
}

// Writes s[0..n) + NUL into buf if it fits. Always returns n.
static size_t emit(native_char* buf, size_t cap, const wchar_t* s, size_t n)
{
    if (n < cap)
    {
        mem::copy(buf, s, n * sizeof(wchar_t));
        buf[n] = L'\0';
    }
    return n;
}

static file_time time_from_large_integer(const LARGE_INTEGER& li)
{
    const uint64_t q = static_cast<uint64_t>(li.QuadPart);
    return windows::time_point_from_file_time(static_cast<DWORD>(q & 0xffffffffu), static_cast<DWORD>(q >> 32));
}

//=============================================================================
// Type / permission mapping
//=============================================================================

// Directory junctions / mount points are reported as symlinks everywhere (stat,
// directory iteration, read_symlink). As far as traversal is concerned they are
// links, and treating them as directories would let recursive iteration and
// remove_all walk through them (cycles, deleting outside the tree).
static bool is_link_tag(ULONG tag)
{
    return tag == IO_REPARSE_TAG_SYMLINK || tag == IO_REPARSE_TAG_MOUNT_POINT;
}

static bool has_exec_extension(const wchar_t* p)
{
    if (!p)
    {
        return false;
    }

    const wchar_t* dot = nullptr;
    for (const wchar_t* c = p; *c; ++c)
    {
        if (is_sep(*c))
        {
            dot = nullptr;
        }
        else if (*c == L'.')
        {
            dot = c;
        }
    }

    if (!dot)
    {
        return false;
    }

    return ::_wcsicmp(dot, L".exe") == 0 || ::_wcsicmp(dot, L".com") == 0 ||
        ::_wcsicmp(dot, L".bat") == 0 || ::_wcsicmp(dot, L".cmd") == 0;
}

static file_permissions permissions_from_attrs(DWORD attrs, bool exec)
{
    file_permissions perms = file_permissions::all_read;

    if (!(attrs & FILE_ATTRIBUTE_READONLY))
    {
        perms |= file_permissions::all_write;
    }

    if (exec || (attrs & FILE_ATTRIBUTE_DIRECTORY))
    {
        perms |= file_permissions::all_exec;
    }

    return perms;
}

static file_type type_from_find_data(const WIN32_FIND_DATAW& d)
{
    // dwReserved0 holds the reparse tag when FILE_ATTRIBUTE_REPARSE_POINT is set,
    // so no extra CreateFile per entry is needed
    if ((d.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT) && is_link_tag(d.dwReserved0))
    {
        return file_type::symlink;
    }

    if (d.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)
    {
        return file_type::directory;
    }

    return file_type::regular;
}

static bool is_dot_or_dotdot(const wchar_t* name)
{
    if (name[0] != L'.')
    {
        return false;
    }

    if (name[1] == L'\0')
    {
        return true;
    }

    return name[1] == L'.' && name[2] == L'\0';
}

//=============================================================================
// stat
//=============================================================================

static file_id file_id_from_handle(HANDLE h, const BY_HANDLE_FILE_INFORMATION& fi)
{
    file_id id{};

    // 128-bit ids (Windows 8+). A 64-bit index is not unique on ReFS.
    file_id_info info{};
    if (::GetFileInformationByHandleEx(h, static_cast<FILE_INFO_BY_HANDLE_CLASS>(k_file_id_info_class), &info, sizeof(info)))
    {
        id.device = info.VolumeSerialNumber;
        mem::copy(&id.index, info.FileId, sizeof(uint64_t));
        mem::copy(&id.index_high, info.FileId + sizeof(uint64_t), sizeof(uint64_t));
    }
    else
    {
        // older Windows, or a file system without 128-bit ids
        id.device = fi.dwVolumeSerialNumber;
        id.index = (static_cast<uint64_t>(fi.nFileIndexHigh) << 32) | fi.nFileIndexLow;
        id.index_high = 0;
    }

    return id;
}

// path may be nullptr (fstat), in which case executable-by-extension is skipped
static expected<file_stat, error_info> stat_from_handle(HANDLE h, const wchar_t* path)
{
    BY_HANDLE_FILE_INFORMATION fi{};
    if (!::GetFileInformationByHandle(h, &fi))
    {
        return fail();
    }

    FILE_BASIC_INFO bi{};
    if (!::GetFileInformationByHandleEx(h, FileBasicInfo, &bi, sizeof(bi)))
    {
        return fail();
    }

    bool is_link = false;
    if (fi.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT)
    {
        FILE_ATTRIBUTE_TAG_INFO tag{};
        if (::GetFileInformationByHandleEx(h, FileAttributeTagInfo, &tag, sizeof(tag)))
        {
            is_link = is_link_tag(tag.ReparseTag);
        }
    }

    file_stat st{};

    if (is_link)
    {
        st.type = file_type::symlink;
    }
    else if (fi.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)
    {
        st.type = file_type::directory;
    }
    else
    {
        st.type = file_type::regular;
    }

    st.permissions = permissions_from_attrs(fi.dwFileAttributes, has_exec_extension(path));
    st.size = (static_cast<uint64_t>(fi.nFileSizeHigh) << 32) | fi.nFileSizeLow;
    st.hard_links = fi.nNumberOfLinks;
    st.modified = time_from_large_integer(bi.LastWriteTime);
    st.accessed = time_from_large_integer(bi.LastAccessTime);
    st.changed = time_from_large_integer(bi.ChangeTime);
    st.id = file_id_from_handle(h, fi);

    return st;
}

//=============================================================================
// Read-only attribute handling (the only permission Windows really has)
//=============================================================================

static bool wants_read_only(file_permissions mode)
{
    return (mode & file_permissions::all_write) == file_permissions::none;
}

static success_info apply_read_only(HANDLE h, bool read_only)
{
    FILE_BASIC_INFO bi{};
    if (!::GetFileInformationByHandleEx(h, FileBasicInfo, &bi, sizeof(bi)))
    {
        return fail();
    }

    const DWORD attrs = bi.FileAttributes;
    DWORD wanted = read_only ? (attrs | FILE_ATTRIBUTE_READONLY) : (attrs & ~FILE_ATTRIBUTE_READONLY);

    if (wanted == attrs)
    {
        return success_info{};
    }

    if (wanted == 0)
    {
        // 0 means "leave unchanged"
        wanted = FILE_ATTRIBUTE_NORMAL;
    }

    // zeroed timestamps mean "leave unchanged"
    FILE_BASIC_INFO set{};
    set.FileAttributes = wanted;

    if (!::SetFileInformationByHandle(h, FileBasicInfo, &set, sizeof(set)))
    {
        return fail();
    }

    return success_info{};
}

//=============================================================================
// Removal
//=============================================================================

static success_info remove_path(native_cstring p, bool as_directory)
{
    const DWORD attrs = ::GetFileAttributesW(p); // does not follow symlinks
    if (attrs == INVALID_FILE_ATTRIBUTES)
    {
        return fail();
    }

    // DeleteFileW/RemoveDirectoryW refuse read-only entries, unlink/rmdir do not
    const bool read_only = (attrs & FILE_ATTRIBUTE_READONLY) != 0;
    if (read_only && !::SetFileAttributesW(p, attrs & ~FILE_ATTRIBUTE_READONLY))
    {
        return fail();
    }

    // unlink semantics: a directory symlink/junction is removed with RemoveDirectoryW
    const bool is_dir_link = (attrs & FILE_ATTRIBUTE_DIRECTORY) && (attrs & FILE_ATTRIBUTE_REPARSE_POINT);
    const bool use_rmdir = as_directory || is_dir_link;

    if (!(use_rmdir ? ::RemoveDirectoryW(p) : ::DeleteFileW(p)))
    {
        // snapshot the error before the restore call below changes the last error
        const failure f = fail();
        if (read_only)
        {
            ::SetFileAttributesW(p, attrs);
        }

        return f;
    }

    return success_info{};
}

//=============================================================================
// Symlink target normalization
//=============================================================================

// https://github.com/microsoft/STL/blob/fc15609a0f2ae2a134c34e7c9a13977994f37367/stl/inc/filesystem#L3117
static size_t find_root_name_end(const wchar_t* s, size_t n)
{
    if (n >= 2 && is_letter(s[0]) && s[1] == L':')
    {
        return 2;
    }

    if (n >= 4 && is_sep(s[0]) && is_sep(s[1]) && (s[2] == L'?' || s[2] == L'.') && is_sep(s[3]))
    {
        return 3; // "\\?" / "\\."
    }

    if (n >= 3 && is_sep(s[0]) && is_sep(s[1]) && !is_sep(s[2]))
    {
        size_t i = 2; // "\\server"
        while (i < n && !is_sep(s[i]))
        {
            ++i;
        }
        return i;
    }

    return 0;
}

// Writes the normalized, NUL-terminated target into out. Returns false on allocation failure.
// Separators in the root-name become '\', and every other run collapses into a single '\':
// a/\/b -> a\b      //server/a////b -> \\server\a\b
// (the result is never longer than the input)
static bool normalize_symlink_target(const wchar_t* text, path_buffer& out) noexcept
{
    const size_t size = str::length(text);
    const size_t root_name_end = find_root_name_end(text, size);

    if (!out.reserve(size + 1))
    {
        return false;
    }

    wchar_t* dst = out.data();
    size_t n = 0;

    bool last_was_sep = false;
    for (size_t i = 0; i < size; ++i)
    {
        if (is_sep(text[i]))
        {
            if (i < root_name_end || !last_was_sep)
            {
                dst[n++] = L'\\';
            }
            last_was_sep = true;
        }
        else
        {
            dst[n++] = text[i];
            last_was_sep = false;
        }
    }

    dst[n] = L'\0';
    return true;
}

//=============================================================================
// metadata
//=============================================================================

expected<file_stat, error_info> stat(const native_cstring p)
{
    file_guard h = open_path(p, FILE_READ_ATTRIBUTES);
    if (!h.is_valid())
    {
        return fail();
    }

    return stat_from_handle(h.get(), p);
}

expected<file_stat, error_info> lstat(const native_cstring p)
{
    file_guard h = open_path(p, FILE_READ_ATTRIBUTES, FILE_FLAG_OPEN_REPARSE_POINT);
    if (!h.is_valid())
    {
        return fail();
    }

    return stat_from_handle(h.get(), p);
}

expected<file_stat, error_info> fstat(native_handle handle)
{
    const HANDLE h = handle;

    // GetFileType returns FILE_TYPE_UNKNOWN both for "unknown" and for failure
    clear_last_error();
    const DWORD kind = ::GetFileType(h);

    file_stat st{};
    switch (kind)
    {
        case FILE_TYPE_DISK:
        {
            return stat_from_handle(h, nullptr);
        }
        case FILE_TYPE_CHAR:
        {
            st.type = file_type::character;
            return st;
        }
        case FILE_TYPE_PIPE:
        {
            st.type = file_type::fifo;
            return st;
        }
        default:
        {
            if (get_last_error() != no_error())
            {
                return fail();
            }

            st.type = file_type::unknown;
            return st;
        }
    }
}

success_info set_permissions(const native_cstring p, file_permissions mode, bool follow_symlinks)
{
    const bool read_only = wants_read_only(mode);

    if (follow_symlinks)
    {
        file_guard h = open_path(p, FILE_READ_ATTRIBUTES | FILE_WRITE_ATTRIBUTES);
        if (!h.is_valid())
        {
            return fail();
        }

        return apply_read_only(h.get(), read_only);
    }

    // SetFileAttributesW operates on the link itself
    const DWORD attrs = ::GetFileAttributesW(p);
    if (attrs == INVALID_FILE_ATTRIBUTES)
    {
        return fail();
    }

    DWORD wanted = read_only ? (attrs | FILE_ATTRIBUTE_READONLY) : (attrs & ~FILE_ATTRIBUTE_READONLY);
    if (wanted == attrs)
    {
        return success_info{};
    }

    if (wanted == 0)
    {
        wanted = FILE_ATTRIBUTE_NORMAL;
    }

    if (!::SetFileAttributesW(p, wanted))
    {
        return fail();
    }

    return success_info{};
}

success_info set_permissions(native_handle h, file_permissions mode)
{
    return apply_read_only(h, wants_read_only(mode));
}

success_info set_modified_time(const native_cstring p, file_time t)
{
    file_guard h = open_path(p, FILE_WRITE_ATTRIBUTES);
    if (!h.is_valid())
    {
        return fail();
    }

    return set_modified_time(h.get(), t);
}

success_info set_modified_time(native_handle h, file_time t)
{
    FILETIME ft{};
    windows::time_point_to_file_time(t, ft.dwLowDateTime, ft.dwHighDateTime);

    if (!::SetFileTime(h, NULL, NULL, &ft))
    {
        return fail();
    }

    return success_info{};
}

expected<uint64_t, error_info> file_size(const native_cstring p)
{
    file_guard h = open_path(p, FILE_READ_ATTRIBUTES); // follows symlinks
    if (!h.is_valid())
    {
        return fail();
    }

    FILE_STANDARD_INFO info{};
    if (!::GetFileInformationByHandleEx(h.get(), FileStandardInfo, &info, sizeof(info)))
    {
        return fail();
    }

    if (info.Directory)
    {
        return fail_with(err::invalid_argument);
    }

    return static_cast<uint64_t>(info.EndOfFile.QuadPart);
}

success_info resize_file(const native_cstring p, uint64_t size)
{
    file_guard h = open_path(p, FILE_WRITE_DATA);
    if (!h.is_valid())
    {
        return fail();
    }

    return set_file_size(h.get(), size);
}

//=============================================================================
// files and directories
//=============================================================================

// For exists(): "not found" is an answer, a locked file still exists, and
// anything else means we could not find out.
static expected<bool, error_info> exists_from_error(native_error n)
{
    if (static_cast<DWORD>(n) == ERROR_SHARING_VIOLATION)
    {
        // e.g. pagefile.sys: the file is there, we just may not query it
        return true;
    }

    if (to_error_code(n) == err::resource_not_found)
    {
        return false;
    }

    return fail_native(n);
}

expected<bool, error_info> exists(const native_cstring p)
{
    const DWORD attrs = ::GetFileAttributesW(p); // does not follow symlinks
    if (attrs == INVALID_FILE_ATTRIBUTES)
    {
        return exists_from_error(get_last_error());
    }

    if (attrs & FILE_ATTRIBUTE_REPARSE_POINT)
    {
        // follow the link so a dangling symlink does not "exist" (stat semantics)
        file_guard h = open_path(p, FILE_READ_ATTRIBUTES);
        if (!h.is_valid())
        {
            return exists_from_error(get_last_error());
        }
    }

    return true;
}

success_info create_directory(const native_cstring p, file_permissions /*mode*/)
{
    // Windows has no mode bits here. An existing directory is reported as an error
    // (like mkdir/EEXIST) so the front end can tell "created" from "already there".
    //
    // Note: each path component must still be <= 255 chars, even with the \\?\ prefix.
    if (!::CreateDirectoryW(p, NULL))
    {
        return fail();
    }

    return success_info{};
}

success_info remove_file(const native_cstring p)
{
    return remove_path(p, false);
}

success_info remove_directory(const native_cstring p)
{
    return remove_path(p, true);
}

success_info rename(const native_cstring from, const native_cstring to)
{
    // No MOVEFILE_COPY_ALLOWED: rename() must not silently degrade into copy+delete across volumes
    if (!::MoveFileExW(from, to, MOVEFILE_REPLACE_EXISTING))
    {
        return fail();
    }

    return success_info{};
}

//=============================================================================
// directory iteration
//=============================================================================

// Opaque in the header (struct directory; using directory_handle = directory*;)
struct directory
{
    HANDLE find;
    WIN32_FIND_DATAW data;
    bool pending; // data holds an entry (from FindFirstFileEx) that was not returned yet
    bool done;
};

expected<directory_handle, error_info> open_directory(const native_cstring p)
{
    const size_t len = str::length(p);
    if (len == 0)
    {
        return fail_with(err::resource_not_found);
    }

    // build "<p>\*" (stack for typical paths, heap for long ones)
    const bool needs_sep = !is_sep(p[len - 1]);

    path_buffer pattern;
    if (!pattern.reserve(len + (needs_sep ? 1 : 0) + 2)) // sep + '*' + NUL
    {
        return fail_with(err::out_of_memory);
    }

    wchar_t* w = pattern.data();
    mem::copy(w, p, len * sizeof(wchar_t));
    size_t n = len;
    if (needs_sep)
    {
        w[n++] = L'\\';
    }
    w[n++] = L'*';
    w[n] = L'\0';

    // the one allocation per opened directory: FindFirstFileEx needs a stable WIN32_FIND_DATAW
    directory* d = static_cast<directory*>(mem::allocate(sizeof(directory)));
    if (!d)
    {
        return fail_with(err::out_of_memory);
    }

    mem::set(d, 0, sizeof(directory));

    d->find = ::FindFirstFileExW(
        pattern.data(),
        FindExInfoBasic, // skip short names
        &d->data,
        FindExSearchNameMatch,
        nullptr,
        FIND_FIRST_EX_LARGE_FETCH);

    if (d->find == INVALID_HANDLE_VALUE)
    {
        if (::GetLastError() == ERROR_FILE_NOT_FOUND)
        {
            // directory exists but has no entries (volume roots have no "." / "..")
            d->done = true;
        }
        else
        {
            const failure f = fail();
            mem::deallocate_raw(d);
            return f;
        }
    }
    else
    {
        d->pending = true;
    }

    return d;
}

expected<bool, error_info> read_directory(directory_handle d, directory_entry& entry)
{
    for (;;)
    {
        if (d->done)
        {
            return false;
        }

        if (d->pending)
        {
            d->pending = false;
        }
        else if (!::FindNextFileW(d->find, &d->data))
        {
            d->done = true;

            if (::GetLastError() == ERROR_NO_MORE_FILES)
            {
                return false;
            }

            return fail();
        }

        if (is_dot_or_dotdot(d->data.cFileName))
        {
            continue;
        }

        entry.name = d->data.cFileName; // valid until the next read_directory / close_directory
        entry.type = type_from_find_data(d->data);
        return true;
    }
}

success_info close_directory(directory_handle d)
{
    if (!d)
    {
        return success_info{};
    }

    if (d->find != INVALID_HANDLE_VALUE && !::FindClose(d->find))
    {
        const failure f = fail();
        mem::deallocate_raw(d);
        return f;
    }

    mem::deallocate_raw(d);
    return success_info{};
}

//=============================================================================
// links
//=============================================================================

success_info create_symlink(const native_cstring target, const native_cstring link, bool target_is_directory)
{
    path_buffer normalized;
    if (!normalize_symlink_target(target, normalized))
    {
        return fail_with(err::out_of_memory);
    }

    const DWORD flags = target_is_directory ? SYMBOLIC_LINK_FLAG_DIRECTORY : 0;

    // https://github.com/microsoft/STL/blob/main/stl/src/filesystem.cpp#L26
    // Try without the admin / developer-mode requirement first; older builds reject the flag
    if (!::CreateSymbolicLinkW(link, normalized.data(), flags | SYMBOLIC_LINK_FLAG_ALLOW_UNPRIVILEGED_CREATE))
    {
        if (::GetLastError() != ERROR_INVALID_PARAMETER ||
            !::CreateSymbolicLinkW(link, normalized.data(), flags))
        {
            return fail();
        }
    }

    return success_info{};
}

success_info create_hard_link(const native_cstring target, const native_cstring link)
{
    if (!::CreateHardLinkW(link, target, NULL))
    {
        return fail();
    }

    return success_info{};
}

// https://github.com/microsoft/STL/blob/90820002693fe6eaaec2e55884472c654186207e/stl/src/filesystem.cpp#L542
expected<size_t, error_info> read_symlink(const native_cstring p, native_char* buf, size_t cap)
{
    file_guard h = open_path(p, 0, FILE_FLAG_OPEN_REPARSE_POINT);
    if (!h.is_valid())
    {
        return fail();
    }

    alignas(8) BYTE raw[MAXIMUM_REPARSE_DATA_BUFFER_SIZE];
    DWORD bytes = 0;

    if (!::DeviceIoControl(h.get(), FSCTL_GET_REPARSE_POINT, NULL, 0, raw, sizeof(raw), &bytes, NULL))
    {
        return fail();
    }

    // Symlinks and mount points share the leading fields. Only where the
    // names start differs.
    const size_t min_header = VX_OFFSETOF(mount_point_reparse_buffer, PathBuffer);
    if (bytes < min_header)
    {
        return fail_with(err::invalid_data);
    }

    const auto* rb = reinterpret_cast<const symlink_reparse_buffer*>(raw);

    size_t header = 0;
    if (rb->ReparseTag == IO_REPARSE_TAG_SYMLINK)
    {
        header = VX_OFFSETOF(symlink_reparse_buffer, PathBuffer);
    }
    else if (rb->ReparseTag == IO_REPARSE_TAG_MOUNT_POINT)
    {
        header = min_header;
    }
    else
    {
        return fail_with(err::invalid_argument); // not a link
    }

    USHORT offset = rb->PrintNameOffset;
    USHORT length = rb->PrintNameLength;
    bool substitute = false;

    if (length == 0)
    {
        offset = rb->SubstituteNameOffset;
        length = rb->SubstituteNameLength;
        substitute = true;
    }

    if (bytes < header || static_cast<size_t>(offset) + length > bytes - header)
    {
        return fail_with(err::invalid_data);
    }

    const wchar_t* s = reinterpret_cast<const wchar_t*>(raw + header + offset);
    size_t n = length / sizeof(wchar_t);

    // substitute names of absolute links carry the NT prefix "\??\"
    if (substitute && n >= 4 && s[0] == L'\\' && s[1] == L'?' && s[2] == L'?' && s[3] == L'\\')
    {
        s += 4;
        n -= 4;
    }

    return emit(buf, cap, s, n);
}

//=============================================================================
// path resolution
//=============================================================================

// https://github.com/boostorg/filesystem/blob/30b312e5c0335831af61ad16802e888f5fb344ea/src/operations.cpp#L2686
expected<size_t, error_info> canonical(const native_cstring p, native_char* buf, size_t cap)
{
    file_guard h = open_path(p, FILE_READ_ATTRIBUTES);
    if (!h.is_valid())
    {
        return fail();
    }

    // The final length depends on which prefix gets stripped, so resolve into a
    // scratch buffer first and then emit into the caller's buffer.
    DWORD flags = FILE_NAME_NORMALIZED;

    path_buffer scratch;
    wchar_t* data = scratch.data();
    DWORD capacity = static_cast<DWORD>(scratch.capacity());

    DWORD size = ::GetFinalPathNameByHandleW(h.get(), data, capacity, flags);

    if (size == 0 && !(flags & VOLUME_NAME_NT) && ::GetLastError() == ERROR_PATH_NOT_FOUND)
    {
        // drive letter does not exist, obtain an NT path
        flags |= VOLUME_NAME_NT;
        size = ::GetFinalPathNameByHandleW(h.get(), data, capacity, flags);
    }

    if (size == 0)
    {
        return fail();
    }

    if (size >= capacity) // too small: size is the required count including NUL
    {
        if (!scratch.reserve(size))
        {
            return fail_with(err::out_of_memory);
        }

        data = scratch.data();
        capacity = size;
        size = ::GetFinalPathNameByHandleW(h.get(), data, capacity, flags);

        if (size == 0)
        {
            return fail();
        }

        if (size >= capacity) // path changed underneath us
        {
            return fail_with(err::size_error);
        }
    }

    // size is now the length excluding NUL
    if (flags & VOLUME_NAME_NT)
    {
        // result is in the NT namespace, so apply the DOS to NT namespace prefix
        static const wchar_t prefix[] = L"\\\\?\\GLOBALROOT";
        constexpr size_t plen = (sizeof(prefix) / sizeof(prefix[0])) - 1;
        const size_t total = plen + size;

        if (total < cap)
        {
            mem::copy(buf, prefix, plen * sizeof(wchar_t));
            mem::copy(buf + plen, data, size * sizeof(wchar_t));
            buf[total] = L'\0';
        }

        return total;
    }

    // If the input path did not contain a long path prefix, convert
    // "\\?\X:" to "X:" and "\\?\UNC\" to "\\". Otherwise preserve the prefix.
    // (the && chain stops at the NUL terminator, so short inputs are safe)
    const bool input_has_prefix = is_sep(p[0]) && is_sep(p[1]) && p[2] == L'?' && is_sep(p[3]);

    wchar_t* d = data;
    size_t n = size;

    if (!input_has_prefix && n > 6 && is_sep(d[0]) && is_sep(d[1]) && d[2] == L'?' && is_sep(d[3]))
    {
        if (is_letter(d[4]) && d[5] == L':')
        {
            // "\\?\X:"
            d += 4;
            n -= 4;
        }
        else if (n >= 8 &&
            (d[4] == L'U' || d[4] == L'u') &&
            (d[5] == L'N' || d[5] == L'n') &&
            (d[6] == L'C' || d[6] == L'c') &&
            is_sep(d[7]))
        {
            // "\\?\UNC\*": trim "\\?\UN" and turn the C into '\' to end up with "\\"
            d += 6;
            n -= 6;
            d[0] = L'\\';
        }
    }

    return emit(buf, cap, d, n);
}

expected<size_t, error_info> absolute(const native_cstring p, native_char* buf, size_t cap)
{
    // Unlike a plain "cwd + p" join this also handles drive-relative ("C:foo") and
    // root-relative ("\foo") paths, and normalizes "." / ".." segments.
    // GetFullPathNameW returns the length excluding NUL, or the required size including
    // NUL if the buffer is too small, or 0 on failure.
    const DWORD n = ::GetFullPathNameW(p, static_cast<DWORD>(cap), buf, nullptr);
    if (n == 0)
    {
        return fail();
    }

    return (n >= cap) ? static_cast<size_t>(n - 1) : static_cast<size_t>(n);
}

expected<size_t, error_info> current_directory(native_char* buf, size_t cap)
{
    // Same return convention as GetFullPathNameW above
    const DWORD n = ::GetCurrentDirectoryW(static_cast<DWORD>(cap), buf);
    if (n == 0)
    {
        return fail();
    }

    return (n >= cap) ? static_cast<size_t>(n - 1) : static_cast<size_t>(n);
}

success_info set_current_directory(const native_cstring p)
{
    if (!::SetCurrentDirectoryW(p))
    {
        return fail();
    }

    return success_info{};
}

expected<size_t, error_info> temp_directory(native_char* buf, size_t cap)
{
    // GetTempPathW checks TMP, TEMP, USERPROFILE, then the Windows directory.
    // Its result never exceeds MAX_PATH + 1 characters.
    wchar_t tmp[MAX_PATH + 2];
    DWORD n = ::GetTempPathW(static_cast<DWORD>(sizeof(tmp) / sizeof(tmp[0])), tmp);
    if (n == 0)
    {
        return fail();
    }

    if (n >= sizeof(tmp) / sizeof(tmp[0]))
    {
        return fail_with(err::size_error);
    }

    // drop the trailing separator for consistency with POSIX, except for a root like "C:\"
    if (n > 3 && is_sep(tmp[n - 1]))
    {
        --n;
    }

    return emit(buf, cap, tmp, n);
}

expected<size_t, error_info> user_directory(user_folder folder, native_char* buf, size_t cap)
{
    const KNOWNFOLDERID* id = nullptr;

    switch (folder)
    {
        case user_folder::home:
        {
            id = &FOLDERID_Profile;
            break;
        }
        case user_folder::desktop:
        {
            id = &FOLDERID_Desktop;
            break;
        }
        case user_folder::documents:
        {
            id = &FOLDERID_Documents;
            break;
        }
        case user_folder::downloads:
        {
            id = &FOLDERID_Downloads;
            break;
        }
        case user_folder::music:
        {
            id = &FOLDERID_Music;
            break;
        }
        case user_folder::pictures:
        {
            id = &FOLDERID_Pictures;
            break;
        }
        case user_folder::videos:
        {
            id = &FOLDERID_Videos;
            break;
        }
    }

    if (!id)
    {
        return fail_with(err::invalid_argument);
    }

    PWSTR path = nullptr;
    const HRESULT hr = ::SHGetKnownFolderPath(*id, KF_FLAG_DEFAULT, nullptr, &path);

    if (FAILED(hr))
    {
        ::CoTaskMemFree(path); // may be set even on failure
        return fail_native(static_cast<native_error>(windows::win32_from_hresult(hr)));
    }

    const size_t length = emit(buf, cap, path, str::length(path));
    ::CoTaskMemFree(path);

    return length;
}

//=============================================================================
// space and copy
//=============================================================================

expected<space_info, error_info> space(const native_cstring p)
{
    ULARGE_INTEGER available{};
    ULARGE_INTEGER capacity{};
    ULARGE_INTEGER free_bytes{};

    if (!::GetDiskFreeSpaceExW(p, &available, &capacity, &free_bytes))
    {
        return fail();
    }

    space_info info{};
    info.capacity = capacity.QuadPart;
    info.free = free_bytes.QuadPart;
    info.available = available.QuadPart;
    return info;
}

success_info copy_file_native(const native_cstring from, const native_cstring to, copy_options options)
{
    // none behaves like std::filesystem::copy_options::none: an existing target is an error
    const DWORD flags = (options == copy_options::overwrite_existing) ? 0 : COPY_FILE_FAIL_IF_EXISTS;

    if (!::CopyFileExW(from, to, NULL, NULL, NULL, flags))
    {
        return fail();
    }

    return success_info{};
}

} // namespace fs
} // namespace os
} // namespace vx
