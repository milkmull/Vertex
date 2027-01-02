#pragma once

#include <iterator>

#include "vertex/base/error/assert.hpp"
#include "vertex/base/error/expected.hpp"
#include "vertex/base/error/return_macros.hpp"
#include "vertex/base/requires.hpp"
#include "vertex/base/types.hpp"
#include "vertex/base/utility.hpp"
#include "vertex/os/filesystem.hpp"
#include "vertex/std/container/vector.hpp"
#include "vertex/std/filesystem/file_status.hpp"
#include "vertex/std/path/path.hpp"
#include "vertex/std/string/string_arg.hpp"

// The files in a directory, in no order and without "." and "..":
//
//     for (const auto& entry : fs::directory_iterator("folder"))
//     {
//         if (!entry)
//         {
//             // entry.error() says what failed, such as that there is no such directory
//             continue;
//         }
//         use(entry.value().path());
//     }
//
// value() is fatal if there was an error, so it can't be missed. After an error a directory_iterator is
// at the end. A recursive_directory_iterator goes on with what is left: the error is about the entry
// before it if that is a directory that can't be opened.
//
// Unlike in the standard library they can only be moved, not copied. An entry is only valid until the
// iterator goes on, because its path is a view of one that the iterator owns and changes each time. Make
// a path from it to keep it.

namespace vx {
namespace fs {

namespace detail {

class directory_iterator_base;

} // namespace detail

//=============================================================================
// directory_entry
//=============================================================================

class directory_entry
{
public:

    // The path of the directory and then the name, which is path().filename()
    cpath_view path() const noexcept
    {
        return m_path;
    }

    // These don't ask the system, and don't follow symlinks. For that use the functions in
    // file_status.hpp with the path.

    file_type type() const noexcept
    {
        return m_type;
    }

    bool is_regular_file() const noexcept
    {
        return m_type == file_type::regular;
    }

    bool is_directory() const noexcept
    {
        return m_type == file_type::directory;
    }

    bool is_symlink() const noexcept
    {
        return m_type == file_type::symlink;
    }

    bool is_other() const noexcept
    {
        return !is_regular_file() && !is_directory() && !is_symlink();
    }

private:

    friend detail::directory_iterator_base;

    directory_entry(cpath_view p, file_type t) noexcept
        : m_path(p), m_type(t)
    {}

    cpath_view m_path;
    file_type m_type;
};

//=============================================================================
// helpers
//=============================================================================

namespace detail {

// Owns an open directory. Move-only.
class directory
{
public:

    directory() noexcept = default;

    ~directory()
    {
        close();
    }

    directory(directory&& o) noexcept
        : has_entry(o.has_entry), m_data(vx::exchange(o.m_data, os::fs::directory_data{}))
    {}

    directory& operator=(directory&& o) noexcept
    {
        if (this != &o)
        {
            close();
            has_entry = o.has_entry;
            m_data = vx::exchange(o.m_data, os::fs::directory_data{});
        }
        return *this;
    }

    os::success_info open(os::native_cstring p)
    {
        return os::fs::open_directory(m_data, p);
    }

    expected<bool, os::error_info> read(os::fs::directory_entry& entry)
    {
        return os::fs::read_directory(m_data, entry);
    }

    void close() noexcept
    {
        if (os::fs::is_directory_open(m_data))
        {
            (void)os::fs::close_directory(m_data);
        }
    }

    bool has_entry = false; // the path ends with the name of an entry, and not with the directory

private:

    os::fs::directory_data m_data;
};

// What both iterators have: the current entry or error, and the end
class directory_iterator_base
{
public:

    using iterator_category = std::input_iterator_tag;
    using value_type = expected<directory_entry, os::error_info>;
    using difference_type = ptrdiff_t;
    using pointer = const value_type*;
    using reference = const value_type&;

    reference operator*() const noexcept
    {
        VX_ASSERT(!m_is_end);
        return m_current;
    }

    pointer operator->() const noexcept
    {
        VX_ASSERT(!m_is_end);
        return &m_current;
    }

    // Only to compare with the end, which is a default constructed iterator
    friend bool operator==(const directory_iterator_base& lhs, const directory_iterator_base& rhs) noexcept
    {
        return &lhs == &rhs || (lhs.m_is_end && rhs.m_is_end);
    }

    friend bool operator!=(const directory_iterator_base& lhs, const directory_iterator_base& rhs) noexcept
    {
        return !(lhs == rhs);
    }

protected:

    directory_iterator_base() noexcept = default;
    ~directory_iterator_base() = default;

    directory_iterator_base(directory_iterator_base&& o) noexcept
        : m_current(vx::move(o.m_current)), m_path(vx::move(o.m_path)), m_is_end(vx::exchange(o.m_is_end, true))
    {}

    directory_iterator_base& operator=(directory_iterator_base&& o) noexcept
    {
        if (this != &o)
        {
            m_current = vx::move(o.m_current);
            m_path = vx::move(o.m_path);
            m_is_end = vx::exchange(o.m_is_end, true);
        }
        return *this;
    }

    // Opens p and makes it the path. If it fails, that is the current error.
    template <typename S>
    bool start(const S& p, directory& d)
    {
        m_is_end = false;

        // also room for the names, so that most directories need no other allocation
        os::success_info ok = set_path(p);
        if (ok)
        {
            ok = m_path.reserve(m_path.size() + 256);
        }
        if (ok)
        {
            ok = d.open(m_path.c_str());
        }
        if (!ok)
        {
            set_error(ok);
        }
        return static_cast<bool>(ok);
    }

    void set_error(os::error_info e) noexcept
    {
        m_current = make_unexpected(e);
    }

    void set_entry(directory& d, const os::fs::directory_entry& entry)
    {
        const success ok = d.has_entry ? m_path.replace_filename(entry.name) : m_path.append(entry.name);
        if (!ok)
        {
            set_error(ok);
            return;
        }
        d.has_entry = true;
        m_current = directory_entry(m_path, entry.type);
    }

    void set_end() noexcept
    {
        m_is_end = true;
    }

    value_type m_current = make_unexpected(os::error_info{});
    path m_path; // of the current entry. Moving it does not move the characters, so the view stays valid.
    bool m_is_end = true;

private:

    template <typename S>
    os::success_info set_path(const S& p)
    {
        const native_cstring_arg<S> arg(p);
        VX_RET_ERR_IF(!arg, arg.get_error());
        return m_path.assign(arg.c_str());
    }
};

// For a range-based for loop, which would copy the iterator
template <typename Iterator>
class directory_range_iterator
{
public:

    explicit directory_range_iterator(Iterator* it) noexcept
        : m_it(it)
    {}

    typename Iterator::reference operator*() const noexcept
    {
        return **m_it;
    }

    directory_range_iterator& operator++()
    {
        ++*m_it;
        return *this;
    }

    friend bool operator!=(const directory_range_iterator& lhs, const directory_range_iterator& rhs) noexcept
    {
        return rhs.m_it ? lhs.m_it != rhs.m_it : *lhs.m_it != Iterator();
    }

private:

    Iterator* m_it; // null for the end
};

} // namespace detail

//=============================================================================
// directory_iterator
//=============================================================================

class directory_iterator : public detail::directory_iterator_base
{
public:

    // the end
    directory_iterator() noexcept = default;

    template <typename S, VX_REQUIRES(traits::is_cstring_arg<S, os::native_char>::value)>
    explicit directory_iterator(const S& p)
    {
        if (start(p, m_directory))
        {
            next();
        }
    }

    directory_iterator& operator++()
    {
        VX_ASSERT(!m_is_end);
        if (m_current)
        {
            next();
        }
        else
        {
            set_end();
        }
        return *this;
    }

    detail::directory_range_iterator<directory_iterator> begin() noexcept
    {
        return detail::directory_range_iterator<directory_iterator>(this);
    }

    detail::directory_range_iterator<directory_iterator> end() noexcept
    {
        return detail::directory_range_iterator<directory_iterator>(nullptr);
    }

private:

    void next()
    {
        os::fs::directory_entry entry;
        const auto found = m_directory.read(entry);
        if (!found)
        {
            set_error(found.error());
        }
        else if (found.value())
        {
            set_entry(m_directory, entry);
        }
        else
        {
            m_directory.close();
            set_end();
        }
    }

    detail::directory m_directory;
};

//=============================================================================
// recursive_directory_iterator
//=============================================================================

enum class directory_options
{
    none,
    follow_directory_symlink // never ends if one leads to a directory that it is in
};

// Also the files in the directories in it. A directory comes before what is in it.
class recursive_directory_iterator : public detail::directory_iterator_base
{
public:

    // the end
    recursive_directory_iterator() noexcept = default;

    template <typename S, VX_REQUIRES(traits::is_cstring_arg<S, os::native_char>::value)>
    explicit recursive_directory_iterator(const S& p, directory_options options = directory_options::none)
        : m_options(options)
    {
        detail::directory d;
        if (start(p, d) && push(d))
        {
            next();
        }
    }

    recursive_directory_iterator& operator++()
    {
        VX_ASSERT(!m_is_end);

        const bool enter = m_recursion_pending && is_directory();
        m_recursion_pending = true;

        if (enter)
        {
            detail::directory d;
            const os::success_info ok = d.open(m_path.c_str());
            if (!ok)
            {
                set_error(ok);
                return *this;
            }
            if (!push(d))
            {
                return *this;
            }
        }

        next();
        return *this;
    }

    detail::directory_range_iterator<recursive_directory_iterator> begin() noexcept
    {
        return detail::directory_range_iterator<recursive_directory_iterator>(this);
    }

    detail::directory_range_iterator<recursive_directory_iterator> end() noexcept
    {
        return detail::directory_range_iterator<recursive_directory_iterator>(nullptr);
    }

    // How many directories the entry is in, below the first
    size_t depth() const noexcept
    {
        VX_ASSERT(!m_is_end);
        return m_directories.empty() ? 0 : m_directories.size() - 1;
    }

    // False after disable_recursion_pending, until the next entry
    bool recursion_pending() const noexcept
    {
        VX_ASSERT(!m_is_end);
        return m_recursion_pending;
    }

    // Skips what is in the current entry
    void disable_recursion_pending() noexcept
    {
        VX_ASSERT(!m_is_end);
        m_recursion_pending = false;
    }

    // Skips the rest of the directory that the current entry is in
    void pop()
    {
        VX_ASSERT(!m_is_end);
        m_recursion_pending = true;
        if (!m_directories.empty())
        {
            leave();
        }
        next();
    }

private:

    bool is_directory() const
    {
        if (!m_current)
        {
            return false;
        }

        const directory_entry& entry = m_current.value();
        if (entry.is_symlink() && m_options == directory_options::follow_directory_symlink)
        {
            const auto result = fs::is_directory(entry.path());
            return result && result.value();
        }
        return entry.is_directory();
    }

    bool push(detail::directory& d)
    {
        const auto ok = m_directories.push_back(vx::move(d));
        if (!ok)
        {
            set_error(ok.error());
        }
        return ok.has_value();
    }

    void leave() noexcept
    {
        if (m_directories.back().has_entry)
        {
            m_path.pop_back();
        }
        m_directories.pop_back();
    }

    void next()
    {
        while (!m_directories.empty())
        {
            os::fs::directory_entry entry;
            const auto found = m_directories.back().read(entry);
            if (!found)
            {
                set_error(found.error());
                leave();
                return;
            }
            if (found.value())
            {
                set_entry(m_directories.back(), entry);
                return;
            }
            leave();
        }
        set_end();
    }

    basic_vector<detail::directory, mem::default_allocator<detail::directory>> m_directories;
    directory_options m_options = directory_options::none;
    bool m_recursion_pending = true;
};

} // namespace fs
} // namespace vx
