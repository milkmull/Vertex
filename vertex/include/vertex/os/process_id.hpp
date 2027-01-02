#pragma once

#include "vertex/base/types.hpp"

namespace vx {
namespace os {

using process_id = uint32_t;

// Never the id of a child process: 0 is the scheduler on Unix, and idle time on Windows.
constexpr process_id invalid_process_id = process_id{ 0 };

inline bool is_valid_process_id(process_id id) noexcept
{
    return id != invalid_process_id;
}

} // namespace os
} // namespace vx
