#pragma once

#include "vertex/config/export.hpp"
#include "vertex/os/handle.hpp"
#include "vertex/os/error_info.hpp"

namespace vx {
namespace os {

struct pipe_handles
{
    native_handle read = invalid_handle();
    native_handle write = invalid_handle();
};

// both ends are non-inheritable
VX_API success_info create_pipe(pipe_handles& p);

} // namespace os
} // namespace vx
