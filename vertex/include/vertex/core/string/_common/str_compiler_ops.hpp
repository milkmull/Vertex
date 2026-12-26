#pragma once

#include "vertex/core/string/_config/platform.hpp"

#if defined(VX_DETAIL_STR_COMPILER_BACKEND_HEADER)

    #include VX_DETAIL_STR_COMPILER_BACKEND_HEADER(str_ops)

#else

    #include "vertex/core/string/_backends/generic/str_ops.hpp"

namespace vx {
namespace str {
namespace detail {

template <typename Base>
struct str_compiler_ops : public str_ops_generic
{};

} // namespace detail
} // namespace str
} // namespace vx

#endif
