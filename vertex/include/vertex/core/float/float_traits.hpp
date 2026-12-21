#pragma once

#include <climits>

#include "vertex/core/limits.hpp"
#include "vertex/core/types.hpp"

namespace vx {

namespace detail {

template <typename F>
struct uint_for;

template <>
struct uint_for<float>
{
    using type = uint32_t;
};

template <>
struct uint_for<double>
{
    using type = uint64_t;
};

} // namespace detail

template <typename F>
struct float_traits : std::numeric_limits<F>
{
    static_assert(std::numeric_limits<F>::is_iec559,
        "float_traits requires IEEE 754 floating point");

    using uint_type = typename detail::uint_for<F>::type;
    using base = std::numeric_limits<F>;

    static constexpr size_t sign_bits = 1;
    static constexpr size_t total_bits = sizeof(F) * CHAR_BIT;
    static constexpr size_t full_mantissa_bits = base::digits;
    static constexpr size_t mantissa_bits = full_mantissa_bits - 1;
    static constexpr size_t exponent_bits = total_bits - sign_bits - mantissa_bits;
    static constexpr bool has_explicit_leading_bit = false;

    static constexpr int exponent_bias = base::max_exponent - 1;
    static constexpr uint_type inf_nan_exponent = (uint_type(1) << exponent_bits) - 1;

    static constexpr size_t sign_bit_shift = total_bits - sign_bits;
    static constexpr size_t exponent_field_shift = mantissa_bits;
    static constexpr size_t mantissa_field_shift = 0;

    static constexpr uint_type sign_bit_mask = uint_type(1) << sign_bit_shift;
    static constexpr uint_type exponent_field_mask = inf_nan_exponent << exponent_field_shift;
    static constexpr uint_type mantissa_field_mask = (uint_type(1) << mantissa_bits) - 1;
    static constexpr uint_type mantissa_with_implicit_bit_mask = (uint_type(1) << full_mantissa_bits) - 1;
    static constexpr uint_type quiet_nan_bit_mask = uint_type(1) << (mantissa_bits - 1);
};

} // namespace vx
