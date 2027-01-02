#pragma once

#include "vertex/base/error/assert.hpp"
#include "vertex/base/error/expected.hpp"
#include "vertex/base/error/return_macros.hpp"
#include "vertex/base/requires.hpp"
#include "vertex/base/traits/is_trivially_copyable.hpp"
#include "vertex/os/io.hpp"
#include "vertex/std/handle.hpp"
#include "vertex/std/string/string_arg.hpp"

namespace vx {

// Owns an open file and closes it on destruction. Move-only.
//
// Everything but open(), reopen(), close() and is_open() needs an open file.
class file
{
public:

    using mode = os::rw_mode;

    // holds nothing
    file() noexcept = default;

    // takes ownership of h, which was opened with m
    file(os::native_handle h, mode::enum_type m) noexcept
        : m_handle(h), m_mode(m)
    {
        VX_ASSERT(is_open());
        VX_ASSERT(m != mode::none);
    }

    // observers

    bool is_open() const noexcept
    {
        return m_handle.is_valid();
    }

    explicit operator bool() const noexcept
    {
        return is_open();
    }

    os::native_handle get() const noexcept
    {
        return m_handle.get();
    }

    bool can_read() const noexcept
    {
        VX_ASSERT(is_open());
        return (m_mode & mode::_can_read) != 0;
    }

    bool can_write() const noexcept
    {
        VX_ASSERT(is_open());
        return (m_mode & mode::_can_write) != 0;
    }

    // modifiers

    // Must be empty. See reopen().
    template <typename S, VX_REQUIRES(traits::is_cstring_arg<S, os::native_char>::value)>
    os::success_info open(const S& path, mode::enum_type m)
    {
        VX_ASSERT(!is_open());
        VX_ASSERT(m != mode::none);

        const native_cstring_arg<S> arg(path);
        VX_RET_ERR_IF(!arg, arg.get_error());

        os::native_handle h;
        const os::success_info result = os::open(h, arg.c_str(), m);
        m_handle.reset(h);
        m_mode = m;
        return result;
    }

    // Closes the current file (if any), then opens path. Empty if that fails.
    template <typename S, VX_REQUIRES(traits::is_cstring_arg<S, os::native_char>::value)>
    os::success_info reopen(const S& path, mode::enum_type m)
    {
        close();
        return open(path, m);
    }

    // Closes the file (if any) and leaves this empty.
    void close() noexcept
    {
        m_handle.close();
    }

    // Gives up ownership without closing. This is left empty.
    os::native_handle release() noexcept
    {
        return m_handle.release();
    }

    // position and size

    os::success_info seek(os::file_offset off, os::stream_position from = os::stream_position::begin)
    {
        VX_ASSERT(is_open());
        return os::seek(m_handle.get(), off, from);
    }

    expected<os::file_position, os::error_info> tell() const
    {
        VX_ASSERT(is_open());
        os::file_position pos = 0;
        const os::error_info e = os::tell(m_handle.get(), pos);
        VX_RET_IF_UL(e, make_unexpected(e));
        return pos;
    }

    expected<uint64_t, os::error_info> size() const
    {
        VX_ASSERT(is_open());
        uint64_t n = 0;
        const os::error_info e = os::file_size(m_handle.get(), n);
        VX_RET_IF_UL(e, make_unexpected(e));
        return n;
    }

    os::success_info flush()
    {
        VX_ASSERT(is_open());
        return os::flush(m_handle.get());
    }

    // read and write
    //
    // count is in elements, but the result is in bytes.

    template <typename T>
    os::rw_result read(T* data, size_t count)
    {
        static_assert(traits::is_trivially_copyable<T>::value, "T must be trivially copyable");
        VX_ASSERT(can_read());
        return os::read(m_handle.get(), reinterpret_cast<uint8_t*>(data), count * sizeof(T));
    }

    template <typename T>
    os::rw_result write(const T* data, size_t count)
    {
        static_assert(traits::is_trivially_copyable<T>::value, "T must be trivially copyable");
        VX_ASSERT(can_write());
        return os::write(m_handle.get(), reinterpret_cast<const uint8_t*>(data), count * sizeof(T));
    }

private:

    handle m_handle;
    mode::enum_type m_mode = mode::none; // stale if nothing is open
};

} // namespace vx
