#pragma once

#include "vertex/base/error/assert.hpp"
#include "vertex/base/error/return_macros.hpp"
#include "vertex/base/requires.hpp"
#include "vertex/base/traits/is_pointer.hpp"
#include "vertex/os/shared_library.hpp"
#include "vertex/std/string/string_arg.hpp"

namespace vx {

// Owns one reference to a loaded library and drops it on destruction. Move-only.
//
// Libraries are reference counted, so two of these can hold the same handle value,
// each owning its own reference. The library unloads when the last reference
// goes, which may be held elsewhere.
//
// Closing is automatic in the destructor and in move assignment.
// reset() and acquire() never close, so they are only safe on an empty one.
//
// Don't wrap handles that don't carry a reference of their own, such as the
// result of GetModuleHandle: closing them would unload a library someone else holds.
class shared_library
{
public:

    // holds nothing
    shared_library() noexcept = default;

    // takes ownership of h
    explicit shared_library(os::shared_library::native_handle h) noexcept
        : m_handle(h)
    {}

    ~shared_library()
    {
        close();
    }

    shared_library(const shared_library&) = delete;
    shared_library& operator=(const shared_library&) = delete;

    shared_library(shared_library&& o) noexcept
        : m_handle(o.release())
    {}

    shared_library& operator=(shared_library&& o) noexcept
    {
        if (this != &o)
        {
            close();
            acquire(static_cast<shared_library&&>(o));
        }
        return *this;
    }

    // observers

    bool is_valid() const noexcept
    {
        return os::shared_library::is_valid_handle(m_handle);
    }

    explicit operator bool() const noexcept
    {
        return is_valid();
    }

    os::shared_library::native_handle get() const noexcept
    {
        return m_handle;
    }

    template <typename T>
    T get(const char* symbol_name) const noexcept
    {
        static_assert(traits::is_pointer<T>::value, "T must be a pointer");
        VX_ASSERT(is_valid());
        return reinterpret_cast<T>(os::shared_library::get_symbol(m_handle, symbol_name));
    }

    // same handle value means the same module
    friend bool operator==(const shared_library& a, const shared_library& b) noexcept
    {
        return a.m_handle == b.m_handle;
    }

    friend bool operator!=(const shared_library& a, const shared_library& b) noexcept
    {
        return !(a == b);
    }

    // modifiers

    // Must be empty. See reload().
    template <typename S, VX_REQUIRES(traits::is_cstring_arg<S, os::native_char>::value)>
    os::success_info load(const S& lib)
    {
        VX_ASSERT(!is_valid());
        const native_cstring_arg<S> arg(lib);
        VX_RET_ERR_IF(!arg, arg.get_error());
        return os::shared_library::load(m_handle, arg.c_str());
    }

    // Closes the current library (if any), then loads lib. Empty if that fails.
    // lib must not point into the current library.
    template <typename S, VX_REQUIRES(traits::is_cstring_arg<S, os::native_char>::value)>
    os::success_info reload(const S& lib)
    {
        close();
        return load(lib);
    }

    // Drops the reference (if valid) and leaves this empty.
    void close() noexcept
    {
        if (os::shared_library::is_valid_handle(m_handle))
        {
            os::shared_library::free(m_handle);
        }
        m_handle = os::shared_library::invalid_handle();
    }

    // Gives up ownership without closing. This is left empty.
    os::shared_library::native_handle release() noexcept
    {
        const os::shared_library::native_handle h = m_handle;
        m_handle = os::shared_library::invalid_handle();
        return h;
    }

    // Overwrites the handle WITHOUT closing the current one. See the note above.
    void reset(os::shared_library::native_handle h = os::shared_library::invalid_handle()) noexcept
    {
        m_handle = h;
    }

    // Takes o's handle WITHOUT closing the current one and without checking for
    // self-assignment. This is the raw part of move assignment. See the note above.
    void acquire(shared_library&& o) noexcept
    {
        m_handle = o.release();
    }

    void swap(shared_library& o) noexcept
    {
        const os::shared_library::native_handle tmp = m_handle;
        m_handle = o.m_handle;
        o.m_handle = tmp;
    }

private:

    os::shared_library::native_handle m_handle = os::shared_library::invalid_handle();
};

inline void swap(shared_library& a, shared_library& b) noexcept
{
    a.swap(b);
}

} // namespace vx
