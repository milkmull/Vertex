#pragma once

#include "vertex/cpu/atomic/capabilities.hpp"

namespace vx {
namespace cpu {

template <size_t Size>
constexpr bool is_lock_free_size() noexcept
{
    return Size == 1 ? (VX_PRIV_ATOMIC_LOCK_FREE_1 != 0)
        : Size == 2  ? (VX_PRIV_ATOMIC_LOCK_FREE_2 != 0)
        : Size == 4  ? (VX_PRIV_ATOMIC_LOCK_FREE_4 != 0)
        : Size == 8  ? (VX_PRIV_ATOMIC_LOCK_FREE_8 != 0)
                     : false;
}

template <typename T>
constexpr bool is_lock_free_type() noexcept
{
    return is_lock_free_size<sizeof(T)>();
}

} // namespace cpu
} // namespace vx
