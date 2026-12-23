#pragma once

#include "vertex/config/export.hpp"
#include "vertex/config/os.hpp"
#include "vertex/core/types.hpp"
#include "vertex/core/utility.hpp"

namespace vx {
namespace os {

#if defined(VX_OS_WINDOWS)

using native_handle = void*;

#else

using native_handle = int;

#endif

inline native_handle invalid_handle() noexcept
{
#if defined(VX_OS_WINDOWS)

    return (native_handle)(intptr_t)(-1);

#else

    return -1;

#endif
}

inline bool is_valid_handle(native_handle h) noexcept
{
#if defined(VX_OS_WINDOWS)
    return h != nullptr && h != invalid_handle();
#else
    return h >= 0;
#endif
}

inline void initialize_handle(native_handle& h) noexcept
{
    h = invalid_handle();
}

VX_API void close_handle(native_handle h) noexcept;

//=============================================================================
// handle_guard
//=============================================================================

// Owns a file/pipe/event handle and closes it on destruction. Move-only.
//
// Test with is_valid(). Don't compare get() against nullptr or invalid_handle():
// an empty guard may hold either on Windows.
//
// A guard can be built from, and assigned, a raw handle. Both take ownership, and
// assignment closes the old handle first. Only do that with handles you own.
// On POSIX the handle is an int, so `guard = 0` adopts (and later closes) stdin.
//
// Closing is automatic in the destructor and in move/raw assignment. reset() and
// acquire() are the exceptions: they overwrite the handle and never close, so
// they are only safe on an empty guard (right after construction, or after
// close() or release()). Anywhere else it is up to the caller.
//
// Don't wrap handles you don't own, such as the ones from get_stream_handle().
class handle_guard
{
public:

    // holds nothing
    handle_guard() noexcept = default;

    // takes ownership of h
    handle_guard(native_handle h) noexcept
        : m_handle(h)
    {}

    ~handle_guard()
    {
        close();
    }

    handle_guard(const handle_guard&) = delete;
    handle_guard& operator=(const handle_guard&) = delete;

    handle_guard(handle_guard&& o) noexcept
        : m_handle(o.release())
    {}

    handle_guard& operator=(handle_guard&& o) noexcept
    {
        if (this != &o)
        {
            close();
            acquire(static_cast<handle_guard&&>(o));
        }
        return *this;
    }

    // Closes the current handle (if any) and takes ownership of h, like
    // move-assigning a guard built from h. Assigning get() back to itself is a no-op.
    handle_guard& operator=(native_handle h) noexcept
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
        return is_valid_handle(m_handle);
    }

    explicit operator bool() const noexcept
    {
        return is_valid();
    }

    native_handle get() const noexcept
    {
        return m_handle;
    }

    // modifiers

    // Closes the handle (if valid) and leaves the guard empty.
    void close() noexcept
    {
        if (is_valid_handle(m_handle))
        {
            close_handle(m_handle);
        }
        m_handle = invalid_handle();
    }

    // Gives up ownership without closing. The guard is left empty.
    native_handle release() noexcept
    {
        return vx::exchange(m_handle, invalid_handle());
    }

    // Overwrites the handle WITHOUT closing the current one. See the note above.
    void reset(native_handle h = invalid_handle()) noexcept
    {
        m_handle = h;
    }

    // Takes o's handle WITHOUT closing the current one and without checking for
    // self-assignment. This is the raw part of move assignment. See the note above.
    void acquire(handle_guard&& o) noexcept
    {
        m_handle = o.release();
    }

    void swap(handle_guard& o) noexcept
    {
        const native_handle tmp = m_handle;
        m_handle = o.m_handle;
        o.m_handle = tmp;
    }

private:

    native_handle m_handle = invalid_handle();
};

inline void swap(handle_guard& a, handle_guard& b) noexcept
{
    a.swap(b);
}

} // namespace os
} // namespace vx
