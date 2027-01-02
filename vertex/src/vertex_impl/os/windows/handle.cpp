#include "vertex/os/handle.hpp"
#include "vertex_impl/os/windows/windows.hpp"

namespace vx {
namespace os {

void close_handle(native_handle h) noexcept
{
    ::CloseHandle(h);
}

} // namespace os
} // namespace vx
