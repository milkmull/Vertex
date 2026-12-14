#pragma once

#include "vertex/core/_mem/_config/platform.hpp"

#if defined(VX_DETAIL_MEM_COMPILER_BACKEND_HEADER)

    #include VX_DETAIL_MEM_COMPILER_BACKEND_HEADER(mem_ops)

#else

    #include "vertex/core/_mem/_backends/generic/mem_ops.hpp"

namespace vx {
namespace mem {
namespace detail {

template <typename Base>
struct mem_compiler_ops : public mem_ops_generic
{};

} // namespace detail
} // namespace mem
} // namespace vx

#endif
