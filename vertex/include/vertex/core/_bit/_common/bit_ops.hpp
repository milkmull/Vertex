#pragma once

#include "vertex/core/_bit/_backends/generic/bit_ops.hpp"
#include "vertex/core/_bit/_common/bit_compiler_ops.hpp"

namespace vx {
namespace bit {
namespace detail {

struct generic_ops : public bit_ops_generic<generic_ops>
{};

struct bit_ops : public bit_compiler_ops<generic_ops, bit_ops>
{};

} // namespace detail
} // namespace bit
} // namespace vx
