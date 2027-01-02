#include <cstring>
#include <string>

#include "vertex/base/time/datetime.hpp"
#include "vertex_test/test.hpp"

using namespace vx;
using time::datetime;
using time::month;
using time::weekday;

namespace {

std::string to_string(const datetime& d)
{
    char out[datetime::iso8601_max_size];
    const auto n = d.to_string(out);
    return n ? std::string(out, n.value()) : "error";
}

bool same_fields(const datetime& a, const datetime& b)
{
    return a.year == b.year && a.month == b.month && a.day == b.day &&
        a.hour == b.hour && a.minute == b.minute && a.second == b.second &&
        a.nanosecond == b.nanosecond && a.utc_offset_seconds == b.utc_offset_seconds;
}

} // namespace

//=============================================================================
// calendar
//=============================================================================

// Every day of every valid year, against a calendar that only counts.
VX_TEST_CASE(test_every_day)
{
    constexpr int32_t lengths[] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };

    int32_t days = -719528; // 0000-01-01
    int32_t week = 6;       // a Saturday

    for (int32_t y = 0; y <= 9999; ++y)
    {
        const bool leap = (y % 4 == 0 && y % 100 != 0) || y % 400 == 0;
        int32_t day_of_year = 0;

        VX_CHECK(time::is_leap_year(y) == leap);
        VX_CHECK(time::get_days_in_year(y) == (leap ? 366 : 365));

        for (int32_t m = 1; m <= 12; ++m)
        {
            const int32_t length = lengths[m - 1] + (m == 2 && leap);
            VX_CHECK(time::get_days_in_month(y, static_cast<month>(m)) == length);

            for (int32_t d = 1; d <= length; ++d)
            {
                const time::detail::civil c = time::detail::civil_from_days(days);

                VX_CHECK(time::detail::civil_to_days(y, m, d) == days);
                VX_CHECK(c.year == y && c.month == static_cast<uint32_t>(m) && c.day == static_cast<uint32_t>(d));
                VX_CHECK(static_cast<int32_t>(time::get_day_of_week(y, static_cast<month>(m), d)) == week);
                VX_CHECK(time::get_day_of_year(y, static_cast<month>(m), d) == day_of_year);

                ++days;
                ++day_of_year;
                week = (week + 1) % 7;
            }

            VX_CHECK(!datetime(y, m, length + 1).is_valid());
        }
    }
}

VX_TEST_CASE(test_known_dates)
{
    VX_STATIC_CHECK(time::is_leap_year(2000));
    VX_STATIC_CHECK(!time::is_leap_year(1900));
    VX_STATIC_CHECK(time::get_days_in_month(2024, month::february) == 29);
    VX_STATIC_CHECK(time::get_day_of_year(2024, month::december, 31) == 365);
    VX_STATIC_CHECK(time::get_day_of_week(2023, month::september, 15) == weekday::friday);
    VX_STATIC_CHECK(datetime(1970, 1, 1).get_weekday() == weekday::thursday);
}

//=============================================================================
// is_valid
//=============================================================================

VX_TEST_CASE(test_find_invalid_field)
{
    using field = datetime::field;

    VX_STATIC_CHECK(datetime(2023, 3, 15, 12, 30, 45, 500000000).is_valid());
    VX_STATIC_CHECK(datetime(0, 1, 1).is_valid());
    VX_STATIC_CHECK(datetime(9999, 12, 31, 23, 59, 59, 999999999, 50400).is_valid());

    VX_CHECK(datetime(-1, 1, 1).find_invalid_field() == field::year);
    VX_CHECK(datetime(10000, 1, 1).find_invalid_field() == field::year);
    VX_CHECK(datetime(2023, 0, 1).find_invalid_field() == field::month);
    VX_CHECK(datetime(2023, 13, 1).find_invalid_field() == field::month);
    VX_CHECK(datetime(2023, 2, 0).find_invalid_field() == field::day);
    VX_CHECK(datetime(2023, 2, 29).find_invalid_field() == field::day);
    VX_CHECK(datetime(2023, 2, 1, 24).find_invalid_field() == field::hour);
    VX_CHECK(datetime(2023, 2, 1, 0, 60).find_invalid_field() == field::minute);
    VX_CHECK(datetime(2023, 2, 1, 0, 0, 60).find_invalid_field() == field::second);
    VX_CHECK(datetime(2023, 2, 1, 0, 0, 0, 1000000000).find_invalid_field() == field::nanosecond);
    VX_CHECK(datetime(2023, 2, 1, 0, 0, 0, 0, -43201).find_invalid_field() == field::utc_offset);
    VX_CHECK(datetime(2023, 2, 1, 0, 0, 0, 0, 50401).find_invalid_field() == field::utc_offset);
}

//=============================================================================
// utc
//=============================================================================

VX_TEST_CASE(test_to_utc)
{
    const auto check = [](const datetime& d, const datetime& expected)
    {
        return same_fields(d.to_utc(), expected) && d == expected;
    };

    const datetime d(2023, 3, 15, 12, 30, 45, 123456789);
    VX_CHECK(check(d, d));

    VX_CHECK(check({ 2023, 3, 15, 12, 30, 45, 7, 19800 }, { 2023, 3, 15, 7, 0, 45, 7 }));
    VX_CHECK(check({ 2023, 3, 15, 12, 30, 45, 7, -25200 }, { 2023, 3, 15, 19, 30, 45, 7 }));
    VX_CHECK(check({ 2023, 3, 15, 12, 30, 45, 7, -43200 }, { 2023, 3, 16, 0, 30, 45, 7 }));
    VX_CHECK(check({ 2023, 3, 15, 12, 30, 45, 7, 50400 }, { 2023, 3, 14, 22, 30, 45, 7 }));

    // over the end of a year, a leap day and the epoch
    VX_CHECK(check({ 2024, 1, 1, 0, 0, 0, 0, 3600 }, { 2023, 12, 31, 23, 0, 0 }));
    VX_CHECK(check({ 2024, 3, 1, 0, 0, 0, 0, 1 }, { 2024, 2, 29, 23, 59, 59 }));
    VX_CHECK(check({ 1969, 12, 31, 23, 59, 59, 9, -3600 }, { 1970, 1, 1, 0, 59, 59, 9 }));
    VX_CHECK(check({ 1, 1, 1, 0, 0, 0, 0, 3600 }, { 0, 12, 31, 23, 0, 0 }));

    VX_STATIC_CHECK(datetime(2024, 1, 1, 0, 0, 0, 0, 3600).to_utc().year == 2023);
}

VX_TEST_CASE(test_compare)
{
    VX_CHECK(datetime(2023, 3, 15, 12, 0, 0, 0, 3600) == datetime(2023, 3, 15, 11, 0, 0));
    VX_CHECK(datetime(2023, 3, 15, 12, 0, 0, 1) != datetime(2023, 3, 15, 12, 0, 0, 2));
    VX_CHECK(datetime(2023, 3, 15, 12, 0, 1) != datetime(2023, 3, 15, 12, 0, 0));

    // 2^64 nanoseconds apart, and outside of the range of time_point
    VX_CHECK(datetime(1700, 1, 1) != datetime(2284, 7, 21, 23, 34, 33, 709551616));
    VX_CHECK(datetime(1, 1, 1) != datetime(9999, 12, 31));
    VX_STATIC_CHECK(datetime(9999, 12, 31) == datetime(9999, 12, 31));
}

VX_TEST_CASE(test_to_time_point)
{
    // https://www.epochconverter.com/
    const auto ns = [](const datetime& d)
    { return d.to_time_point().time_since_epoch().as_nanoseconds(); };

    VX_CHECK(ns({ 1970, 1, 1 }) == 0);
    VX_CHECK(ns({ 1969, 12, 31, 23, 59, 59 }) == -1000000000);
    VX_CHECK(ns({ 2023, 3, 15, 12, 30, 45, 123456789, 3600 }) == 1678879845123456789);

    // the first and last whole second of a time_point
    VX_CHECK(ns({ 1677, 9, 21, 0, 12, 44 }) == -9223372036000000000);
    VX_CHECK(ns({ 2262, 4, 11, 23, 47, 15, 999999999 }) == 9223372035999999999);
}

//=============================================================================
// strings
//=============================================================================

VX_TEST_CASE(test_to_string)
{
    VX_CHECK(to_string({ 2023, 3, 15, 12, 30, 45, 123456789 }) == "2023-03-15T12:30:45Z");
    VX_CHECK(to_string({ 1969, 12, 31, 23, 59, 59 }) == "1969-12-31T23:59:59Z");
    VX_CHECK(to_string({ 0, 1, 1 }) == "0000-01-01T00:00:00Z");
    VX_CHECK(to_string({ 9999, 12, 31, 23, 59, 59 }) == "9999-12-31T23:59:59Z");
    VX_CHECK(to_string({ 7, 8, 9, 1, 2, 3 }) == "0007-08-09T01:02:03Z");

    VX_CHECK(to_string({ 2023, 3, 15, 12, 30, 45, 0, 19800 }) == "2023-03-15T12:30:45+05:30");
    VX_CHECK(to_string({ 2023, 3, 15, 12, 30, 45, 0, -1800 }) == "2023-03-15T12:30:45-00:30");
    VX_CHECK(to_string({ 2023, 3, 15, 12, 30, 45, 0, -43200 }) == "2023-03-15T12:30:45-12:00");
    VX_CHECK(to_string({ 2023, 3, 15, 12, 30, 45, 0, 50400 }) == "2023-03-15T12:30:45+14:00");
}

VX_TEST_CASE(test_to_string_size)
{
    const datetime utc(2023, 3, 15, 12, 30, 45);
    const datetime local(2023, 3, 15, 12, 30, 45, 0, 3600);
    char out[32];

    std::memset(out, '#', sizeof(out));
    VX_CHECK(utc.to_string(out, 19).error() == err::size_error);
    VX_CHECK(local.to_string(out, 24).error() == err::size_error);
    VX_CHECK(out[0] == '#');

    VX_CHECK(utc.to_string(out, 20).value() == 20);
    VX_CHECK(out[20] == '#'); // no terminator
    VX_CHECK(local.to_string(out, 25).value() == 25);
    VX_CHECK(out[25] == '#');

    char16_t wide[25];
    VX_CHECK(local.to_string(wide).value() == 25);
    VX_CHECK(std::u16string(wide, 25) == u"2023-03-15T12:30:45+01:00");
}

VX_TEST_CASE(test_names)
{
    VX_CHECK(std::string(time::weekday_to_string(weekday::sunday)) == "Sunday");
    VX_CHECK(std::string(time::weekday_to_string(weekday::saturday)) == "Saturday");
    VX_CHECK(std::string(time::month_to_string(month::january)) == "January");
    VX_CHECK(std::string(time::month_to_string(month::december)) == "December");
    VX_STATIC_CHECK(time::month_to_string(month::may)[0] == 'M');
}

VX_TEST_CASE(test_from_time_point)
{
    using namespace vx::time;

    struct
    {
        int64_t ns;
        datetime expected;
    } const tests[] = {
        { 0, { 1970, 1, 1 } },
        { 1, { 1970, 1, 1, 0, 0, 0, 1 } },
        { -1, { 1969, 12, 31, 23, 59, 59, 999999999 } },
        { -1000000000, { 1969, 12, 31, 23, 59, 59 } },
        { -86400000000000, { 1969, 12, 31 } },
        { 951782400000000000, { 2000, 2, 29 } },
        { 1709210096123456789, { 2024, 2, 29, 12, 34, 56, 123456789 } },
        { 4107542400000000000, { 2100, 3, 1 } }, // not a leap year
        { INT64_MAX, { 2262, 4, 11, 23, 47, 16, 854775807 } },
        { INT64_MIN, { 1677, 9, 21, 0, 12, 43, 145224192 } },
    };

    for (const auto& t : tests)
    {
        const datetime d = to_utc(time_point(nanoseconds(t.ns)));
        VX_CHECK(d.is_valid() && d.utc_offset_seconds == 0);
        VX_CHECK(d.year == t.expected.year && d.month == t.expected.month && d.day == t.expected.day);
        VX_CHECK(d.hour == t.expected.hour && d.minute == t.expected.minute && d.second == t.expected.second);
        VX_CHECK(d.nanosecond == t.expected.nanosecond);
    }

    // and back. The step is a prime number of nanoseconds, a bit over 11 days.
    for (int64_t ns = -9000000000000000000; ns < 9000000000000000000; ns += 1000000000000037)
    {
        const time_point p{ nanoseconds(ns) };
        VX_CHECK(to_utc(p).to_time_point() == p);
    }

    static_assert(to_utc(time_point(seconds(86400))).day == 2, "");
}

int main(int argc, char** argv)
{
    return VX_RUN_TESTS(argc, argv);
}
