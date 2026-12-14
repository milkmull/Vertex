#pragma once

#include "vertex/core/_term/_backends/generic/term_ops.hpp"
#include "vertex/core/_term/_common/term_compiler_ops.hpp"

namespace vx {
namespace term {
namespace detail {

struct generic_ops : public term_ops_generic
{};

struct term_ops : public term_compiler_ops<generic_ops>
{};

} // namespace detail
} // namespace term
} // namespace vx
