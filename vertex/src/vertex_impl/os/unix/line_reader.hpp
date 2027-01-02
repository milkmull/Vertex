#pragma once

#include "vertex/base/memory.hpp"
#include "vertex/base/types.hpp"
#include "vertex_impl/os/scoped.hpp"
#include "vertex_impl/os/unix/unix.hpp"

#include <fcntl.h>
#include <unistd.h>

namespace vx {
namespace os {
namespace posix {

// Reads small text files such as /etc/os-release one line at a time, without
// allocating. Lines that don't fit in the buffer are cut short.
class line_reader
{
public:

    static constexpr size_t max_line = 4096;

    explicit line_reader(const char* path) noexcept
    {
        const int fd = retry_eintr([&]
            { return ::open(path, O_RDONLY | O_CLOEXEC); });

        m_file = scoped_handle{ fd };
    }

    bool is_open() const noexcept
    {
        return m_file.is_valid();
    }

    // The line does not include the newline, and is valid until the next call.
    // Returns false at the end of the file, or if reading fails.
    bool next(const char*& line, size_t& size) noexcept
    {
        for (;;)
        {
            const char* const first = m_buffer + m_begin;
            const size_t available = m_end - m_begin;
            const void* const newline = mem::find(first, '\n', available);

            if (newline || available == max_line || (m_eof && available != 0))
            {
                const size_t n = newline ? static_cast<size_t>(static_cast<const char*>(newline) - first) : available;
                const bool skip = m_skip;

                m_begin += n + (newline ? 1 : 0);
                m_skip = !newline; // the rest of a line that was cut short

                if (skip)
                {
                    continue;
                }

                line = first;
                size = n;
                return true;
            }

            if (m_eof || !is_open())
            {
                return false;
            }

            fill();
        }
    }

private:

    void fill() noexcept
    {
        mem::move(m_buffer, m_buffer + m_begin, m_end - m_begin);
        m_end -= m_begin;
        m_begin = 0;

        const ssize_t n = retry_eintr([&]
            { return ::read(m_file.get(), m_buffer + m_end, max_line - m_end); });

        if (n > 0)
        {
            m_end += static_cast<size_t>(n);
        }
        else
        {
            m_eof = true;
        }
    }

    scoped_handle m_file;
    size_t m_begin = 0;
    size_t m_end = 0;
    bool m_eof = false;
    bool m_skip = false;
    char m_buffer[max_line];
};

} // namespace posix
} // namespace os
} // namespace vx
