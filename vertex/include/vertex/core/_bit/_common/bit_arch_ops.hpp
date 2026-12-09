#pragma once

#include "vertex/core/_bit/_config/platform.hpp"

#if defined(VX_DETAIL_BIT_ARCH_BACKEND_HEADER)

    #include VX_DETAIL_BIT_ARCH_BACKEND_HEADER(bit_ops)

#else

    #include "vertex/core/_bit/bit_compiler_ops.hpp"

namespace vx {
namespace bit {
namespace detail {

template <typename Base, typename Derived>
struct bit_arch_ops : Base
{};

} // namespace detail
} // namespace bit
} // namespace vx
{};

#endif
