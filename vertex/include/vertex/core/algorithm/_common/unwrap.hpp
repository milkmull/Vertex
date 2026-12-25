#pragma once

namespace vx {
namespace range {
namespace detail {

// contiguous iterators (raw pointer or .ptr()) -> raw pointer, others unchanged
template <typename IT>
constexpr auto unwrap_impl(IT it, int) noexcept -> decltype(it.ptr())
{
    return it.ptr();
}

template <typename IT>
constexpr IT unwrap_impl(IT it, long) noexcept
{
    return it;
}

//=========================================================================

template <typename IT>
constexpr auto unwrap(IT it) noexcept
{
    return unwrap_impl(it, 0);
}

} // namespace detail
} // namespace range
} // namespace vx
