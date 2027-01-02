#pragma once

#include "vertex_test/test.hpp"

#include "vertex/os/io.hpp"
#include "vertex/os/native_string.hpp"
#include "vertex/os/stream.hpp"

#include <string>

// Shared by the tests of os

// A literal of native characters
#define N(x) VX_OS_NATIVE_LITERAL(x)

using native_string = std::basic_string<vx::os::native_char>;

// For messages. Anything but ASCII becomes '?'.
inline std::string narrow(const native_string& s)
{
    std::string result;
    for (const vx::os::native_char c : s)
    {
        result += (c >= N(' ') && c <= N('~')) ? static_cast<char>(c) : '?';
    }
    return result;
}

// The paths from CMake use '/', which not every Windows function accepts
inline native_string to_native_path(native_string p)
{
#if defined(VX_OS_WINDOWS)
    for (wchar_t& c : p)
    {
        c = (c == L'/') ? L'\\' : c;
    }
#endif
    return p;
}

// Everything up to the end of the stream
inline std::string read_all(vx::os::native_handle h)
{
    std::string result;
    char buffer[4096];

    for (;;)
    {
        const vx::os::rw_result r = vx::os::read(h, reinterpret_cast<uint8_t*>(buffer), sizeof(buffer));
        result.append(buffer, r.bytes);

        if (r.err)
        {
            VX_SOFT_CHECK(r.err == vx::err::eof);
            return result;
        }
    }
}

inline bool write_all(vx::os::native_handle h, const std::string& text)
{
    const vx::os::rw_result r = vx::os::write(h, reinterpret_cast<const uint8_t*>(text.data()), text.size());
    return r.bytes == text.size() && !r.err;
}

inline void write_file(vx::os::native_cstring p, const std::string& text)
{
    vx::os::native_handle h;
    VX_CHECK(vx::os::open(h, p, vx::os::rw_mode::write));
    VX_SOFT_CHECK(write_all(h, text));
    vx::os::close(h);
}

inline std::string read_file(vx::os::native_cstring p)
{
    vx::os::native_handle h;
    const bool opened = static_cast<bool>(vx::os::open(h, p, vx::os::rw_mode::read));
    VX_SOFT_CHECK(opened);
    if (!opened)
    {
        return {};
    }

    const std::string text = read_all(h);
    vx::os::close(h);
    return text;
}
