#include "vertex/os/environment.hpp"
#include "vertex/base/string/cstring.hpp"

#include "vertex_impl/os/failure.hpp"
#include "vertex_impl/os/windows/windows.hpp"

namespace vx {
namespace os {
namespace env {

// Win32 accepts some names containing '=', so reject them to match Unix
static bool is_valid_name(native_cstring name) noexcept
{
    return name && *name != L'\0' && str::find_char(name, L'=') == nullptr;
}

success_info get(native_cstring name, native_char* buffer, size_t capacity, size_t& length)
{
    length = 0;

    if (!is_valid_name(name) || (!buffer && capacity != 0))
    {
        return err::invalid_argument;
    }

    const DWORD size = capacity > MAXDWORD ? MAXDWORD : static_cast<DWORD>(capacity);

    // a return of 0 is also how an empty value is reported
    ::SetLastError(ERROR_SUCCESS);
    const DWORD result = ::GetEnvironmentVariableW(name, buffer, size);

    if (result == 0)
    {
        if (::GetLastError() != ERROR_SUCCESS)
        {
            return fail();
        }

        // an empty value still needs room for the terminator
        return size != 0 ? success_info{} : success_info(err::size_error);
    }

    if (result >= size)
    {
        // too small: here the result includes the terminator
        length = result - 1;
        return err::size_error;
    }

    length = result;
    return success_info{};
}

success_info set(native_cstring name, native_cstring value)
{
    // a null value would delete the variable
    if (!is_valid_name(name) || !value)
    {
        return err::invalid_argument;
    }

    if (!::SetEnvironmentVariableW(name, value))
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

    if (!::SetEnvironmentVariableW(name, nullptr))
    {
        if (::GetLastError() != ERROR_ENVVAR_NOT_FOUND)
        {
            return fail();
        }
    }

    return success_info{};
}

success_info open_entries(entry_iterator& it)
{
    close_entries(it);

    it.m_block = ::GetEnvironmentStringsW();
    if (!it.m_block)
    {
        return fail();
    }

    it.m_current = it.m_block;
    return success_info{};
}

native_cstring next_entry(entry_iterator& it)
{
    while (it.m_current && *it.m_current != L'\0')
    {
        const native_cstring entry = it.m_current;
        it.m_current += str::length(entry) + 1;

        // skip the hidden per-drive entries, which start with '='
        if (*entry != L'=')
        {
            return entry;
        }
    }

    return nullptr;
}

void close_entries(entry_iterator& it) noexcept
{
    if (it.m_block)
    {
        ::FreeEnvironmentStringsW(it.m_block);
    }
    it = entry_iterator{};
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

    for (size_t i = 0; entries[i] != nullptr; ++i)
    {
        if (name_length(entries[i]) == 0)
        {
            return err::invalid_argument;
        }
    }

    size_t chars = 0; // including each terminator
    for (native_cstring e = nullptr; (e = next_by_name(entries, e)) != nullptr;)
    {
        chars += str::length(e) + 1;
    }

    // ends with an empty string, and an empty block needs two nulls
    size = (chars + (chars != 0 ? 1 : 2)) * sizeof(wchar_t);

    if (capacity < size)
    {
        return err::size_error;
    }

    if (reinterpret_cast<uintptr_t>(buffer) % alignof(wchar_t) != 0)
    {
        return err::invalid_argument;
    }

    wchar_t* dst = static_cast<wchar_t*>(buffer);

    for (native_cstring e = nullptr; (e = next_by_name(entries, e)) != nullptr;)
    {
        for (native_cstring src = e; (*dst++ = *src) != L'\0'; ++src)
        {
        }
    }

    if (chars == 0)
    {
        *dst++ = L'\0';
    }
    *dst = L'\0';

    out = static_cast<wchar_t*>(buffer);
    return success_info{};
}

//=========================================================================
// block
//=========================================================================

// length of the name in "KEY=value", or 0 if the entry is not in that form
static int name_length(native_cstring entry) noexcept
{
    const wchar_t* eq = str::find_char(entry, L'=');
    return eq ? static_cast<int>(eq - entry) : 0;
}

static int compare_names(native_cstring a, native_cstring b) noexcept
{
    return ::CompareStringOrdinal(a, name_length(a), b, name_length(b), TRUE) - CSTR_EQUAL;
}

// The entry with the smallest name after previous, so entries can be
// visited in sorted order without extra memory
static native_cstring next_by_name(const native_cstring* entries, native_cstring previous) noexcept
{
    native_cstring best = nullptr;

    for (; *entries != nullptr; ++entries)
    {
        if (previous && compare_names(*entries, previous) <= 0)
        {
            continue;
        }
        if (!best || compare_names(*entries, best) < 0)
        {
            best = *entries;
        }
    }

    return best;
}

success_info make_block(const native_cstring* entries,
    void* buffer,
    size_t capacity,
    size_t& size,
    block& out)
{
    size = 0;
    out = nullptr;

    if (!entries || (!buffer && capacity != 0))
    {
        return err::invalid_argument;
    }

    for (size_t i = 0; entries[i] != nullptr; ++i)
    {
        if (name_length(entries[i]) == 0)
        {
            return err::invalid_argument;
        }
    }

    size_t chars = 0; // including each terminator
    for (native_cstring e = nullptr; (e = next_by_name(entries, e)) != nullptr;)
    {
        chars += str::length(e) + 1;
    }

    // ends with an empty string, and an empty block needs two nulls
    size = (chars + (chars != 0 ? 1 : 2)) * sizeof(wchar_t);

    if (capacity < size)
    {
        return err::size_error;
    }

    if (reinterpret_cast<uintptr_t>(buffer) % alignof(wchar_t) != 0)
    {
        return err::invalid_argument;
    }

    wchar_t* dst = static_cast<wchar_t*>(buffer);

    for (native_cstring e = nullptr; (e = next_by_name(entries, e)) != nullptr;)
    {
        for (native_cstring src = e; (*dst++ = *src) != L'\0'; ++src)
        {
        }
    }

    if (chars == 0)
    {
        *dst++ = L'\0';
    }
    *dst = L'\0';

    out = static_cast<wchar_t*>(buffer);
    return success_info{};
}

} // namespace env
} // namespace os
} // namespace vx
