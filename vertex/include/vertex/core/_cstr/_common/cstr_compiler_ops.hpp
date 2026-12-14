#pragma once

#include "vertex/core/_cstr/_config/platform.hpp"

#if defined(VX_DETAIL_CSTR_COMPILER_BACKEND_HEADER)

    #include VX_DETAIL_CSTR_COMPILER_BACKEND_HEADER(cstr_ops)

#else

    #include "vertex/core/_cstr/_backends/generic/cstr_ops.hpp"

namespace vx {
namespace cstr {
namespace detail {

template <typename Base>
struct cstr_compiler_ops : public cstr_ops_generic
{};

} // namespace detail
} // namespace cstr
} // namespace vx

#endif
