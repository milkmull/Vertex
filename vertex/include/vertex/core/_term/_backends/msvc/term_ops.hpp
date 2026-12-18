#pragma once

#include "vertex/config/attributes.hpp"
#include "vertex/core/_term/_backends/msvc/caps.hpp"
#include "vertex/core/_term/_backends/msvc/intrinsics.hpp"
#include "vertex/core/_term/_common/types.hpp"

namespace vx {
namespace term {
namespace detail {

template <typename Base>
struct term_ops_msvc : public Base
{
#if defined(VX_DETAIL_TERM_MSVC_FASTFAIL)

    VX_NO_RETURN static VX_FORCE_INLINE void fail_fast(const fail_fast_code code) noexcept
    {
        VX_DETAIL_TERM_MSVC_FASTFAIL(code);
    }

#endif
};

template <typename Base>
struct term_compiler_ops : term_ops_msvc<Base>
{};

} // namespace detail
} // namespace term
} // namespace vx
