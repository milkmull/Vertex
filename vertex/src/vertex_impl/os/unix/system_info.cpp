#include "vertex/os/system_info.hpp"
#include "vertex/base/string/character.hpp"
#include "vertex_impl/os/failure.hpp"

#include <sys/utsname.h>
#include <unistd.h>

namespace vx {
namespace os {

success_info get_version(version& out)
{
    out = version{};

    struct utsname u{};
    if (::uname(&u) < 0)
    {
        return fail();
    }

    // e.g. "5.15.0-105-generic". Not every system has three parts.
    uint32_t* const parts[] = { &out.major, &out.minor, &out.patch };
    const char* p = u.release;

    for (uint32_t* part : parts)
    {
        if (!str::is_digit(*p))
        {
            break;
        }

        for (; str::is_digit(*p); ++p)
        {
            *part = *part * 10 + static_cast<uint32_t>(*p - '0');
        }

        if (*p == '.')
        {
            ++p;
        }
        else
        {
            break;
        }
    }

    return p != u.release ? success_info{} : success_info(err::invalid_data);
}

uint32_t get_processor_count() noexcept
{
    const long count = ::sysconf(_SC_NPROCESSORS_ONLN);
    return count > 0 ? static_cast<uint32_t>(count) : 1;
}

size_t get_page_size() noexcept
{
    const long size = ::sysconf(_SC_PAGESIZE);
    return size > 0 ? static_cast<size_t>(size) : 4096;
}

} // namespace os
} // namespace vx
