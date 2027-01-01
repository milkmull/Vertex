// Speed of vx::time::datetime. Build in Release.
//
//     libc  the closest function of the C library, where there is one
//     vx    vx::time::datetime
//
// On 4096 random dates between 1900 and 2100. Every loop is its own function.

#include <cstddef>
#include <cstdint>
#include <ctime>
#include <iostream>
#include <string>
#include <vector>

#include "vertex/config/attributes.hpp"
#include "vertex/core/time/datetime.hpp"
#include "vertex_test/profiler.hpp"

namespace {

using vx::time::datetime;

constexpr size_t COUNT = 4096;

uint32_t next_random(uint32_t& s)
{
    s ^= s << 13;
    s ^= s >> 17;
    s ^= s << 5;
    return s;
}

std::vector<datetime> make_dates(bool utc)
{
    uint32_t s = 0x9E3779B9u;
    std::vector<datetime> r;

    for (size_t i = 0; i < COUNT; ++i)
    {
        datetime d;
        d.year = static_cast<int32_t>(1900 + next_random(s) % 200);
        d.month = static_cast<int32_t>(1 + next_random(s) % 12);
        d.day = static_cast<int32_t>(1 + next_random(s) % static_cast<uint32_t>(vx::time::get_days_in_month(d.year, d.get_month())));
        d.hour = static_cast<int32_t>(next_random(s) % 24);
        d.minute = static_cast<int32_t>(next_random(s) % 60);
        d.second = static_cast<int32_t>(next_random(s) % 60);
        d.nanosecond = static_cast<int32_t>(next_random(s) % 1000000000);
        d.utc_offset_seconds = utc ? 0 : (static_cast<int32_t>(next_random(s) % 27) - 12) * 3600;
        r.push_back(d);
    }

    return r;
}

//=============================================================================
// libc
//=============================================================================

std::tm to_tm(const datetime& d)
{
    std::tm t{};
    t.tm_year = d.year - 1900;
    t.tm_mon = d.month - 1;
    t.tm_mday = d.day;
    t.tm_hour = d.hour;
    t.tm_min = d.minute;
    t.tm_sec = d.second;
    return t;
}

int64_t libc_seconds(std::tm t)
{
#if defined(_WIN32)
    return _mkgmtime64(&t);
#else
    return timegm(&t);
#endif
}

std::tm libc_utc(int64_t seconds)
{
    std::tm t{};
#if defined(_WIN32)
    _gmtime64_s(&t, &seconds);
#else
    const std::time_t s = static_cast<std::time_t>(seconds);
    gmtime_r(&s, &t);
#endif
    return t;
}

VX_NO_INLINE int64_t libc_to_seconds_loop(const std::vector<std::tm>& v)
{
    int64_t sum = 0;
    for (const std::tm& t : v)
    {
        sum += libc_seconds(t);
    }
    return sum;
}

VX_NO_INLINE int64_t libc_to_utc_loop(const std::vector<int64_t>& v)
{
    int64_t sum = 0;
    for (const int64_t s : v)
    {
        const std::tm t = libc_utc(s);
        sum += t.tm_year + t.tm_mon + t.tm_mday + t.tm_hour + t.tm_min + t.tm_sec;
    }
    return sum;
}

VX_NO_INLINE size_t libc_to_string_loop(const std::vector<std::tm>& v, char* out)
{
    size_t sum = 0;
    for (const std::tm& t : v)
    {
        sum += std::strftime(out, 32, "%Y-%m-%dT%H:%M:%SZ", &t) + static_cast<size_t>(out[9]);
    }
    return sum;
}

//=============================================================================
// vx
//=============================================================================

VX_NO_INLINE int64_t to_time_point_loop(const std::vector<datetime>& v)
{
    int64_t sum = 0;
    for (const datetime& d : v)
    {
        sum += d.to_time_point().time_since_epoch().as_nanoseconds() & 0xFFFF;
    }
    return sum;
}

VX_NO_INLINE int64_t to_utc_loop(const std::vector<datetime>& v)
{
    int64_t sum = 0;
    for (const datetime& d : v)
    {
        const datetime t = d.to_utc();
        sum += t.year + t.month + t.day + t.hour + t.minute + t.second;
    }
    return sum;
}

VX_NO_INLINE size_t to_string_loop(const std::vector<datetime>& v, char* out)
{
    size_t sum = 0;
    for (const datetime& d : v)
    {
        const auto n = d.to_string(out, 32);
        sum += n.value() + static_cast<size_t>(out[9]);
    }
    return sum;
}

VX_NO_INLINE int64_t weekday_loop(const std::vector<datetime>& v)
{
    int64_t sum = 0;
    for (const datetime& d : v)
    {
        sum += static_cast<int64_t>(d.get_weekday());
    }
    return sum;
}

VX_NO_INLINE int64_t day_of_year_loop(const std::vector<datetime>& v)
{
    int64_t sum = 0;
    for (const datetime& d : v)
    {
        sum += vx::time::get_day_of_year(d.year, d.get_month(), d.day);
    }
    return sum;
}

VX_NO_INLINE int64_t is_valid_loop(const std::vector<datetime>& v)
{
    int64_t sum = 0;
    for (const datetime& d : v)
    {
        sum += d.is_valid();
    }
    return sum;
}

VX_NO_INLINE int64_t days_in_month_loop(const std::vector<datetime>& v)
{
    int64_t sum = 0;
    for (const datetime& d : v)
    {
        sum += vx::time::get_days_in_month(d.year, d.get_month());
    }
    return sum;
}

VX_NO_INLINE int64_t equal_loop(const std::vector<datetime>& v)
{
    int64_t sum = 0;
    for (size_t i = 1; i < v.size(); ++i)
    {
        sum += v[i] == v[i - 1];
    }
    return sum;
}

VX_NO_INLINE int64_t month_name_loop(const std::vector<datetime>& v)
{
    int64_t sum = 0;
    for (const datetime& d : v)
    {
        sum += vx::time::month_to_string(d.get_month())[1];
    }
    return sum;
}

} // namespace

int main()
{
    vx::test::profiler prof;
    if (!prof.start("profile_datetime.csv"))
    {
        std::cerr << "could not open profile_datetime.csv\n";
        return 1;
    }

    const std::vector<datetime> utc = make_dates(true);
    const std::vector<datetime> local = make_dates(false);

    std::vector<std::tm> tms;
    std::vector<int64_t> seconds;
    for (const datetime& d : utc)
    {
        tms.push_back(to_tm(d));
        seconds.push_back(libc_seconds(tms.back()));
    }

    char out[32];
    constexpr size_t n = 200;

    prof.compare("to_time_point", n, "libc", [&](size_t)
        { return libc_to_seconds_loop(tms); }, "vx", [&](size_t)
        { return to_time_point_loop(utc); });
    prof.compare("to_utc", n, "libc", [&](size_t)
        { return libc_to_utc_loop(seconds); }, "vx", [&](size_t)
        { return to_utc_loop(local); });
    prof.compare("to_string, utc", n, "libc", [&](size_t)
        { return libc_to_string_loop(tms, out); }, "vx", [&](size_t)
        { return to_string_loop(utc, out); });

    prof.run("to_string, offset [vx]", n, [&](size_t)
        { return to_string_loop(local, out); });
    prof.run("get_weekday [vx]", n, [&](size_t)
        { return weekday_loop(utc); });
    prof.run("get_day_of_year [vx]", n, [&](size_t)
        { return day_of_year_loop(utc); });
    prof.run("is_valid [vx]", n, [&](size_t)
        { return is_valid_loop(local); });
    prof.run("get_days_in_month [vx]", n, [&](size_t)
        { return days_in_month_loop(utc); });
    prof.run("== [vx]", n, [&](size_t)
        { return equal_loop(local); });
    prof.run("month_to_string [vx]", n, [&](size_t)
        { return month_name_loop(utc); });

    prof.summary();
    std::cout << "Each case is " << COUNT << " dates.\n";
    return 0;
}
