#include "vertex_test/os/tools.hpp"

#include "vertex/os/environment.hpp"
#include "vertex/os/locale.hpp"

using namespace vx;
using namespace vx::os;

static native_string to_string(const locale::locale_info& info)
{
    native_string result = info.language;
    for (const native_cstring part : { info.script, info.region })
    {
        if (*part != 0)
        {
            result += N('-');
            result += part;
        }
    }
    return result;
}

// The preferred locales, separated by spaces
static native_string get_preferred()
{
    locale::locale_info info[32];
    size_t count = 0;
    VX_SOFT_CHECK(locale::get_preferred(info, 32, count));

    native_string result;
    for (size_t i = 0; i < count; ++i)
    {
        result += (i == 0 ? N("") : N(" ")) + to_string(info[i]);
    }
    return result;
}

VX_TEST_CASE(test_system)
{
    // depends on the system, so this only checks the limits
    locale::locale_info info[32];
    size_t count = 99;
    VX_CHECK(locale::get_preferred(info, 32, count) && count <= 32);
    for (size_t i = 0; i < count; ++i)
    {
        VX_CHECK(native_string(info[i].language).size() >= 2);
    }

    VX_CHECK(locale::get_preferred(nullptr, 0, count) && count == 0);
    VX_CHECK(locale::get_preferred(nullptr, 1, count) == err::invalid_argument);

#if defined(VX_OS_WINDOWS)
    VX_CHECK(!get_preferred().empty());
    locale::format_info format;
    VX_CHECK(locale::get_format(format));
    VX_CHECK(format.decimal_separator[0] != 0);
#endif
}

#if !defined(VX_OS_WINDOWS)

static void set_variables(const char* lc_all, const char* lc_messages, const char* lang, const char* language)
{
    VX_CHECK(env::set("LC_ALL", lc_all));
    VX_CHECK(env::set("LC_MESSAGES", lc_messages));
    VX_CHECK(env::set("LANG", lang));
    VX_CHECK(env::set("LANGUAGE", language));
}

VX_TEST_CASE(test_names)
{
    struct
    {
        const char* name;
        const char* expected;
    } const tests[] = {
        { "en_US.UTF-8",          "en-US"      },
        { "en",                   "en"         },
        { "fil_PH",               "fil-PH"     },
        { "es_419",               "es-419"     },
        { "zh_Hant_TW",           "zh-Hant-TW" },
        { "zh-Hant-TW",           "zh-Hant-TW" },
        { "sr_RS@latin",          "sr-Latn-RS" },
        { "sr_RS.UTF-8@cyrillic", "sr-Cyrl-RS" },
        { "ca_ES@euro",           "ca-ES"      },
        { "C",                    ""           },
        { "C.UTF-8",              ""           },
        { "POSIX",                ""           },
        { "",                     ""           },
        { "e",                    ""           },
        { "english",              ""           },
        { "e1_US",                ""           },
    };

    for (const auto& t : tests)
    {
        set_variables(t.name, "", "", "");
        VX_CHECK(get_preferred() == t.expected);
    }
}

VX_TEST_CASE(test_order)
{
    set_variables("", "", "de_DE", "");
    VX_CHECK(get_preferred() == "de-DE");
    set_variables("", "fr_FR", "de_DE", "");
    VX_CHECK(get_preferred() == "fr-FR");
    set_variables("it_IT", "fr_FR", "de_DE", "");
    VX_CHECK(get_preferred() == "it-IT");

    // LANGUAGE goes first, without repeats or invalid names
    set_variables("", "", "de_DE", "sv:en_GB:sv::?:de_DE:fr");
    VX_CHECK(get_preferred() == "sv en-GB de-DE fr");

    // but is ignored in the C locale
    set_variables("C", "", "de_DE", "sv");
    VX_CHECK(get_preferred() == "");

    // the most preferred ones, if there is no room for all
    set_variables("", "", "de_DE", "sv:fr");
    locale::locale_info info[2];
    size_t count = 0;
    VX_CHECK(locale::get_preferred(info, 2, count) && count == 2);
    VX_CHECK(to_string(info[0]) == "sv" && to_string(info[1]) == "fr");
}

VX_TEST_CASE(test_format)
{
    locale::format_info format;

    set_variables("C", "", "", "");
    VX_CHECK(locale::get_format(format));
    VX_CHECK(native_string(format.decimal_separator) == ".");
    VX_CHECK(native_string(format.group_separator) == "");
    VX_CHECK(format.date == locale::date_order::mdy);
    VX_CHECK(format.use_24_hour_clock);

    set_variables("xx_NOT_INSTALLED", "", "", "");
    VX_CHECK(!locale::get_format(format));
}

#endif

// To compare with the settings of the user. Before the tests, because they change them.
static void print_info()
{
    VX_MESSAGE("Preferred:  %s", narrow(get_preferred()).c_str());

    locale::format_info format;
    if (!locale::get_format(format))
    {
        VX_MESSAGE("Format:     not available");
        return;
    }

    const char* const orders[] = { "month day year", "day month year", "year month day" };
    VX_MESSAGE("Decimal:    '%s'", narrow(format.decimal_separator).c_str());
    VX_MESSAGE("Group:      '%s'", narrow(format.group_separator).c_str());
    VX_MESSAGE("Date:       %s", orders[static_cast<int>(format.date)]);
    VX_MESSAGE("Clock:      %s", format.use_24_hour_clock ? "24 hours" : "12 hours");
}

int main()
{
    print_info();
    return VX_RUN_TESTS();
}
