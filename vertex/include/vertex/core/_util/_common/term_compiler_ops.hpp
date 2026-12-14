#pragma once

#include "vertex/core/_term/_config/platform.hpp"

#if defined(VX_DETAIL_TERM_COMPILER_BACKEND_HEADER)

    #include VX_DETAIL_TERM_COMPILER_BACKEND_HEADER(term_ops)

#else

    #include "vertex/core/_term/_backends/generic/term_ops.hpp"

namespace vx {
namespace term {
namespace detail {

template <typename Base>
struct term_compiler_ops : public term_ops_generic
{};

} // namespace detail
} // namespace term
} // namespace vx

#endif
