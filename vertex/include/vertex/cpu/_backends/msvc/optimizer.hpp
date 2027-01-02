#pragma once

#include "vertex/cpu/_backends/generic/optimizer.hpp"

namespace vx {
namespace cpu {
namespace detail {

// MSVC does not fuse under the default /fp:precise (VS 2022 and newer), so fp_barrier has
// nothing to do.
using optimizer_ops_msvc = optimizer_ops_generic;

} // namespace detail
} // namespace cpu
} // namespace vx
