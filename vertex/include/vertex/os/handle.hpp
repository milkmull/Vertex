#pragma once

#include "vertex/base/types.hpp"
#include "vertex/config/export.hpp"
#include "vertex/config/os.hpp"

namespace vx {
namespace os {

#if defined(VX_OS_WINDOWS)

using native_handle = void*;

#else

using native_handle = int;

#endif

inline native_handle invalid_handle() noexcept
{
#if defined(VX_OS_WINDOWS)

    return (native_handle)(intptr_t)(-1);

#else

    return -1;

#endif
}

inline bool is_valid_handle(native_handle h) noexcept
{
#if defined(VX_OS_WINDOWS)
    return h != nullptr && h != invalid_handle();
#else
    return h >= 0;
#endif
}

inline void initialize_handle(native_handle& h) noexcept
{
    h = invalid_handle();
}

VX_API void close_handle(native_handle h) noexcept;

} // namespace os
} // namespace vx
