#pragma once

#include "vertex/base/error/assert.hpp"
#include "vertex/base/limits.hpp"
#include "vertex/base/traits/is_floating_point.hpp"
#include "vertex/base/traits/is_integral.hpp"
#include "vertex/base/traits/is_unsigned.hpp"
#include "vertex/base/types.hpp"
#include "vertex/cpu/optimizer.hpp"

namespace vx {
namespace random {

namespace detail {

// floor(log2(x)), for x >= 1
inline constexpr size_t generate_canonical_log2(uint64_t x) noexcept
{
    size_t n = 0;
    while (x >>= 1)
    {
        ++n;
    }
    return n;
}

} // namespace detail

/**
 * @brief Produces a floating-point value uniformly distributed in the range [0, 1).
 *
 * Gathers random bits into an integer, then scales it by a power of two. Every result is
 * an exact multiple of 2^-n, each equally likely, so 1 can never be produced.
 *
 * @tparam T The floating-point result type (e.g. float, double).
 * @tparam bits The number of random bits to use, capped at the precision of T and at 64.
 * @tparam RNG A uniform random bit generator with unsigned integral `result_type`.
 *
 * @param rng A uniform random number generator.
 * @return A floating-point value in [0, 1).
 *
 * @note Uses the high bits of each call. If the range of the generator is not a power of two,
 * values outside of the largest power of two are rejected.
 */
template <typename T, size_t bits, typename RNG>
inline constexpr T generate_canonical(RNG& rng) noexcept(noexcept((RNG::min)()) && noexcept((RNG::max)()))
{
    static_assert(traits::is_floating_point<T>::value, "T must be an floating point type");

    using rng_type = typename RNG::result_type;
    static_assert(
        traits::is_integral<rng_type>::value && traits::is_unsigned<rng_type>::value,
        "RNG::result_type must be an unsigned integral type");

    constexpr size_t digits = static_cast<size_t>(std::numeric_limits<T>::digits);
    constexpr size_t wanted_bits = digits < bits ? digits : bits;
    constexpr size_t total_bits = wanted_bits < 64 ? wanted_bits : 64;

    constexpr uint64_t rng_min = static_cast<uint64_t>((RNG::min)());
    constexpr uint64_t rng_range = static_cast<uint64_t>((RNG::max)()) - rng_min;
    static_assert(rng_range > 0, "RNG must define min() < max()");

    // the number of random bits provided by each call
    constexpr bool power_of_two = (rng_range & (rng_range + 1)) == 0;
    constexpr size_t call_bits = power_of_two
        ? detail::generate_canonical_log2(rng_range) + 1
        : detail::generate_canonical_log2(rng_range + 1);
    constexpr uint64_t accept_max = power_of_two
        ? rng_range
        : (static_cast<uint64_t>(1) << (call_bits % 64)) - 1; // mod for the compiler

    uint64_t value = 0;

    // Almost every generator needs one or two calls. Those are written out, because not
    // every compiler unrolls the loop, and it is several times slower when it does not.
    if constexpr (power_of_two && total_bits <= call_bits)
    {
        value = (static_cast<uint64_t>(rng()) - rng_min) >> (call_bits - total_bits);
    }
    else if constexpr (power_of_two && total_bits <= 2 * call_bits)
    {
        constexpr size_t low_bits = total_bits - call_bits;
        const uint64_t high = static_cast<uint64_t>(rng()) - rng_min;
        const uint64_t low = static_cast<uint64_t>(rng()) - rng_min;
        value = (high << (low_bits % 64)) | (low >> ((call_bits - low_bits) % 64));
    }
    else
    {
        size_t remaining = total_bits;

        while (remaining > 0)
        {
            uint64_t draw = 0;
            do
            {
                draw = static_cast<uint64_t>(rng()) - rng_min;

            } while (draw > accept_max);

            const size_t take = call_bits < remaining ? call_bits : remaining;
            value = (take < 64) ? (value << (take % 64)) : 0;
            value |= draw >> (call_bits - take);
            remaining -= take;
        }
    }

    // 2^-total_bits
    constexpr T scale = static_cast<T>(0.5) / static_cast<T>(static_cast<uint64_t>(1) << ((total_bits + 63) % 64));
    return static_cast<T>(value) * scale;
}

} // namespace random
} // namespace vx
