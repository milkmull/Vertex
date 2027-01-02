#pragma once

#include "vertex/base/error/assert.hpp"
#include "vertex/base/limits.hpp"
#include "vertex/base/traits/is_floating_point.hpp"
#include "vertex/base/types.hpp"
#include "vertex/core/random/generate_canonical.hpp"
#include "vertex/cpu/optimizer.hpp"

namespace vx {
namespace random {

// https://github.com/gcc-mirror/gcc/blob/7e1d9f58858153bee4bcbab45aa862442859d958/libstdc%2B%2B-v3/include/bits/random.h#L1880

template <typename T = double>
class uniform_real_distribution
{
    static_assert(traits::is_floating_point<T>::value, "T must be an floating point type");

public:

    using result_type = T;

    struct param_type
    {
        using distribution_type = uniform_real_distribution<T>;

        param_type() noexcept : param_type(0)
        {}

        explicit param_type(T min_value, T max_value = static_cast<T>(1)) noexcept
            : m_a(min_value), m_b(max_value)
        {
            VX_ASSERT(m_a <= m_b);
        }

        result_type a() const noexcept
        {
            return m_a;
        }

        result_type b() const noexcept
        {
            return m_b;
        }

        friend bool operator==(const param_type& lhs, const param_type& rhs) noexcept
        {
            return lhs.m_a == rhs.m_a && lhs.m_b == rhs.m_b;
        }

        friend bool operator!=(const param_type& lhs, const param_type& rhs) noexcept
        {
            return !(lhs == rhs);
        }

    private:

        result_type m_a;
        result_type m_b;
    };

public:

    uniform_real_distribution() noexcept : uniform_real_distribution(0)
    {}

    explicit uniform_real_distribution(T min_value, T max_value = static_cast<T>(1)) noexcept
        : m_param(min_value, max_value)
    {}

    explicit uniform_real_distribution(const param_type& p) noexcept : m_param(p)
    {}

    result_type a() const noexcept
    {
        return m_param.a();
    }

    result_type b() const noexcept
    {
        return m_param.b();
    }

    param_type param() const noexcept
    {
        return m_param;
    }

    void param(const param_type& p) noexcept
    {
        m_param = p;
    }

    result_type min() const noexcept
    {
        return a();
    }

    result_type max() const noexcept
    {
        return b();
    }

    result_type range() const noexcept
    {
        return max() - min();
    }

    void reset() noexcept
    {}

    friend bool operator==(
        const uniform_real_distribution& lhs,
        const uniform_real_distribution& rhs) noexcept
    {
        return lhs.m_param == rhs.m_param;
    }

    friend bool operator!=(
        const uniform_real_distribution& lhs,
        const uniform_real_distribution& rhs) noexcept
    {
        return !(lhs == rhs);
    }

    template <typename RNG>
    result_type operator()(RNG& rng)
    {
        return operator()(rng, m_param);
    }

    template <typename RNG>
    result_type operator()(RNG& rng, const param_type& p);

private:

    param_type m_param;
};

template <typename T>
template <typename RNG>
typename uniform_real_distribution<T>::result_type uniform_real_distribution<T>::operator()(RNG& rng, const param_type& p)
{
    const T a = p.a();
    const T b = p.b();
    const T range = b - a;
    const bool overflows = !(range <= std::numeric_limits<T>::max());

    T ret;
    do
    {
        const T x = random::generate_canonical<T, std::numeric_limits<T>::digits, RNG>(rng);

        // Map [0, 1) to [a, b)
        ret = overflows
            ? (cpu::fp_barrier(a * (static_cast<T>(1) - x)) + cpu::fp_barrier(b * x))
            : (a + cpu::fp_barrier(x * range));

        // rounding can land on b, so draw again
    } while (ret >= b && a < b);

    return ret;
}

} // namespace random
} // namespace vx
