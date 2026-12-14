#pragma once

#include "vertex/core/_math/_config/platform.hpp"

#if defined(VX_DETAIL_MATH_COMPILER_BACKEND_HEADER)

    #include VX_DETAIL_MATH_COMPILER_BACKEND_HEADER(math_ops)

#else

namespace vx {
namespace math {
namespace detail {

template <typename Base>
struct math_compiler_ops : public Base
{};

} // namespace detail
} // namespace math
} // namespace vx

#endif
