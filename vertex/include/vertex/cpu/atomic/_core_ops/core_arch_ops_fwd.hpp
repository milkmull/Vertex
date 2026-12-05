#pragma once

#include "vertex/config/types.hpp"

namespace vx {
namespace cpu {
namespace atomic {
namespace detail {

template <size_t Size, bool Signed>
struct core_arch_operations;

} // namespace detail
} // namespace atomic
} // namespace cpu
} // namespace vx
