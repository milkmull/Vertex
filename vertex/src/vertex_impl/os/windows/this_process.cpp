#include "vertex/os/this_process.hpp"
#include "vertex_impl/os/windows/windows.hpp"

#include <stdlib.h>

namespace vx {
namespace os {
namespace this_process {

process_id get_pid() noexcept
{
    return static_cast<process_id>(::GetCurrentProcessId());
}

void exit(exit_code code)
{
    ::exit(code);
}

void exit_now(exit_code code) noexcept
{
    ::_Exit(code);
}

void abort() noexcept
{
    ::abort();
}

} // namespace this_process
} // namespace os
} // namespace vx
