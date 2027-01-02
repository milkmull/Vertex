#include "vertex/os/environment.hpp"
#include "vertex/base/string/cstring.hpp"

#include <stdlib.h> // getenv, setenv, unsetenv

#if defined(__APPLE__)
    #include <crt_externs.h> // _NSGetEnviron
#else
    #include <unistd.h>
extern char** environ;
#endif

#include "vertex_impl/os/failure.hpp"

namespace vx {
namespace os {
namespace env {

static bool is_valid_name(native_cstring name) noexcept
{
    return name && *name != '\0' && str::find_char(name, '=') == nullptr;
}

success_info get(native_cstring name, native_char* buffer, size_t capacity, size_t& length)
{
    length = 0;

    if (!is_valid_name(name) || (!buffer && capacity != 0))
    {
        return err::invalid_argument;
    }

    const char* value = ::getenv(name);
    if (!value)
    {
        // getenv doesn't set errno, so there is no OS error to report
        return err::resource_not_found;
    }

    length = str::length(value);
    if (length >= capacity)
    {
        return err::size_error;
    }

    // includes the terminator
    for (size_t i = 0; i <= length; ++i)
    {
        buffer[i] = value[i];
    }

    return success_info{};
}

success_info set(native_cstring name, native_cstring value)
{
    if (!is_valid_name(name) || !value)
    {
        return err::invalid_argument;
    }

    if (::setenv(name, value, 1) != 0)
    {
        return fail();
    }

    return success_info{};
}

success_info unset(native_cstring name)
{
    if (!is_valid_name(name))
    {
        return err::invalid_argument;
    }

    if (::unsetenv(name) != 0)
    {
        return fail();
    }

    return success_info{};
}

success_info open_entries(entry_iterator& it)
{
#if defined(__APPLE__)
    it._current = *::_NSGetEnviron();
#else
    it._current = environ;
#endif
    return success_info{};
}

native_cstring next_entry(entry_iterator& it)
{
    // environ can be null after clearenv()
    return (it._current && *it._current) ? *it._current++ : nullptr;
}

void close_entries(entry_iterator& it) noexcept
{
    it = entry_iterator{};
}

//=========================================================================
// block
//=========================================================================

// true if an entry before index has the same name
static bool is_repeated(const native_cstring* entries, size_t index) noexcept
{
    for (size_t i = 0; i < index; ++i)
    {
        const char* a = entries[i];
        const char* b = entries[index];

        while (*a == *b && *a != '=')
        {
            ++a;
            ++b;
        }

        if (*a == '=' && *b == '=')
        {
            return true;
        }
    }

    return false;
}

success_info make_block(const native_cstring* entries,
    void* buffer, size_t capacity, size_t& size, block& out)
{
    size = 0;
    out = nullptr;

    if (!entries || (!buffer && capacity != 0))
    {
        return err::invalid_argument;
    }

    size_t count = 0;
    size_t chars = 0; // including each terminator

    for (size_t i = 0; entries[i] != nullptr; ++i)
    {
        const char* eq = str::find_char(entries[i], '=');
        if (!eq || eq == entries[i])
        {
            return err::invalid_argument;
        }

        if (!is_repeated(entries, i))
        {
            ++count;
            chars += str::length(entries[i]) + 1;
        }
    }

    // the pointer array is followed by the strings
    size = (count + 1) * sizeof(native_cstring) + chars;

    if (capacity < size)
    {
        return err::size_error;
    }

    if (reinterpret_cast<uintptr_t>(buffer) % alignof(native_cstring) != 0)
    {
        return err::invalid_argument;
    }

    native_cstring* pointers = static_cast<native_cstring*>(buffer);
    char* dst = reinterpret_cast<char*>(pointers + count + 1);
    size_t index = 0;

    for (size_t i = 0; entries[i] != nullptr; ++i)
    {
        if (is_repeated(entries, i))
        {
            continue;
        }

        pointers[index++] = dst;
        for (const char* src = entries[i]; (*dst++ = *src) != '\0'; ++src)
        {
        }
    }

    pointers[count] = nullptr;
    out = pointers;
    return success_info{};
}

} // namespace env
} // namespace os
} // namespace vx
