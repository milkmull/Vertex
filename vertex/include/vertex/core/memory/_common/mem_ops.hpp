#pragma once

#include "vertex/core/memory/_backends/generic/mem_ops.hpp"
#include "vertex/core/memory/_common/mem_compiler_ops.hpp"

namespace vx {
namespace mem {
namespace detail {

struct generic_ops : public mem_ops_generic
{};

struct mem_ops : public mem_compiler_ops<generic_ops>
{};

} // namespace detail
} // namespace mem
} // namespace vx
