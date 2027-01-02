#pragma once

#include "vertex/os/handle.hpp"
#include "vertex/os/shared_library.hpp"

namespace vx {
namespace os {

// Closes what it holds when it goes out of scope. Only for use inside of os, which has no
// owning types of its own: the public ones are in std (handle.hpp, shared_library.hpp).
template <typename Traits>
class scoped
{
public:

    using value_type = typename Traits::value_type;

    scoped() noexcept = default;

    explicit scoped(value_type value) noexcept : m_value(value)
    {}

    ~scoped()
    {
        close();
    }

    scoped(scoped&& o) noexcept : m_value(o.release())
    {}

    scoped& operator=(scoped&& o) noexcept
    {
        if (this != &o)
        {
            close();
            m_value = o.release();
        }
        return *this;
    }

    bool is_valid() const noexcept
    {
        return Traits::is_valid(m_value);
    }

    value_type get() const noexcept
    {
        return m_value;
    }

    // gives up ownership without closing
    value_type release() noexcept
    {
        const value_type value = m_value;
        m_value = Traits::invalid();
        return value;
    }

    void close() noexcept
    {
        const value_type value = release();
        if (Traits::is_valid(value))
        {
            Traits::close(value);
        }
    }

private:

    value_type m_value = Traits::invalid();
};

struct scoped_handle_traits
{
    using value_type = native_handle;

    static value_type invalid() noexcept
    {
        return invalid_handle();
    }
    static bool is_valid(value_type h) noexcept
    {
        return is_valid_handle(h);
    }
    static void close(value_type h) noexcept
    {
        close_handle(h);
    }
};

struct scoped_library_traits
{
    using value_type = shared_library::native_handle;

    static value_type invalid() noexcept
    {
        return shared_library::invalid_handle();
    }
    static bool is_valid(value_type h) noexcept
    {
        return shared_library::is_valid_handle(h);
    }
    static void close(value_type h) noexcept
    {
        shared_library::free(h);
    }
};

using scoped_handle = scoped<scoped_handle_traits>;
using scoped_library = scoped<scoped_library_traits>;

// Returns false if the library can't be loaded. Unloads the current one (if any).
inline bool load(scoped_library& lib, native_cstring name)
{
    shared_library::native_handle h = shared_library::invalid_handle();
    const bool result = static_cast<bool>(shared_library::load(h, name));
    lib = scoped_library{ h };
    return result;
}

// lib must be loaded. Returns null if there is no such symbol.
template <typename T>
inline T get_symbol(const scoped_library& lib, const char* name) noexcept
{
    return reinterpret_cast<T>(shared_library::get_symbol(lib.get(), name));
}

} // namespace os
} // namespace vx
