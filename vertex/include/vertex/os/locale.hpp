#pragma once

#include "vertex/config/export.hpp"
#include "vertex/core/types.hpp"
#include "vertex/os/error_info.hpp"
#include "vertex/os/native_string.hpp"

namespace vx {
namespace os {
namespace locale {

struct locale_info
{
    native_char language[4]; // "en", "zh", "fil"
    native_char script[5];   // "Hant", often empty
    native_char region[4];   // "US", "419", may be empty
};

// Fills up to capacity entries, most preferred first. count is the number written.
VX_API success_info get_preferred(locale_info* out, size_t capacity, size_t& count);

enum class date_order
{
    mdy,
    dmy,
    ymd
};

struct format_info
{
    native_char decimal_separator[8];
    native_char group_separator[8];
    date_order date;
    bool use_24_hour_clock;
};

VX_API success_info get_format(format_info& out);

} // namespace locale
} // namespace os
} // namespace vx
