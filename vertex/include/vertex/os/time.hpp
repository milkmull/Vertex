#pragma once

#include "vertex/config/export.hpp"
#include "vertex/config/os.hpp"
#include "vertex/base/time/datetime.hpp"
#include "vertex/base/time/duration.hpp"
#include "vertex/base/time/time_point.hpp"
#include "vertex/os/error_info.hpp"

namespace vx {
namespace os {

//=============================================================================
// Current Time
//=============================================================================

VX_API time::time_point system_time();

//=============================================================================
// Ticks
//=============================================================================

VX_API int64_t get_performance_counter();
VX_API int64_t get_performance_frequency();

//=============================================================================
// Sleep
//=============================================================================

VX_API void sleep(time::duration d);

//=============================================================================
// Local Time
//=============================================================================

// Uses the time zone of the system. For utc there is time::to_utc, which needs no system call.
VX_API success_info time_to_local(time::time_point t, time::datetime_fields& out);

} // namespace os
} // namespace vx
