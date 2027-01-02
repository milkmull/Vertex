// The part of os/filesystem.hpp that is the same on every platform

#include "vertex/os/filesystem.hpp"
#include "vertex/base/memory.hpp"
#include "vertex/os/path.hpp"

namespace vx {
namespace os {
namespace fs {

expected<size_t, error_info> weakly_canonical(const native_cstring p, native_char* buf, size_t cap)
{
    const auto full = absolute(p, buf, cap);
    if (!full || full.value() >= cap)
    {
        return full;
    }

    // buf is the absolute path. Shorten it until there is a file.
    const size_t full_size = full.value();
    size_t existing = full_size;
    for (;;)
    {
        const native_char c = buf[existing];
        buf[existing] = 0;
        const auto found = exists(buf);
        buf[existing] = c;

        VX_RET_UNEXPECTED_IF(!found, found.error());
        if (found.value())
        {
            break;
        }

        const size_t parent = path::parse_parent_path(buf, existing).size;
        if (parent == existing)
        {
            // not even the root, such as a drive that is not there
            existing = 0;
            break;
        }
        existing = parent;
    }

    size_t size = full_size;
    if (existing != 0)
    {
        // the rest goes to the end of the buffer, to make room for the canonical path
        const size_t rest_size = full_size - existing;
        native_char* const rest = buf + cap - rest_size;
        mem::move(rest, buf + existing, rest_size * sizeof(native_char));
        buf[existing] = 0;

        const auto canonical_size = canonical(buf, buf, cap - rest_size);
        VX_RET_UNEXPECTED_IF(!canonical_size, canonical_size.error());
        size = canonical_size.value();
        if (rest_size == 0 || size >= cap - rest_size)
        {
            return size + rest_size;
        }

        const native_char* const name = path::detail::skip_separators(rest, rest + rest_size);
        const size_t name_size = static_cast<size_t>(rest + rest_size - name);
        const bool add_separator = !path::is_directory_separator(buf[size - 1]);
        if (size + add_separator + name_size >= cap)
        {
            return size + add_separator + name_size;
        }

        mem::move(buf + size + add_separator, name, name_size * sizeof(native_char));
        if (add_separator)
        {
            buf[size] = path::preferred_separator;
        }
        size += add_separator + name_size;
    }

    size = path::normalize(buf, size, buf);
    buf[size] = 0;
    return size;
}

} // namespace fs
} // namespace os
} // namespace vx
