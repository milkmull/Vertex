#pragma once

#include <intrin.h>

#include "vertex/config/attributes.hpp"
#include "vertex/core/error/_fail_fast/_common/types.hpp"

namespace vx {
namespace err {
namespace detail {

struct fail_fast_ops
{
    VX_NO_RETURN static VX_FORCE_INLINE void fail_fast(const fail_fast_code code) noexcept
    {
        __fastfail(code);
    }
};

} // namespace detail
} // namespace err
} // namespace vx
