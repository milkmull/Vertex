#pragma once

#include "vertex/base/error/expected.hpp"
#include "vertex/base/error/return_macros.hpp"
#include "vertex/base/utility.hpp"
#include "vertex/os/error_info.hpp"
#include "vertex/os/native_string.hpp"
#include "vertex/std/path/path.hpp"

namespace vx {
namespace fs {
namespace detail {

// For the functions of os::fs that write a path: f(args..., buffer, capacity) returns the size that it
// needs. See os/filesystem.hpp.

// Writes into the capacity of s, and only allocates if the path does not fit
template <typename F, typename... Args>
os::success_info write_path(path::string_type& s, F f, const Args&... args)
{
    s.clear();
    size_t size = s.capacity() != 0 ? s.capacity() : 255;

    for (;;)
    {
        const success ok = s.grow_for_overwrite(size);
        VX_RET_IF_UL(!ok, ok);

        const auto n = f(args..., s.data(), s.size() + 1);
        VX_RET_IF_UL(!n, n.error());

        if (n.value() <= s.size())
        {
            s.shrink(n.value());
            return {};
        }
        size = n.value(); // it can get longer before the next call
    }
}

template <typename F, typename... Args>
os::success_info get_path_into(path& out, F f, const Args&... args)
{
    auto s = out.release();
    const os::success_info result = detail::write_path(s, f, args...);
    if (!result)
    {
        s.clear();
    }
    out = vx::move(s); // also keeps the capacity if it failed
    return result;
}

template <typename F, typename... Args>
expected<path, os::error_info> get_path(F f, const Args&... args)
{
    os::native_char buffer[512];
    const auto n = f(args..., buffer, 512);
    VX_RET_UNEXPECTED_IF(!n, n.error());

    path result;
    if (n.value() < 512)
    {
        const success ok = result.assign(path_view(buffer, n.value()));
        VX_RET_UNEXPECTED_ERR_IF(!ok, ok);
    }
    else
    {
        success ok = result.reserve(n.value());
        VX_RET_UNEXPECTED_ERR_IF(!ok, ok);
        const os::error_info e = detail::get_path_into(result, f, args...);
        VX_RET_UNEXPECTED_IF(e, e);
    }
    return result;
}

} // namespace detail
} // namespace fs
} // namespace vx
