#pragma once

#include "vertex/config/export.hpp"
#include "vertex/config/os.hpp"
#include "vertex/core/types.hpp"
#include "vertex/os/environment.hpp"
#include "vertex/os/error_info.hpp"
#include "vertex/os/handle.hpp"
#include "vertex/os/native_string.hpp"

namespace vx {
namespace os {
namespace process {

using process_id = uint32_t;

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

class process_data;

VX_API success_info spawn(process_data& p, const config& cfg);
VX_API wait_result wait(process_data& p, bool block);
VX_API success_info kill(process_data& p, bool force);
VX_API success_info get_exit_code(const process_data& p, int& exit_code);
VX_API void close(process_data& p) noexcept;

class process_data
{
public:

    process_id get_pid() const noexcept
    {
        return m_pid;
    } // 0 if empty

private:

    friend success_info spawn(process_data& p, const config& cfg);
    friend wait_result wait(process_data& p, bool block);
    friend success_info kill(process_data& p, bool force);
    friend success_info get_exit_code(const process_data& p, int& exit_code);
    friend void close(process_data& p) noexcept;

    process_id m_pid = 0;

#if defined(VX_OS_WINDOWS)
    native_handle m_handle = nullptr;
#else
    bool m_reaped = false;
    int m_exit_code = 0;
#endif
};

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

namespace this_process {

VX_API process_id get_pid() noexcept;

} // namespace this_process

} // namespace process
} // namespace os
} // namespace vx
