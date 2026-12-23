#pragma once

#include "vertex/config/export.hpp"
#include "vertex/config/os.hpp"
#include "vertex/core/assert.hpp"
#include "vertex/core/utility.hpp"
#include "vertex/os/error_info.hpp"
#include "vertex/os/native_string.hpp"

namespace vx {
namespace os {
namespace shared_library {

//=============================================================================
// platform
//=============================================================================

constexpr const char* suffix() noexcept
{
#if defined(VX_OS_WINDOWS)
    return ".dll";
#elif defined(VX_OS_APPLE)
    return ".dylib";
#else
    return ".so";
#endif
}

//=============================================================================
// types
//=============================================================================

using native_handle = void*;
using native_symbol = void*;

//=============================================================================
// api
//=============================================================================

inline native_handle invalid_handle() noexcept
{
    return nullptr;
}

inline bool is_valid_handle(native_handle h) noexcept
{
    return h != invalid_handle();
}

inline void initialize_handle(native_handle& h) noexcept
{
    h = invalid_handle();
}

VX_API success_info load(native_handle& h, native_cstring lib);
VX_API void free(native_handle h);
VX_API native_symbol get_symbol(native_handle h, const char* symbol_name);

//=============================================================================
// guard
//=============================================================================

// Owns one reference to a loaded library and drops it on destruction. Move-only.
//
// Libraries are reference counted, so two guards can hold the same handle value,
// each owning its own reference. The library unloads when the last reference
// goes, which may be held outside this guard.
//
// Closing is automatic in the destructor, in move assignment and in load().
// reset() and acquire() never close, so they are only safe on an empty guard.
//
// Don't wrap handles that don't carry a reference of their own, such as the
// result of GetModuleHandle: closing them would unload a library someone else holds.
class guard
{
public:

    // holds nothing
    guard() noexcept = default;

    // takes ownership of h
    explicit guard(native_handle h) noexcept
        : m_handle(h)
    {}

    ~guard()
    {
        close();
    }

    guard(const guard&) = delete;
    guard& operator=(const guard&) = delete;

    guard(guard&& o) noexcept
        : m_handle(o.release())
    {}

    guard& operator=(guard&& o) noexcept
    {
        if (this != &o)
        {
            close();
            acquire(static_cast<guard&&>(o));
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

    template <typename T>
    T get(const char* symbol_name) const noexcept
    {
        VX_ASSERT(is_valid());
        return reinterpret_cast<T>(shared_library::get_symbol(m_handle, symbol_name));
    }

    // same handle value means the same module
    friend bool operator==(const guard& a, const guard& b) noexcept
    {
        return a.m_handle == b.m_handle;
    }

    friend bool operator!=(const guard& a, const guard& b) noexcept
    {
        return !(a == b);
    }

    // modifiers

    // Unloads the current library (if any), then loads lib.
    success_info load(native_cstring lib)
    {
        close();
        return shared_library::load(m_handle, lib);
    }

    // Drops the reference (if valid) and leaves the guard empty.
    void close() noexcept
    {
        if (is_valid_handle(m_handle))
        {
            shared_library::free(m_handle);
        }
        m_handle = invalid_handle();
    }

    void free() noexcept
    {
        close();
    }

    // Gives up ownership without closing. The guard is left empty.
    native_handle release() noexcept
    {
        const native_handle h = m_handle;
        m_handle = invalid_handle();
        return h;
    }

    // Overwrites the handle WITHOUT closing the current one. See the note above.
    void reset(native_handle h = invalid_handle()) noexcept
    {
        m_handle = h;
    }

    // Takes o's handle WITHOUT closing the current one and without checking for
    // self-assignment. This is the raw part of move assignment. See the note above.
    void acquire(guard&& o) noexcept
    {
        m_handle = o.release();
    }

    void swap(guard& o) noexcept
    {
        const native_handle tmp = m_handle;
        m_handle = o.m_handle;
        o.m_handle = tmp;
    }

private:

    native_handle m_handle = invalid_handle();
};

inline void swap(guard& a, guard& b) noexcept
{
    a.swap(b);
}

} // namespace shared_library
} // namespace os
} // namespace vx
