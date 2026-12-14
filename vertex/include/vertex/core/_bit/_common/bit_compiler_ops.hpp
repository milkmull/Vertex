#pragma once

#include "vertex/core/_bit/_config/platform.hpp"

#if defined(VX_DETAIL_BIT_COMPILER_BACKEND_HEADER)

    #include VX_DETAIL_BIT_COMPILER_BACKEND_HEADER(bit_ops)

#else

    #include "vertex/core/_bit/_backends/generic/bit_ops.hpp"

namespace vx {
namespace bit {
namespace detail {

template <typename Derived>
struct bit_compiler_ops : public bit_ops_generic<Derived>
{};

} // namespace detail
} // namespace bit
} // namespace vx

#endif
