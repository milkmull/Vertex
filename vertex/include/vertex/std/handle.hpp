#pragma once

#include "vertex/base/utility.hpp"
#include "vertex/os/handle.hpp"

namespace vx {

// Owns a file/pipe/event handle and closes it on destruction. Move-only.
//
// Test with is_valid(). Don't compare get() against nullptr or os::invalid_handle():
// an empty handle may hold either on Windows.
//
// A handle can be built from, and assigned, a raw handle. Both take ownership, and
// assignment closes the old handle first. Only do that with handles you own.
// On POSIX the handle is an int, so `h = 0` adopts (and later closes) stdin.
//
// Closing is automatic in the destructor and in move/raw assignment. reset() and
// acquire() are the exceptions: they overwrite the handle and never close, so
// they are only safe on an empty one (right after construction, or after
// close() or release()). Anywhere else it is up to the caller.
//
// Don't wrap handles you don't own, such as the ones from get_stream_handle().
class handle
{
public:

    // holds nothing
    handle() noexcept = default;

    // takes ownership of h
    handle(os::native_handle h) noexcept
        : m_handle(h)
    {}

    ~handle()
    {
        close();
    }

    handle(const handle&) = delete;
    handle& operator=(const handle&) = delete;

    handle(handle&& o) noexcept
        : m_handle(o.release())
    {}

    handle& operator=(handle&& o) noexcept
    {
        if (this != &o)
        {
            close();
            acquire(static_cast<handle&&>(o));
        }
        return *this;
    }

    // Closes the current handle (if any) and takes ownership of h, like
    // move-assigning a handle built from h. Assigning get() back to itself is a no-op.
    handle& operator=(os::native_handle h) noexcept
    {
        if (h != m_handle)
        {
            close();
            m_handle = h;
        }
        return *this;
    }

    // observers

    bool is_valid() const noexcept
    {
        return os::is_valid_handle(m_handle);
    }

    explicit operator bool() const noexcept
    {
        return is_valid();
    }

    os::native_handle get() const noexcept
    {
        return m_handle;
    }

    // modifiers

    // Closes the handle (if valid) and leaves this empty.
    void close() noexcept
    {
        if (os::is_valid_handle(m_handle))
        {
            os::close_handle(m_handle);
        }
        m_handle = os::invalid_handle();
    }

    // Gives up ownership without closing. This is left empty.
    os::native_handle release() noexcept
    {
        return vx::exchange(m_handle, os::invalid_handle());
    }

    // Overwrites the handle WITHOUT closing the current one. See the note above.
    void reset(os::native_handle h = os::invalid_handle()) noexcept
    {
        m_handle = h;
    }

    // Takes o's handle WITHOUT closing the current one and without checking for
    // self-assignment. This is the raw part of move assignment. See the note above.
    void acquire(handle&& o) noexcept
    {
        m_handle = o.release();
    }

    void swap(handle& o) noexcept
    {
        const os::native_handle tmp = m_handle;
        m_handle = o.m_handle;
        o.m_handle = tmp;
    }

private:

    os::native_handle m_handle = os::invalid_handle();
};

inline void swap(handle& a, handle& b) noexcept
{
    a.swap(b);
}

} // namespace vx
