#pragma once

#include "vertex/base/error/assert.hpp"
#include "vertex/base/limits.hpp"
#include "vertex/base/traits/is_integral.hpp"
#include "vertex/base/types.hpp"
#include "vertex/core/algorithm/binary_search.hpp"
#include "vertex/core/initializer_list.hpp"
#include "vertex/core/random/generate_canonical.hpp"
#include "vertex/cpu/optimizer.hpp"

namespace vx {
namespace random {

/**
 * @brief Picks an index in [0, size()) with probability proportional to its weight.
 *
 * Holds up to `N` weights inline and never allocates. Only the running totals of the
 * weights are stored. Weights must not be negative and must not all be zero. A zero
 * weight is never picked. Whole number weights give exact totals.
 *
 * @tparam T The integral result type.
 * @tparam N The largest number of weights.
 */
template <typename T, size_t N>
class discrete_distribution
{
    static_assert(traits::is_integral<T>::value, "T must be an integral type");
    static_assert(N > 0, "N must be at least 1");

public:

    using result_type = T;

    class param_type
    {
    public:

        using distribution_type = discrete_distribution<T, N>;

        /** A single outcome with probability 1. */
        param_type() noexcept
        {
            reset_to_single();
        }

        /** Weights past the first N are ignored, and asserted against. */
        template <typename IT>
        param_type(IT first, IT last) noexcept
        {
            const bool fits = build(first, last);
            VX_ASSERT(fits);
            static_cast<void>(fits);
        }

        param_type(std::initializer_list<double> weights) noexcept
            : param_type(weights.begin(), weights.end())
        {}

        /**
         * @brief `count` weights, taken from `func` at the middle of `count` equal
         * slices of [xmin, xmax].
         */
        template <typename Func>
        param_type(size_t count, double xmin, double xmax, Func func)
        {
            VX_ASSERT(count <= N);
            const size_t n = (count == 0) ? 1 : (count < N ? count : N);
            const double delta = (xmax - xmin) / static_cast<double>(n);

            double total = 0.0;
            for (size_t k = 0; k < n; ++k)
            {
                const double w = func(xmin + cpu::fp_barrier((static_cast<double>(k) + 0.5) * delta));
                VX_ASSERT(w >= 0.0);
                total += w;
                m_total[k] = total;
            }

            VX_ASSERT(total > 0.0);
            m_size = n;
        }

        /**
         * @brief Replaces the weights.
         *
         * @return false if there are more than N, leaving the weights unchanged.
         */
        template <typename IT>
        bool assign(IT first, IT last) noexcept
        {
            param_type next;
            if (!next.build(first, last))
            {
                return false;
            }

            *this = next;
            return true;
        }

        size_t size() const noexcept
        {
            return m_size;
        }

        double total_weight() const noexcept
        {
            return m_total[m_size - 1];
        }

        double probability(size_t i) const noexcept
        {
            VX_ASSERT(i < m_size);
            const double previous = (i == 0) ? 0.0 : m_total[i - 1];
            return (m_total[i] - previous) / total_weight();
        }

        friend bool operator==(const param_type& lhs, const param_type& rhs) noexcept
        {
            if (lhs.m_size != rhs.m_size)
            {
                return false;
            }

            for (size_t i = 0; i < lhs.m_size; ++i)
            {
                if (lhs.m_total[i] != rhs.m_total[i])
                {
                    return false;
                }
            }

            return true;
        }

        friend bool operator!=(const param_type& lhs, const param_type& rhs) noexcept
        {
            return !(lhs == rhs);
        }

    private:

        friend class discrete_distribution<T, N>;

        void reset_to_single() noexcept
        {
            m_total[0] = 1.0;
            m_size = 1;
        }

        // false if the weights did not all fit
        template <typename IT>
        bool build(IT first, IT last) noexcept
        {
            double total = 0.0;
            size_t n = 0;

            for (; first != last && n < N; ++first, ++n)
            {
                const double w = static_cast<double>(*first);
                VX_ASSERT(w >= 0.0);
                total += w;
                m_total[n] = total;
            }

            if (n == 0)
            {
                reset_to_single();
                return true;
            }

            VX_ASSERT(total > 0.0);
            m_size = n;
            return first == last;
        }

        double m_total[N]; // running totals, the first m_size are set
        size_t m_size;
    };

public:

    discrete_distribution() noexcept = default;

    template <typename IT>
    discrete_distribution(IT first, IT last) noexcept
        : m_param(first, last)
    {}

    discrete_distribution(std::initializer_list<double> weights) noexcept
        : m_param(weights)
    {}

    template <typename Func>
    discrete_distribution(size_t count, double xmin, double xmax, Func func)
        : m_param(count, xmin, xmax, func)
    {}

    explicit discrete_distribution(const param_type& p) noexcept
        : m_param(p)
    {}

    template <typename IT>
    bool assign(IT first, IT last) noexcept
    {
        return m_param.assign(first, last);
    }

    static constexpr size_t capacity() noexcept
    {
        return N;
    }

    size_t size() const noexcept
    {
        return m_param.size();
    }

    double total_weight() const noexcept
    {
        return m_param.total_weight();
    }

    double probability(size_t i) const noexcept
    {
        return m_param.probability(i);
    }

    const param_type& param() const noexcept
    {
        return m_param;
    }

    void param(const param_type& p) noexcept
    {
        m_param = p;
    }

    result_type min() const noexcept
    {
        return static_cast<result_type>(0);
    }

    result_type max() const noexcept
    {
        return static_cast<result_type>(size() - 1);
    }

    void reset() noexcept
    {}

    friend bool operator==(const discrete_distribution& lhs, const discrete_distribution& rhs) noexcept
    {
        return lhs.m_param == rhs.m_param;
    }

    friend bool operator!=(const discrete_distribution& lhs, const discrete_distribution& rhs) noexcept
    {
        return !(lhs == rhs);
    }

    template <typename RNG>
    result_type operator()(RNG& rng) noexcept
    {
        return operator()(rng, m_param);
    }

    template <typename RNG>
    result_type operator()(RNG& rng, const param_type& p) noexcept
    {
        const double x = random::generate_canonical<double, std::numeric_limits<double>::digits, RNG>(rng) * p.total_weight();

        // The first running total above x. A zero weight repeats the previous total,
        // so it is never selected. The last total is left out of the search, so the
        // result cannot pass the end.
        const double* const first = p.m_total;
        const double* const it = range::upper_bound(first, first + (p.m_size - 1), x);
        return static_cast<result_type>(it - first);
    }

private:

    param_type m_param;
};

} // namespace random
} // namespace vx
