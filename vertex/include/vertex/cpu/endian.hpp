#pragma once

#include "vertex/config/endian.hpp"

namespace vx {
namespace cpu {

enum class endian
{
    big = VX_ENDIAN_ORDER_BIG,
    little = VX_ENDIAN_ORDER_LITTLE,
    native = VX_ENDIAN_ORDER_NATIVE
};

} // namespace cpu
} // namespace vx
