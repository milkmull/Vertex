#pragma once

#include "vertex/base/error/assert.hpp"
#include "vertex/base/error/error_code.hpp"
#include "vertex/base/error/expected.hpp"
#include "vertex/base/requires.hpp"
#include "vertex/base/traits/is_character.hpp"
#include "vertex/base/types.hpp"
#include "vertex/base/hash.hpp"
#include "vertex/base/time/duration.hpp"
#include "vertex/base/time/time_point.hpp"

namespace vx {
namespace time {

//=============================================================================
// helpers
//=============================================================================

namespace detail {

struct civil
{
    int32_t year;
    uint32_t month;
    uint32_t day;
};

// The calendar starts on March 1 here, so that the leap day is the last day of a year.
// Months are [3, 14], and January and February belong to the year before.

// Days since March 1, [0, 365]
constexpr int32_t day_of_year(int32_t month, int32_t day) noexcept
{
    return (979 * (month > 2 ? month : month + 12) - 2919) / 32 + day - 1;
}

// Years are shifted by this to make them positive. It is a multiple of 400, after which
// the calendar repeats, and covers every year that fits into 16 bits.
constexpr int32_t year_shift = 400 * 82;
constexpr int32_t day_shift = 146097 * 82 + 719468; // from there to 1970-01-01

// Neri and Schneider, "Euclidean affine functions and their application to calendar
// algorithms". Divides by constants only once per step, and multiplies for the rest.
// https://onlinelibrary.wiley.com/doi/full/10.1002/spe.3172

constexpr int32_t civil_to_days(int32_t year, int32_t month, int32_t day) noexcept
{
    const uint32_t y = static_cast<uint32_t>(year + year_shift - (month <= 2));
    const uint32_t century = y / 100;
    const uint32_t days = 1461 * y / 4 - century + century / 4;

    return static_cast<int32_t>(days) + day_of_year(month, day) - day_shift;
}

constexpr civil civil_from_days(int32_t days) noexcept
{
    // century, and the day in it
    const uint32_t n1 = 4 * static_cast<uint32_t>(days + day_shift) + 3;
    const uint32_t century = n1 / 146097;
    const uint32_t n2 = (n1 % 146097) | 3;

    // year, and the day in it
    const uint64_t p2 = static_cast<uint64_t>(2939745) * n2;
    const uint32_t year = 100 * century + static_cast<uint32_t>(p2 >> 32);
    const uint32_t doy = static_cast<uint32_t>(p2) / 2939745 / 4;

    // month, and the day in it
    const uint32_t n3 = 2141 * doy + 197913;
    const uint32_t month = n3 >> 16;
    const uint32_t day = (n3 & 0xFFFF) / 2141;

    const bool next_year = doy >= 306; // January and February
    return civil{ static_cast<int32_t>(year) - year_shift + next_year, next_year ? month - 12 : month, day + 1 };
}

// Outside of the functions that use them, so that they are never built on the stack
inline constexpr uint8_t days_in_month[] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };

inline constexpr const char* weekday_names[] = {
    "Sunday",
    "Monday",
    "Tuesday",
    "Wednesday",
    "Thursday",
    "Friday",
    "Saturday"
};

inline constexpr const char* month_names[] = {
    "January",
    "February",
    "March",
    "April",
    "May",
    "June",
    "July",
    "August",
    "September",
    "October",
    "November",
    "December"
};

// Writes two digits, for a value below 100
template <typename C>
constexpr C* write_2(C* p, uint32_t value) noexcept
{
    const uint32_t tens = value / 10;
    p[0] = static_cast<C>('0' + tens);
    p[1] = static_cast<C>('0' + (value - 10 * tens));
    return p + 2;
}

} // namespace detail

//=============================================================================
// datetime enums
//=============================================================================

enum class weekday : int32_t
{
    sunday = 0,
    monday = 1,
    tuesday = 2,
    wednesday = 3,
    thursday = 4,
    friday = 5,
    saturday = 6
};

enum class month : int32_t
{
    january = 1,
    february = 2,
    march = 3,
    april = 4,
    may = 5,
    june = 6,
    july = 7,
    august = 8,
    september = 9,
    october = 10,
    november = 11,
    december = 12
};

// https://docs.godotengine.org/en/stable/classes/class_time.html

//=============================================================================
// Date Helpers
//=============================================================================

constexpr bool is_leap_year(int32_t year) noexcept
{
    // A year is a leap year if it is...
    // divisible by 4...
    // but not divisible by 100...
    // unless it is also divisible by 400
    //
    // Given the first, a multiple of 25 is one of 100, and a multiple of 16 is one of 400.
    return (year & 3) == 0 && (year % 25 != 0 || (year & 15) == 0);
}

constexpr int32_t get_days_in_year(int32_t year) noexcept
{
    return is_leap_year(year) ? 366 : 365;
}

constexpr int32_t get_days_in_month(int32_t year, month month) noexcept
{
    const int32_t days = detail::days_in_month[static_cast<int32_t>(month) - 1];
    return (month == month::february) ? (days + is_leap_year(year)) : days;
}

// Days since January 1, [0, 365]
constexpr int32_t get_day_of_year(int32_t year, month month, int32_t day) noexcept
{
    const int32_t doy = static_cast<int32_t>(detail::day_of_year(static_cast<int32_t>(month), day));
    // The algorithm considers March 1 to be the first day of the year, so we offset by Jan + Feb days
    return (doy > 305) ? (doy - 306) : (doy + 59 + static_cast<int32_t>(is_leap_year(year)));
}

constexpr weekday get_day_of_week(int32_t year, month month, int32_t day) noexcept
{
    const int32_t days = detail::civil_to_days(year, static_cast<int32_t>(month), day);
    // 1970-01-01 is a Thursday. The multiple of 7 makes it positive.
    return static_cast<weekday>(static_cast<uint32_t>(days + 4 + 7 * 2000000) % 7);
}

//=============================================================================
// datetime
//=============================================================================

struct datetime_fields
{
    int32_t year = 0;               // year
    int32_t month = 1;              // month [1-12]
    int32_t day = 1;                // day [1-31]
    int32_t hour = 0;               // hour [0-23]
    int32_t minute = 0;             // minute [0-59]
    int32_t second = 0;             // second [0-59] leap seconds not supported
    int32_t nanosecond = 0;         // nanosecond [0-999999999]
    int32_t utc_offset_seconds = 0; // seconds east of utc [-43200-50400]
};

// https://en.cppreference.com/w/cpp/chrono/c/tm

struct datetime : datetime_fields
{
    constexpr datetime() noexcept = default;

    constexpr datetime(const datetime_fields& f) noexcept
        : datetime_fields(f)
    {}

    constexpr datetime(int32_t y, int32_t mo, int32_t d, int32_t h = 0, int32_t mi = 0, int32_t s = 0, int32_t ns = 0, int32_t utc_off = 0) noexcept
        : datetime_fields{ y, mo, d, h, mi, s, ns, utc_off }
    {}

    constexpr time::month get_month() const noexcept
    {
        return static_cast<time::month>(month);
    }

    constexpr time::weekday get_weekday() const noexcept
    {
        return get_day_of_week(year, get_month(), day);
    }

    enum class field
    {
        none,
        year,
        month,
        day,
        hour,
        minute,
        second,
        nanosecond,
        utc_offset
    };

    constexpr field find_invalid_field() const noexcept
    {
        if (year < 0 || year > 9999)
        {
            return field::year;
        }
        if (month < 1 || month > 12)
        {
            return field::month;
        }
        if (day < 1 || day > get_days_in_month(year, get_month()))
        {
            return field::day;
        }
        if (hour < 0 || hour > 23)
        {
            return field::hour;
        }
        if (minute < 0 || minute > 59)
        {
            return field::minute;
        }
        if (second < 0 || second > 59) // leap second not supported
        {
            return field::second;
        }
        if (nanosecond < 0 || nanosecond > 999999999)
        {
            return field::nanosecond;
        }
        if (utc_offset_seconds < -43200 || utc_offset_seconds > 50400)
        {
            return field::utc_offset;
        }

        return field::none;
    }

    constexpr bool is_valid() const noexcept
    {
        return find_invalid_field() == field::none;
    }

    // "YYYY-MM-DDTHH:MM:SSZ" = 20 characters
    static constexpr size_t iso8601_utc_size = 20;
    // "YYYY-MM-DDTHH:MM:SS+HH:MM" = 25 characters (no null terminator)
    static constexpr size_t iso8601_max_size = 25;

    // https://en.wikipedia.org/wiki/ISO_8601
    // https://dateutil.readthedocs.io/en/stable/parser.html#dateutil.parser.isoparse

    template <typename C, VX_REQUIRES(traits::is_char<C>::value)>
    expected<size_t, error> to_string(C* out, size_t out_size) const noexcept
    {
        VX_ASSERT(is_valid());

        const bool is_utc = (utc_offset_seconds == 0);
        if (out_size < (is_utc ? iso8601_utc_size : iso8601_max_size))
        {
            return make_unexpected(error(err::size_error));
        }

        // is_valid() guarantees every field fits its width below
        C* p = out;

        p = detail::write_2(p, static_cast<uint32_t>(year) / 100);
        p = detail::write_2(p, static_cast<uint32_t>(year) % 100);
        *p++ = static_cast<C>('-');
        p = detail::write_2(p, static_cast<uint32_t>(month));
        *p++ = static_cast<C>('-');
        p = detail::write_2(p, static_cast<uint32_t>(day));
        *p++ = static_cast<C>('T');
        p = detail::write_2(p, static_cast<uint32_t>(hour));
        *p++ = static_cast<C>(':');
        p = detail::write_2(p, static_cast<uint32_t>(minute));
        *p++ = static_cast<C>(':');
        p = detail::write_2(p, static_cast<uint32_t>(second));

        if (is_utc)
        {
            *p++ = static_cast<C>('Z');
        }
        else
        {
            // is_valid() guarantees the offset is within [-12:00, +14:00]
            const int32_t abs_offset = (utc_offset_seconds < 0) ? -utc_offset_seconds : utc_offset_seconds;

            *p++ = static_cast<C>((utc_offset_seconds < 0) ? '-' : '+');
            p = detail::write_2(p, static_cast<uint32_t>(abs_offset / seconds_per_hour));
            *p++ = static_cast<C>(':');
            p = detail::write_2(p, static_cast<uint32_t>((abs_offset % seconds_per_hour) / seconds_per_minute));
        }

        return static_cast<size_t>(p - out);
    }

    template <size_t N, typename C, VX_REQUIRES(traits::is_char<C>::value)>
    expected<size_t, error> to_string(C (&out)[N]) const noexcept
    {
        return to_string(out, N);
    }

    constexpr datetime to_utc() const noexcept;

    // A time_point can only hold the years 1678 to 2261. What is outside of that overflows.
    constexpr time_point to_time_point() const noexcept
    {
        const int64_t total_seconds = utc_seconds();
        VX_ASSERT(-9223372036 <= total_seconds && total_seconds < 9223372036);

        return time_point(seconds(total_seconds) + nanoseconds(nanosecond));
    }

    // The same instant, also if the utc offsets are different
    constexpr bool operator==(const datetime& rhs) const noexcept
    {
        // not through time_point, whose range is smaller
        return utc_seconds() == rhs.utc_seconds() && nanosecond == rhs.nanosecond;
    }

    constexpr bool operator!=(const datetime& rhs) const noexcept
    {
        return !(*this == rhs);
    }

private:

    friend struct hash<datetime>;

    // Seconds from the Unix epoch to this, in utc
    constexpr int64_t utc_seconds() const noexcept
    {
        const int64_t days = detail::civil_to_days(year, month, day);

        return days * seconds_per_day +
            hour * seconds_per_hour +
            minute * seconds_per_minute +
            second - utc_offset_seconds;
    }
};

namespace detail {

// From the seconds since the Unix epoch
constexpr datetime utc_from_seconds(int64_t seconds, int32_t nanosecond) noexcept
{
    int32_t days = static_cast<int32_t>(seconds / seconds_per_day);
    int32_t rest = static_cast<int32_t>(seconds % seconds_per_day);
    if (rest < 0)
    {
        --days;
        rest += static_cast<int32_t>(seconds_per_day);
    }

    const civil date = civil_from_days(days);
    const int32_t minutes = rest / 60;

    return datetime(
        date.year,
        static_cast<int32_t>(date.month),
        static_cast<int32_t>(date.day),
        minutes / 60,
        minutes % 60,
        rest % 60,
        nanosecond);
}

} // namespace detail

constexpr datetime datetime::to_utc() const noexcept
{
    return detail::utc_from_seconds(utc_seconds(), nanosecond);
}

//=============================================================================
// conversion from time_point
//=============================================================================

// For the local time, which depends on the time zone of the system, see std/time/time.hpp
constexpr datetime to_utc(const time_point& t) noexcept
{
    const int64_t total = t.time_since_epoch().as_nanoseconds();

    // round down, also before 1970
    int64_t seconds = total / nanoseconds_per_second;
    int64_t ns = total % nanoseconds_per_second;
    if (ns < 0)
    {
        ns += nanoseconds_per_second;
        --seconds;
    }

    return detail::utc_from_seconds(seconds, static_cast<int32_t>(ns));
}

//=============================================================================
// String Helpers
//=============================================================================

constexpr const char* weekday_to_string(weekday weekday) noexcept
{
    return detail::weekday_names[static_cast<int>(weekday)];
}

constexpr const char* month_to_string(month month) noexcept
{
    return detail::month_names[static_cast<int>(month) - 1];
}

} // namespace time
//=============================================================================
// hashing
//=============================================================================

// like operator==: the same instant has the same hash, whatever the utc offset is
template <>
struct hash<time::datetime>
{
    using is_avalanching = void;

    hash_t operator()(const time::datetime& dt) const noexcept
    {
        return hashing::hash_values(dt.utc_seconds(), dt.nanosecond);
    }
};

} // namespace vx
