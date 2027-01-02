#pragma once

#include "vertex/base/bit/_config/platform.hpp"

#if defined(VX_DETAIL_BIT_COMPILER_BACKEND_HEADER)

    #include VX_DETAIL_BIT_COMPILER_BACKEND_HEADER(bit_ops)

#else

namespace vx {
namespace bit {
namespace detail {

// no backend, so nothing is overridden
template <typename Base, typename Derived>
struct bit_compiler_ops : public Base
{};

} // namespace detail
} // namespace bit
} // namespace vx

#endif
