#pragma once

#include "vertex/config/export.hpp"
#include "vertex/config/os.hpp"
#include "vertex/core/types.hpp"
#include "vertex/os/error_info.hpp"
#include "vertex/os/native_string.hpp"

namespace vx {
namespace os {
namespace env {

//=========================================================================
// variables
//=========================================================================

// length excludes the null terminator. If the buffer is too small, returns
// err::size_error with length set to the size needed (without the terminator).
VX_API success_info get(native_cstring name, native_char* buffer, size_t capacity, size_t& length);

// name must not be empty or contain '='
VX_API success_info set(native_cstring name, native_cstring value);

// unsetting a variable that doesn't exist succeeds
VX_API success_info unset(native_cstring name);

//=========================================================================
// entries
//=========================================================================

class entry_iterator;

VX_API success_info open_entries(entry_iterator& it);
VX_API native_cstring next_entry(entry_iterator& it);   // "KEY=value", or nullptr at the end
VX_API void close_entries(entry_iterator& it) noexcept; // invalidates returned entries

// Don't modify the environment while iterating. Don't copy an open iterator.
class entry_iterator
{
private:

    friend success_info open_entries(entry_iterator& it);
    friend native_cstring next_entry(entry_iterator& it);
    friend void close_entries(entry_iterator& it) noexcept;

#if defined(VX_OS_WINDOWS)
    native_char* m_block = nullptr;
    native_cstring m_current = nullptr;
#else
    const char* const* m_current = nullptr;
#endif
};

// Returns a pointer to the value, and sets the length of the name before it
inline native_cstring split_entry(native_cstring entry, size_t& name_size) noexcept
{
    for (size_t i = 0; entry[i] != 0; ++i)
    {
        if (entry[i] == native_char('='))
        {
            name_size = i;
            return entry + i + 1;
        }
    }

    name_size = 0;
    return nullptr;
}

//=========================================================================
// block
//=========================================================================

// the environment format that the OS expects when creating a process
#if defined(VX_OS_WINDOWS)
using block = const native_char*; // "A=1\0B=2\0\0"
#else
using block = const native_cstring*; // {"A=1", "B=2", nullptr}
#endif

// Builds a block inside buffer from a null-terminated array of "KEY=value".
// If a name repeats, the first one wins.
// size is the number of bytes needed, set even if the buffer is too small.
// buffer must be aligned for a pointer, and must outlive out.
VX_API success_info make_block(const native_cstring* entries,
    void* buffer,
    size_t capacity,
    size_t& size,
    block& out);

} // namespace env
} // namespace os
} // namespace vx
