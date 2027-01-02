#pragma once

#include "vertex/base/types.hpp"
#include "vertex/os/native_string.hpp"

namespace vx {
namespace os {
namespace locale {

// True if pred accepts each of the n characters at s
template <typename Pred>
inline bool all_characters(native_cstring s, size_t n, Pred pred) noexcept
{
    for (size_t i = 0; i < n; ++i)
    {
        if (!pred(s[i]))
        {
            return false;
        }
    }

    return true;
}

} // namespace locale
} // namespace os
} // namespace vx
