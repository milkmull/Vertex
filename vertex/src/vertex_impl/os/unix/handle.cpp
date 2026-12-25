#include "vertex/os/handle.hpp"

#include <unistd.h>

namespace vx {
namespace os {

void close_handle(native_handle h) noexcept
{
    // never retried: on Linux the descriptor is gone even if close() fails
    ::close(h);
}

} // namespace os
} // namespace vx
