#include "vertex_impl/os/windows/windows.hpp"

#include "vertex/core/algorithm.hpp" // adjust: the header with all_of
#include "vertex/core/character.hpp"
#include "vertex/core/memory.hpp"
#include "vertex/os/locale.hpp"
#include "vertex_impl/os/failure.hpp" // adjust: the header with fail() / fail_with()

namespace vx {
namespace os {
namespace locale {

namespace {

// The caller guarantees that n < N
template <size_t N>
void copy_subtag(native_char (&dst)[N], native_cstring src, size_t n) noexcept
{
    for (size_t i = 0; i < n; ++i)
    {
        dst[i] = src[i];
    }
    dst[n] = L'\0';
}

size_t subtag_length(native_cstring s) noexcept
{
    size_t n = 0;
    while (s[n] != L'\0' && s[n] != L'-' && s[n] != L'_')
    {
        ++n;
    }
    return n;
}

// Parses language[-Script][-REGION], ignoring variants and extensions.
// Returns false if the name has no usable language subtag.
bool parse_locale_name(native_cstring name, locale_info& info) noexcept
{
    info = locale_info{};

    size_t n = subtag_length(name);
    if (n < 2 || n > 3 || !all_of(name, name + n, str::is_alpha<native_char>))
    {
        return false;
    }
    copy_subtag(info.language, name, n);

    native_cstring p = name + n;
    while (*p == L'-')
    {
        ++p;
        n = subtag_length(p);

        if (n <= 1)
        {
            break; // start of an extension or private use sequence
        }

        if (n == 4 && info.script[0] == L'\0' && info.region[0] == L'\0' && all_of(p, p + n, str::is_alpha<native_char>))
        {
            copy_subtag(info.script, p, n);
        }
        else if (info.region[0] == L'\0' && ((n == 2 && all_of(p, p + n, str::is_alpha<native_char>)) || (n == 3 && all_of(p, p + n, str::is_digit<native_char>))))
        {
            copy_subtag(info.region, p, n);
        }

        p += n;
    }

    return true;
}

// Advances past the current string and its terminator
native_cstring next_name(native_cstring s) noexcept
{
    while (*s != L'\0')
    {
        ++s;
    }
    return s + 1;
}

bool get_string(LCTYPE type, native_char* buffer, int size) noexcept
{
    return ::GetLocaleInfoEx(LOCALE_NAME_USER_DEFAULT, type, buffer, size) != 0;
}

bool get_number(LCTYPE type, DWORD& value) noexcept
{
    return ::GetLocaleInfoEx(
               LOCALE_NAME_USER_DEFAULT,
               type | LOCALE_RETURN_NUMBER,
               reinterpret_cast<LPWSTR>(&value),
               sizeof(value) / sizeof(WCHAR)) != 0;
}

} // namespace

VX_API success_info get_preferred(locale_info* out, size_t capacity, size_t& count)
{
    count = 0;

    if (out == nullptr && capacity != 0)
    {
        return fail_with(err::invalid_argument);
    }

    native_char* names = nullptr;

    // The list can change between the size query and the read, so retry
    for (;;)
    {
        ULONG num_languages = 0;
        ULONG size = 0;

        if (!::GetUserPreferredUILanguages(MUI_LANGUAGE_NAME, &num_languages, nullptr, &size))
        {
            return fail();
        }

        names = static_cast<native_char*>(mem::allocate(size * sizeof(native_char)));
        if (names == nullptr)
        {
            return fail_with(err::out_of_memory);
        }

        if (::GetUserPreferredUILanguages(MUI_LANGUAGE_NAME, &num_languages, names, &size))
        {
            break;
        }

        // Capture the error before free_raw can overwrite it
        const bool retry = ::GetLastError() == ERROR_INSUFFICIENT_BUFFER;
        const failure f = fail();
        mem::free_raw(names);

        if (!retry)
        {
            return f;
        }
    }

    // names is a list of null-terminated strings, ended by an empty string
    for (native_cstring name = names; *name != L'\0' && count < capacity; name = next_name(name))
    {
        locale_info info;
        if (parse_locale_name(name, info))
        {
            out[count++] = info;
        }
    }

    mem::free_raw(names);
    return {};
}

VX_API success_info get_format(format_info& out)
{
    out = format_info{};

    DWORD date = 0; // 0 = MDY, 1 = DMY, 2 = YMD
    DWORD time = 0; // 0 = 12 hour, 1 = 24 hour

    if (!get_string(LOCALE_SDECIMAL, out.decimal_separator, 8) ||
        !get_string(LOCALE_STHOUSAND, out.group_separator, 8) ||
        !get_number(LOCALE_IDATE, date) ||
        !get_number(LOCALE_ITIME, time))
    {
        return fail();
    }

    out.date = (date == 1) ? date_order::dmy : (date == 2) ? date_order::ymd
                                                           : date_order::mdy;
    out.use_24_hour_clock = (time == 1);

    return {};
}

} // namespace locale
} // namespace os
} // namespace vx
