#pragma once

#include "vertex/base/types.hpp"
#include "vertex/config/export.hpp"
#include "vertex/config/os.hpp"
#include "vertex/os/error_info.hpp"

namespace vx {
namespace os {

/**
 * @brief Returns the name of the operating system.
 *
 * This function returns a string representing the name of the operating system
 * based on the pre-defined OS macros. These macros are typically defined at
 * compile time, depending on the platform.
 *
 * Possible return values:
 * - "Cygwin" for Cygwin
 * - "Linux" for Linux-based systems
 * - "iOS" for iOS
 * - "Mac OS" for macOS
 * - "BSD" for various BSD flavors (e.g., FreeBSD, OpenBSD, NetBSD)
 * - "Windows" for Windows-based systems
 * - "Dummy" if no recognized OS macro is defined
 *
 * @return The name of the operating system.
 */
constexpr const char* get_name() noexcept
{
#if defined(VX_OS_CYGWIN)
    return "Cygwin";
#elif defined(VX_OS_LINUX)
    return "Linux";
#elif defined(VX_OS_IOS)
    return "iOS";
#elif defined(VX_OS_MACOS)
    return "Mac OS";
#elif defined(VX_OS_BSD_BSDI)
    return "BSDi BSD/OS";
#elif defined(VX_OS_BSD_DRAGONFLY)
    return "DragonFly BSD";
#elif defined(VX_OS_BSD_FREE)
    return "Free BSD";
#elif defined(VX_OS_BSD_NET)
    return "NetBSD";
#elif defined(VX_OS_BSD_OPEN)
    return "OpenBSD";
#elif defined(VX_OS_BSD)
    return "BSD";
#elif defined(VX_OS_WINDOWS)
    return "Windows";
#else
    return "Dummy";
#endif
}

struct version
{
    uint32_t major;
    uint32_t minor;
    uint32_t patch;
};

// The version of the kernel, which is not the version of the distribution. On Windows,
// patch is the build number.
VX_API success_info get_version(version& out);

// The number of logical processors. At least 1.
VX_API uint32_t get_processor_count() noexcept;

// The size in bytes of a page of memory. Always a power of two.
VX_API size_t get_page_size() noexcept;

} // namespace os
} // namespace vx
