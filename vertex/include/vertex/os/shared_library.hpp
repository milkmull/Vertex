#pragma once

#include "vertex/config/export.hpp"
#include "vertex/config/os.hpp"
#include "vertex/os/error_info.hpp"
#include "vertex/os/native_string.hpp"

namespace vx {
namespace os {
namespace shared_library {

//=============================================================================
// platform
//=============================================================================

constexpr const char* suffix() noexcept
{
#if defined(VX_OS_WINDOWS)
    return ".dll";
#elif defined(VX_OS_APPLE)
    return ".dylib";
#else
    return ".so";
#endif
}

//=============================================================================
// types
//=============================================================================

using native_handle = void*;
using native_symbol = void*;

//=============================================================================
// api
//=============================================================================

inline native_handle invalid_handle() noexcept
{
    return nullptr;
}

inline bool is_valid_handle(native_handle h) noexcept
{
    return h != invalid_handle();
}

inline void initialize_handle(native_handle& h) noexcept
{
    h = invalid_handle();
}

VX_API success_info load(native_handle& h, native_cstring lib);
VX_API void free(native_handle h);
VX_API native_symbol get_symbol(native_handle h, const char* symbol_name);

} // namespace shared_library
} // namespace os
} // namespace vx
