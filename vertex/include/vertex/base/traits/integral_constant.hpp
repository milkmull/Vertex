#pragma once

namespace vx {
namespace traits {

template <typename T, T val>
struct integral_constant
{
    using value_type = T;
    using type = integral_constant<T, val>;

    static constexpr T value = val;

    constexpr operator value_type() const noexcept
    {
        return value;
    }

    constexpr value_type operator()() const noexcept
    {
        return value;
    }
};

} // namespace traits
} // namespace vx
