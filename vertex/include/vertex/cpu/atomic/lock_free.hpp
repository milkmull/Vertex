#pragma once

#include "vertex/core/type_traits.hpp"
#include "vertex/core/types.hpp"
#include "vertex/cpu/atomic/_config/capabilities.hpp"

namespace vx {
namespace cpu {
namespace atomic {

//=============================================================================
// Lock-free levels (same values as the C++ ATOMIC_*_LOCK_FREE macros)
//=============================================================================

enum class lock_free_level : int
{
    never = 0,
    sometimes = 1,
    always = 2
};

namespace detail {

constexpr lock_free_level lock_free_level_for_size(size_t size) noexcept
{
    return size == 1 ? static_cast<lock_free_level>(VX_DETAIL_CPU_ATOMIC_LOCK_FREE_8)
        : size == 2  ? static_cast<lock_free_level>(VX_DETAIL_CPU_ATOMIC_LOCK_FREE_16)
        : size == 4  ? static_cast<lock_free_level>(VX_DETAIL_CPU_ATOMIC_LOCK_FREE_32)
        : size == 8  ? static_cast<lock_free_level>(VX_DETAIL_CPU_ATOMIC_LOCK_FREE_64)
        : size == 16 ? static_cast<lock_free_level>(VX_DETAIL_CPU_ATOMIC_LOCK_FREE_128)
                     : lock_free_level::never;
}

// Primary: classify by size (the type is type-punned to an integer of that size)
template <typename T>
struct lock_free_level_impl
{
    static constexpr lock_free_level value = lock_free_level_for_size(sizeof(T));
};

// Pointers (object and function) use the dedicated pointer capability
template <typename T>
struct lock_free_level_impl<T*>
{
    static constexpr lock_free_level value = static_cast<lock_free_level>(VX_DETAIL_CPU_ATOMIC_LOCK_FREE_POINTER);
};

template <typename T>
constexpr lock_free_level lock_free_level_impl<T>::value;

template <typename T>
constexpr lock_free_level lock_free_level_impl<T*>::value;

} // namespace detail

//=============================================================================
// Public queries
//=============================================================================

template <typename T>
struct lock_free_level_of : detail::lock_free_level_impl<typename traits::remove_cv<T>::type>
{
};

// By size

template <size_t Size>
constexpr bool is_always_lock_free_size() noexcept
{
    return detail::lock_free_level_for_size(Size) == lock_free_level::always;
}

template <size_t Size>
constexpr bool is_maybe_lock_free_size() noexcept
{
    return detail::lock_free_level_for_size(Size) != lock_free_level::never;
}

// By type (pointers are specialized)

template <typename T>
constexpr bool is_always_lock_free_type() noexcept
{
    return lock_free_level_of<T>::value == lock_free_level::always;
}

template <typename T>
constexpr bool is_maybe_lock_free_type() noexcept
{
    return lock_free_level_of<T>::value != lock_free_level::never;
}

} // namespace atomic
} // namespace cpu
} // namespace vx
