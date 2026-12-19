#pragma once

#include "vertex/core/bit.hpp"
#include "vertex/core/memory.hpp"
#include "vertex/core/requires.hpp"
#include "vertex/core/type_traits.hpp"
#include "vertex/core/types.hpp"

namespace vx {
namespace cpu {
namespace atomic {
namespace detail {

template <typename T>
struct is_extendable_integral
{
    static constexpr bool value = traits::is_integral<T>::value && !traits::is_same<VX_TRAITS_STRIP_T(T), bool>::value;
};

template <typename Out, typename In, VX_REQUIRES(traits::is_integral<In>::value&& traits::is_integral<Out>::value)>
constexpr Out zero_extend_impl(In in) noexcept
{
    using UIn = typename traits::make_signed<In>::type;
    using UOut = typename traits::make_unsigned<Out>::type;

    if constexpr (traits::is_signed<Out>::value)
    {
        // Don't cause signed overflow when truncating or converting to a same-sized output:
        // finish in the unsigned output type, then reinterpret the bits.
        return bit::bit_cast<Out>(static_cast<UOut>(static_cast<UIn>(in)));
    }
    else
    {
        // Go through unsigned types: well-defined modular arithmetic
        return static_cast<Out>(static_cast<UOut>(static_cast<UIn>(in)));
    }
}

template <typename Out, typename In, VX_REQUIRES(traits::is_integral<In>::value&& traits::is_integral<Out>::value)>
constexpr Out sign_extend_impl(In in) noexcept
{
    using SIn = typename traits::make_signed<In>::type;

    if constexpr (sizeof(Out) <= sizeof(In))
    {
        // Same size or narrower: this is plain truncation
        return zero_extend_impl<Out>(in);
    }
    else
    {
        // Wider: reinterpret as signed, then the widening conversion sign-extends
        using SIn = typename traits::make_signed<In>::type;
        return static_cast<Out>(bit::bit_cast<SIn>(in));
    }
}

//! Zero-extends or truncates (wraps) the input to fit in the output type
template <typename Out, typename In, VX_REQUIRES(detail::is_extendable_integral<In>::value&& detail::is_extendable_integral<Out>::value)>
constexpr Out zero_extend(In in) noexcept
{
    return detail::zero_extend_impl<Out>(in);
}

//! Truncates (wraps) the input to fit in the output type
template <typename Out, typename In, VX_REQUIRES(detail::is_extendable_integral<In>::value&& detail::is_extendable_integral<Out>::value)>
constexpr Out integral_truncate(In in) noexcept
{
    // zero_extend does the truncation
    return detail::zero_extend_impl<Out>(in);
}

//! Sign-extends or truncates (wraps) the input to fit in the output type
template <typename Out, typename In, VX_REQUIRES(detail::is_extendable_integral<In>::value&& detail::is_extendable_integral<Out>::value)>
constexpr Out sign_extend(In in) noexcept
{
    return detail::sign_extend_impl<Out>(in);
}

//! Sign- or zero-extends (or truncates) the input depending on a compile-time flag
template <bool Signed, typename Out, typename In, VX_REQUIRES(detail::is_extendable_integral<In>::value&& detail::is_extendable_integral<Out>::value)>
constexpr Out integral_extend(In in) noexcept
{
    if constexpr (Signed)
    {
        return detail::sign_extend_impl<Out>(in);
    }
    else
    {
        return detail::zero_extend_impl<Out>(in);
    }
}

} // namespace detail
} // namespace atomic
} // namespace cpu
} // namespace vx
