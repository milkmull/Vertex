#pragma once

#include "vertex/base/math/_backends/generic/math_ops.hpp"
#include "vertex/base/math/_common/math_compiler_ops.hpp"

namespace vx {
namespace math {
namespace detail {

struct math_ops : public math_compiler_ops<math_ops_generic>
{};

} // namespace detail
} // namespace math
} // namespace vx
