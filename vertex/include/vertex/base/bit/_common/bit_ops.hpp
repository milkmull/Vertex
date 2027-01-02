#pragma once

#include "vertex/base/bit/_backends/generic/bit_ops.hpp"
#include "vertex/base/bit/_common/bit_compiler_ops.hpp"

namespace vx {
namespace bit {
namespace detail {

// Portable code only. Used for constant evaluation.
struct generic_ops : public bit_ops_generic<generic_ops>
{};

// The backend on top of the generic layer. The base has to be
// bit_ops_generic<bit_ops> and not generic_ops: the generic functions call each
// other through Derived, so with generic_ops they would never reach an override
// (bit_width would run the generic countl_zero, for example).
struct bit_ops : public bit_compiler_ops<bit_ops_generic<bit_ops>, bit_ops>
{};

} // namespace detail
} // namespace bit
} // namespace vx
