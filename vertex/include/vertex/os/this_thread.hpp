#pragma once

#include "vertex/config/export.hpp"
#include "vertex/os/thread_id.hpp"

namespace vx {
namespace os {
namespace this_thread {

VX_API thread_id get_id() noexcept;

} // namespace this_thread
} // namespace os
} // namespace vx
