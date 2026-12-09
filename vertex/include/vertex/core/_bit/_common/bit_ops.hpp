#pragma once

#include "vertex/core/_bit/_backends/generic/bit_ops.hpp"
#include "vertex/core/_bit/_common/bit_arch_ops.hpp"
#include "vertex/core/_bit/_common/bit_compiler_ops.hpp"

namespace vx {
namespace bit {
namespace detail {

// Backend stack: generic -> compiler layer -> arch layer (when present).
// Derived is the final type, so internal calls resolve to the most specific
// override.
struct bit_ops : bit_arch_ops<bit_compiler_ops<bit_ops> , bit_ops>
{};

// Fully portable reference, used by the public functions when constant
// evaluated. Derived is generic_ops itself, so no call can reach an
// intrinsic-backed function.
struct generic_ops : bit_ops_generic<generic_ops>
{};

} // namespace detail
} // namespace bit
} // namespace vx
