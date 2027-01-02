#pragma once

#include "vertex/base/requires.hpp"
#include "vertex/base/traits/is_integral.hpp"
#include "vertex/base/traits/is_unsigned.hpp"
#include "vertex/base/types.hpp"
#include "vertex/core/iterator.hpp"
#include "vertex/core/random/discrete_distribution.hpp"
#include "vertex/core/random/uniform_int_distribution.hpp"
#include "vertex/core/traits/iterator_traits.hpp"

namespace vx {
namespace random {

namespace detail {

template <typename PopulationIterator, typename SampleIterator, typename RNG>
inline SampleIterator sample_impl(
    PopulationIterator first,
    const size_t size,
    SampleIterator out,
    size_t n,
    RNG& rng)
{
    using rng_type = typename RNG::result_type;
    static_assert(
        traits::is_integral<rng_type>::value && traits::is_unsigned<rng_type>::value,
        "RNG::result_type must be an unsigned integral type");

    if (size == 0 || n == 0)
    {
        return out;
    }

    using diff_type = typename traits::iter_difference<PopulationIterator>::type;
    random::uniform_int_distribution<diff_type> dist(0, static_cast<diff_type>(size) - 1);

    while (n != 0)
    {
        *out++ = *vx::next(first, dist(rng));
        --n;
    }

    return out;
}

template <typename Index, size_t N, typename PopulationIterator, typename SampleIterator, typename RNG>
inline SampleIterator sample_weighted_impl(
    PopulationIterator first,
    const size_t size,
    SampleIterator out,
    size_t n,
    discrete_distribution<Index, N>& weights,
    RNG& rng)
{
    using rng_type = typename RNG::result_type;
    static_assert(
        traits::is_integral<rng_type>::value && traits::is_unsigned<rng_type>::value,
        "RNG::result_type must be an unsigned integral type");

    if (size == 0 || n == 0)
    {
        return out;
    }

    // one weight for each element
    VX_ASSERT(weights.size() == size);

    while (n != 0)
    {
        *out++ = *vx::next(first, weights(rng));
        --n;
    }

    return out;
}

} // namespace detail

/**
 * @brief Writes `n` picks from [first, last) to `out`, each element being equally likely.
 * Picks are independent, so an element can be picked more than once.
 *
 * @tparam PopulationIterator Forward iterator type. Each pick walks the range unless it
 * is random access.
 * @return The end of the written output.
 */
template <typename PopulationIterator, typename SampleIterator, typename RNG, VX_REQUIRES(traits::is_iterator<PopulationIterator>::value)>
inline SampleIterator sample(
    PopulationIterator first,
    PopulationIterator last,
    SampleIterator out,
    size_t n,
    RNG& rng)
{
    return detail::sample_impl(first, static_cast<size_t>(vx::distance(first, last)), out, n, rng);
}

/** @brief The same, for the `size` elements at `ptr`. */
template <typename T, typename SampleIterator, typename RNG>
inline SampleIterator sample(
    T* ptr,
    size_t size,
    SampleIterator out,
    size_t n,
    RNG& rng)
{
    return detail::sample_impl(ptr, size, out, n, rng);
}

/** @brief The same, for the `size` elements starting at `first`. */
template <typename PopulationIterator, typename SampleIterator, typename RNG, VX_REQUIRES(traits::is_iterator<PopulationIterator>::value)>
inline SampleIterator sample_n(
    PopulationIterator first,
    size_t size,
    SampleIterator out,
    size_t n,
    RNG& rng)
{
    return detail::sample_impl(first, size, out, n, rng);
}

/**
 * @brief Writes `n` picks from [first, last) to `out`, with probabilities given by `weights`, which holds one weight
 * for each element.
 * Picks are independent, so an element can be picked more than once.
 *
 * @tparam PopulationIterator Forward iterator type. Each pick walks the range unless it
 * is random access.
 * @return The end of the written output.
 */
template <typename Index, size_t N, typename PopulationIterator, typename SampleIterator, typename RNG, VX_REQUIRES(traits::is_iterator<PopulationIterator>::value)>
inline SampleIterator sample(
    PopulationIterator first,
    PopulationIterator last,
    SampleIterator out,
    size_t n,
    discrete_distribution<Index, N>& weights,
    RNG& rng)
{
    return detail::sample_weighted_impl(first, static_cast<size_t>(vx::distance(first, last)), out, n, weights, rng);
}

/** @brief The same, for the `size` elements at `ptr`. */
template <typename Index, size_t N, typename T, typename SampleIterator, typename RNG>
inline SampleIterator sample(
    T* ptr,
    size_t size,
    SampleIterator out,
    size_t n,
    discrete_distribution<Index, N>& weights,
    RNG& rng)
{
    return detail::sample_weighted_impl(ptr, size, out, n, weights, rng);
}

/** @brief The same, for the `size` elements starting at `first`. */
template <typename Index, size_t N, typename PopulationIterator, typename SampleIterator, typename RNG, VX_REQUIRES(traits::is_iterator<PopulationIterator>::value)>
inline SampleIterator sample_n(
    PopulationIterator first,
    size_t size,
    SampleIterator out,
    size_t n,
    discrete_distribution<Index, N>& weights,
    RNG& rng)
{
    return detail::sample_weighted_impl(first, size, out, n, weights, rng);
}

} // namespace random
} // namespace vx
