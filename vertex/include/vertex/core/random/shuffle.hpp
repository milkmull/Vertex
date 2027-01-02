#pragma once

#include "vertex/base/requires.hpp"
#include "vertex/base/traits/is_integral.hpp"
#include "vertex/base/traits/is_unsigned.hpp"
#include "vertex/base/types.hpp"
#include "vertex/core/iterator.hpp"
#include "vertex/core/random/uniform_int_distribution.hpp"
#include "vertex/core/traits/iterator_traits.hpp"

namespace vx {
namespace random {

namespace detail {

// Sizes up to this draw two shuffle positions at once. The product of the two sizes then
// stays well under 2^32, so few draws are rejected.
constexpr uint32_t shuffle_pair_limit = 1u << 14;

// One unbiased index in [0, count) and one in [0, count - 1), from the top 32 bits of a
// single draw, using only multiplications unless the draw might need rejecting.
// https://arxiv.org/abs/2408.06213
template <typename RNG>
inline void bounded_pair(RNG& rng, const uint32_t count, const size_t shift, uint32_t& a, uint32_t& b) noexcept
{
    const uint32_t product_range = count * (count - 1);
    uint32_t low = 0;

    const auto split = [&]() noexcept
    {
        const uint32_t draw = static_cast<uint32_t>(static_cast<uint64_t>(rng() - (RNG::min)()) >> shift);
        const uint64_t first = static_cast<uint64_t>(draw) * count;
        const uint64_t second = static_cast<uint64_t>(static_cast<uint32_t>(first)) * (count - 1);
        a = static_cast<uint32_t>(first >> 32);
        b = static_cast<uint32_t>(second >> 32);
        low = static_cast<uint32_t>(second);
    };

    split();

    // the division is only needed when the leftover is small
    if (low < product_range)
    {
        const uint32_t threshold = (0u - product_range) % product_range; // 2^32 % product_range
        while (low < threshold)
        {
            split();
        }
    }
}

// https://en.wikipedia.org/wiki/Fisher%E2%80%93Yates_shuffle
template <typename Iterator, typename RNG>
inline void shuffle_impl(Iterator first, const size_t count, RNG& rng)
{
    using rng_type = typename RNG::result_type;
    static_assert(
        traits::is_integral<rng_type>::value && traits::is_unsigned<rng_type>::value,
        "RNG::result_type must be an unsigned integral type");

    using diff_type = typename traits::iter_difference<Iterator>::type;
    const diff_type n = static_cast<diff_type>(count);

    if (n <= 1)
    {
        return;
    }

    random::uniform_int_distribution<diff_type> dist;
    using param_type = typename decltype(dist)::param_type;

    diff_type i = n - 1;

    // generators with a power of two range of at least 32 bits can fill two positions per draw
    constexpr uint64_t rng_range = static_cast<uint64_t>((RNG::max)() - (RNG::min)());
    if constexpr ((rng_range & (rng_range + 1)) == 0 && rng_range >= 0xFFFFFFFFu)
    {
        constexpr size_t shift = detail::generate_canonical_log2(rng_range) - 31;

        // one at a time until the rest is small enough to pair
        for (; i >= static_cast<diff_type>(detail::shuffle_pair_limit); --i)
        {
            const diff_type j = dist(rng, param_type(0, i));
            vx::iter_swap(first + i, first + j);
        }

        for (; i > 1; i -= 2)
        {
            uint32_t a = 0;
            uint32_t b = 0;
            detail::bounded_pair(rng, static_cast<uint32_t>(i) + 1u, shift, a, b);
            vx::iter_swap(first + i, first + static_cast<diff_type>(a));
            vx::iter_swap(first + (i - 1), first + static_cast<diff_type>(b));
        }
    }

    for (; i > 0; --i)
    {
        const diff_type j = dist(rng, param_type(0, i));
        vx::iter_swap(first + i, first + j);
    }
}

} // namespace detail

/**
 * @brief Randomly shuffles [first, last) with a Fisher-Yates shuffle. Every ordering
 * the generator can reach is equally likely.
 *
 * @tparam Iterator A random access iterator type.
 * @tparam RNG A generator with an unsigned integral result_type.
 */
template <typename Iterator, typename RNG, VX_REQUIRES(traits::is_iterator<Iterator>::value)>
inline void shuffle(Iterator first, Iterator last, RNG& rng)
{
    detail::shuffle_impl(first, static_cast<size_t>(vx::distance(first, last)), rng);
}

/** @brief Shuffles the `count` elements at `ptr`. */
template <typename T, typename RNG>
inline void shuffle(T* ptr, size_t count, RNG& rng)
{
    detail::shuffle_impl(ptr, count, rng);
}

/** @brief Shuffles the `count` elements starting at `first`, a random access iterator. */
template <typename Iterator, typename RNG, VX_REQUIRES(traits::is_iterator<Iterator>::value)>
inline void shuffle_n(Iterator first, size_t count, RNG& rng)
{
    detail::shuffle_impl(first, count, rng);
}

} // namespace random
} // namespace vx
