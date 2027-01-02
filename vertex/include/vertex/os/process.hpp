#pragma once

#include "vertex/base/types.hpp"
#include "vertex/config/export.hpp"
#include "vertex/config/os.hpp"
#include "vertex/os/environment.hpp"
#include "vertex/os/error_info.hpp"
#include "vertex/os/exit_code.hpp"
#include "vertex/os/handle.hpp"
#include "vertex/os/native_string.hpp"
#include "vertex/os/process_id.hpp"

namespace vx {
namespace os {
namespace process {

struct config
{
    const native_cstring* args = nullptr;       // null-terminated, args[0] is the program
    env::block environment = nullptr;           // "KEY=value" entries, null = inherit
    native_cstring working_directory = nullptr; // null = inherit

    native_handle stdin_handle = invalid_handle(); // invalid = inherit
    native_handle stdout_handle = invalid_handle();
    native_handle stderr_handle = invalid_handle();
};

enum class wait_result
{
    running,
    exited,
    failed
};

// Plain data: don't copy it while the process is open.
// The fields start with an underscore because only the functions below may use them.
struct process_data
{
    process_id _pid = invalid_process_id;

#if defined(VX_OS_WINDOWS)
    native_handle _handle = nullptr;
#else
    bool _reaped = false;
    exit_code _exit_code = exit_success;
#endif
};

VX_API success_info spawn(process_data& p, const config& cfg);
VX_API wait_result wait(process_data& p, bool block);
VX_API success_info kill(process_data& p, bool force);
VX_API success_info get_exit_code(const process_data& p, exit_code& code);
VX_API void close(process_data& p) noexcept;

// invalid_process_id if empty
inline process_id get_pid(const process_data& p) noexcept
{
    return p._pid;
}

inline bool join(process_data& p)
{
    return wait(p, true) == wait_result::exited;
}

inline bool is_alive(process_data& p)
{
    return wait(p, false) == wait_result::running;
}

inline bool is_complete(process_data& p)
{
    return wait(p, false) == wait_result::exited;
}

} // namespace process
} // namespace os
} // namespace vx
