#include <langinfo.h> // nl_langinfo_l
#include <locale.h>   // newlocale, freelocale
#include <stdlib.h>   // getenv

#include "vertex/base/string/character.hpp"
#include "vertex/os/locale.hpp"
#include "vertex_impl/os/failure.hpp"
#include "vertex_impl/os/locale_helpers.hpp"

namespace vx {
namespace os {
namespace locale {

// Names have the form language[_REGION][.codeset][@modifier], and LANGUAGE
// holds a ':' separated list of them

static bool is_name_end(native_char c) noexcept
{
    return c == '\0' || c == ':';
}

static size_t subtag_length(native_cstring s) noexcept
{
    size_t n = 0;
    while (!is_name_end(s[n]) && s[n] != '_' && s[n] != '-' && s[n] != '.' && s[n] != '@')
    {
        ++n;
    }
    return n;
}

// True if s, up to the end of the current name, equals text
static bool name_equals(native_cstring s, native_cstring text) noexcept
{
    while (*text != '\0')
    {
        if (*s++ != *text++)
        {
            return false;
        }
    }
    return is_name_end(*s);
}

// The caller guarantees that n < N
template <size_t N>
static void copy_subtag(native_char (&dst)[N], native_cstring src, size_t n) noexcept
{
    for (size_t i = 0; i < n; ++i)
    {
        dst[i] = src[i];
    }
    dst[n] = '\0';
}

static bool parse_locale_name(native_cstring name, locale_info& info) noexcept
{
    info = locale_info{};

    size_t n = subtag_length(name);
    if (n < 2 || n > 3 || !all_characters(name, n, str::is_alpha<native_char>))
    {
        return false; // also rejects "C" and "POSIX"
    }
    copy_subtag(info.language, name, n);

    native_cstring p = name + n;
    while (*p == '_' || *p == '-')
    {
        ++p;
        n = subtag_length(p);

        if (n == 4 && info.script[0] == '\0' && info.region[0] == '\0' && all_characters(p, n, str::is_alpha<native_char>))
        {
            copy_subtag(info.script, p, n);
        }
        else if (info.region[0] == '\0' &&
                 ((n == 2 && all_characters(p, n, str::is_alpha<native_char>)) ||
                  (n == 3 && all_characters(p, n, str::is_digit<native_char>))))
        {
            copy_subtag(info.region, p, n);
        }

        p += n;
    }

    // Skip the codeset
    while (!is_name_end(*p) && *p != '@')
    {
        ++p;
    }

    // Some modifiers name a script, e.g. sr_RS@latin
    if (*p == '@' && info.script[0] == '\0')
    {
        ++p;
        if (name_equals(p, "latin"))
        {
            copy_subtag(info.script, "Latn", 4);
        }
        else if (name_equals(p, "cyrillic"))
        {
            copy_subtag(info.script, "Cyrl", 4);
        }
        else if (name_equals(p, "devanagari"))
        {
            copy_subtag(info.script, "Deva", 4);
        }
    }

    return true;
}

template <size_t N>
static bool equal(const native_char (&a)[N], const native_char (&b)[N]) noexcept
{
    for (size_t i = 0; i < N; ++i)
    {
        if (a[i] != b[i])
        {
            return false;
        }
    }
    return true;
}

// Parses name and appends it if it is valid, not a duplicate, and there is room
static void append(native_cstring name, locale_info* out, size_t capacity, size_t& count) noexcept
{
    locale_info info;
    if (count >= capacity || !parse_locale_name(name, info))
    {
        return;
    }

    for (size_t i = 0; i < count; ++i)
    {
        if (equal(out[i].language, info.language) &&
            equal(out[i].script, info.script) &&
            equal(out[i].region, info.region))
        {
            return;
        }
    }

    out[count++] = info;
}

// The locale in effect for messages, or null if none is set
static native_cstring messages_locale() noexcept
{
    const native_cstring variables[] = { "LC_ALL", "LC_MESSAGES", "LANG" };

    for (const native_cstring variable : variables)
    {
        const native_cstring value = ::getenv(variable);
        if (value != nullptr && *value != '\0')
        {
            return value;
        }
    }

    return nullptr;
}

static bool is_c_locale(native_cstring name) noexcept
{
    const size_t n = subtag_length(name);
    return (n == 1 && name[0] == 'C') || name_equals(name, "POSIX");
}

template <size_t N>
static void copy_string(native_char (&dst)[N], native_cstring src) noexcept
{
    size_t i = 0;
    for (; i + 1 < N && src[i] != '\0'; ++i)
    {
        dst[i] = src[i];
    }
    dst[i] = '\0';
}

// Returns the next conversion character in a strftime format, or '\0' at the end
static native_char next_conversion(native_cstring& format) noexcept
{
    while (*format != '\0')
    {
        if (*format++ != '%')
        {
            continue;
        }

        // Skip flags, field width and the E and O modifiers
        while (*format == '-' || *format == '_' || *format == '0' || *format == '^' || *format == '#' ||
               *format == 'E' || *format == 'O' || str::is_digit(*format))
        {
            ++format;
        }

        if (*format != '\0')
        {
            return *format++;
        }
    }

    return '\0';
}

// The first day, month or year field decides the order
static date_order parse_date_order(native_cstring format) noexcept
{
    for (native_char c = next_conversion(format); c != '\0'; c = next_conversion(format))
    {
        if (c == 'd' || c == 'e')
        {
            return date_order::dmy;
        }
        if (c == 'm' || c == 'b' || c == 'B' || c == 'h' || c == 'D')
        {
            return date_order::mdy;
        }
        if (c == 'y' || c == 'Y' || c == 'F')
        {
            return date_order::ymd;
        }
    }

    return date_order::mdy;
}

static bool parse_24_hour_clock(native_cstring format) noexcept
{
    for (native_char c = next_conversion(format); c != '\0'; c = next_conversion(format))
    {
        if (c == 'I' || c == 'l' || c == 'r')
        {
            return false;
        }
    }

    return true;
}

VX_API success_info get_preferred(locale_info* out, size_t capacity, size_t& count)
{
    count = 0;

    if (out == nullptr && capacity != 0)
    {
        return fail_with(err::invalid_argument);
    }

    // As in gettext, LANGUAGE is ignored in the C locale
    const native_cstring current = messages_locale();
    if (current == nullptr || is_c_locale(current))
    {
        return {};
    }

    native_cstring p = ::getenv("LANGUAGE");
    while (p != nullptr && *p != '\0')
    {
        append(p, out, capacity, count);

        while (!is_name_end(*p))
        {
            ++p;
        }
        if (*p == ':')
        {
            ++p;
        }
    }

    append(current, out, capacity, count);
    return {};
}

VX_API success_info get_format(format_info& out)
{
    out = format_info{};

    // Reads the user's settings without changing the process-wide locale
    const locale_t user = ::newlocale(LC_ALL_MASK, "", static_cast<locale_t>(0));
    if (user == static_cast<locale_t>(0))
    {
        return fail(); // e.g. the configured locale is not installed
    }

    copy_string(out.decimal_separator, ::nl_langinfo_l(RADIXCHAR, user));
    copy_string(out.group_separator, ::nl_langinfo_l(THOUSEP, user));
    out.date = parse_date_order(::nl_langinfo_l(D_FMT, user));
    out.use_24_hour_clock = parse_24_hour_clock(::nl_langinfo_l(T_FMT, user));

    ::freelocale(user);
    return {};
}

} // namespace locale
} // namespace os
} // namespace vx
