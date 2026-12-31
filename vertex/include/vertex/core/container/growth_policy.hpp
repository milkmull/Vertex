 #pragma once

#include "vertex/core/types.hpp"

namespace vx {

//=========================================================================
// growth policy
//=========================================================================

namespace detail {

// Local because math::gcd would pull <cmath> into every container.
constexpr size_t growth_gcd(size_t a, size_t b) noexcept
{
    return b == 0 ? a : growth_gcd(b, a % b);
}

} // namespace detail

// Grows by a factor of N / D, for example ratio_growth_policy<3, 2> for 1.5x.
template <size_t N, size_t D = 1>
struct ratio_growth_policy
{
private:

    static_assert(D != 0, "Growth rate denominator must not be 0");
    static_assert(N >= D, "Growth rate must be >= 1");

    // lowest terms, so that 6/4 takes the same fast path as 3/2
    static constexpr size_t num = N / detail::growth_gcd(N, D);
    static constexpr size_t den = D / detail::growth_gcd(N, D);

public:

    template <typename ST>
    static ST next_capacity(
        ST current_capacity,
        ST required_capacity,
        ST max_capacity) noexcept
    {
        // Fast path: growth factor of 1
        if constexpr (num == den)
        {
            if (required_capacity > max_capacity)
            {
                return max_capacity;
            }

            return required_capacity;
        }
        else
        {
            current_capacity = current_capacity ? current_capacity : 1;

            ST new_capacity;

            // Fast path: ratios of the form (den + 1) / den  (3/2, 4/3, 5/4, ...)
            if constexpr (num == den + 1)
            {
                const ST growth = static_cast<ST>(current_capacity / static_cast<ST>(den));

                if (current_capacity > max_capacity - growth)
                {
                    return max_capacity;
                }

                new_capacity = static_cast<ST>(current_capacity + growth);
            }
            else
            {
                // general case
                if (static_cast<size_t>(current_capacity) > static_cast<size_t>(max_capacity) / num)
                {
                    return max_capacity;
                }

                new_capacity = static_cast<ST>(static_cast<size_t>(current_capacity) * num / den);
            }

            if (new_capacity < required_capacity)
            {
                new_capacity = required_capacity;
            }

            return new_capacity;
        }
    }
};

} // namespace vx
