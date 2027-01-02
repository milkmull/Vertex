#pragma once

#include "vertex/base/error/assert.hpp"
#include "vertex/base/limits.hpp"
#include "vertex/base/bit.hpp"
#include "vertex/base/math/sqrt.hpp"
#include "vertex/core/random/generate_canonical.hpp"
#include "vertex/base/traits/conditional.hpp"
#include "vertex/base/traits/is_same.hpp"
#include "vertex/base/traits/is_floating_point.hpp"
#include "vertex/base/traits/is_integral.hpp"
#include "vertex/base/traits/is_unsigned.hpp"
#include "vertex/base/types.hpp"
#include "vertex/cpu/optimizer.hpp"

namespace vx {
namespace random {

namespace detail {

// Natural log for positive normal doubles, from fdlibm (e_log.c, Sun Microsystems).
// The platform log() differs in the last bit between math libraries, which would
// make the same seed give different values.
inline double reproducible_log(const double value) noexcept
{
    constexpr double ln2_hi = 6.93147180369123816490e-01;
    constexpr double ln2_lo = 1.90821492927058770002e-10;
    constexpr double lg1 = 6.666666666666735130e-01;
    constexpr double lg2 = 3.999999999940941908e-01;
    constexpr double lg3 = 2.857142874366239149e-01;
    constexpr double lg4 = 2.222219843214978396e-01;
    constexpr double lg5 = 1.818357216161805012e-01;
    constexpr double lg6 = 1.531383769920937332e-01;
    constexpr double lg7 = 1.479819860511658591e-01;

    // split into 2^k * m, with m in [sqrt(2) / 2, sqrt(2))
    const uint64_t bits = bit::bit_cast<uint64_t>(value);
    const uint64_t mantissa = bits & 0x000FFFFFFFFFFFFFull;
    const uint64_t high = (mantissa + 0x00095F6400000000ull) & 0x0010000000000000ull;
    const int k = static_cast<int>(bits >> 52) - 1023 + static_cast<int>(high >> 52);
    const double m = bit::bit_cast<double>(mantissa | (high ^ 0x3FF0000000000000ull));

    const double f = m - 1.0;
    const double s = f / (2.0 + f);
    const double z = cpu::fp_barrier(s * s);
    const double w = cpu::fp_barrier(z * z);
    const double t1 = cpu::fp_barrier(w * (lg2 + cpu::fp_barrier(w * (lg4 + cpu::fp_barrier(w * lg6)))));
    const double t2 = cpu::fp_barrier(z * (lg1 + cpu::fp_barrier(w * (lg3 + cpu::fp_barrier(w * (lg5 + cpu::fp_barrier(w * lg7)))))));
    const double r = t2 + t1;
    const double hfsq = cpu::fp_barrier(0.5 * f * f);
    const double dk = static_cast<double>(k);

    return cpu::fp_barrier(dk * ln2_hi) - ((hfsq - (cpu::fp_barrier(s * (hfsq + r)) + cpu::fp_barrier(dk * ln2_lo))) - f);
}

// The float version, from the same source (e_logf.c, as in FreeBSD and musl)
inline float reproducible_log(const float value) noexcept
{
    constexpr float ln2_hi = 6.9313812256e-01f;
    constexpr float ln2_lo = 9.0580006145e-06f;
    constexpr float lg1 = 0.66666662693023681640625f;
    constexpr float lg2 = 0.4000097215175628662109375f;
    constexpr float lg3 = 0.2849878668785095214843750f;
    constexpr float lg4 = 0.2427907884120941162109375f;

    // split into 2^k * m, with m in [sqrt(2) / 2, sqrt(2))
    const uint32_t bits = bit::bit_cast<uint32_t>(value) + (0x3F800000u - 0x3F3504F3u);
    const int k = static_cast<int>(bits >> 23) - 127;
    const float m = bit::bit_cast<float>((bits & 0x007FFFFFu) + 0x3F3504F3u);

    const float f = m - 1.0f;
    const float s = f / (2.0f + f);
    const float z = cpu::fp_barrier(s * s);
    const float w = cpu::fp_barrier(z * z);
    const float t1 = cpu::fp_barrier(w * (lg2 + cpu::fp_barrier(w * lg4)));
    const float t2 = cpu::fp_barrier(z * (lg1 + cpu::fp_barrier(w * lg3)));
    const float r = t2 + t1;
    const float hfsq = cpu::fp_barrier(0.5f * f * f);
    const float dk = static_cast<float>(k);

    return cpu::fp_barrier(s * (hfsq + r)) + cpu::fp_barrier(dk * ln2_lo) - hfsq + f + cpu::fp_barrier(dk * ln2_hi);
}

} // namespace detail

// https://github.com/gcc-mirror/gcc/blob/master/libstdc%2B%2B-v3/include/bits/random.h#L2118

template <typename T = double>
class normal_distribution
{
    static_assert(traits::is_floating_point<T>::value, "T must be an floating point type");

public:

    using result_type = T;

    struct param_type
    {
        using distribution_type = normal_distribution<T>;

        param_type() noexcept : param_type(0)
        {}

        explicit param_type(T mean, T stddev = static_cast<T>(1)) noexcept
            : m_mean(mean), m_stddev(stddev)
        {
            VX_ASSERT(m_stddev >= static_cast<T>(0));
        }

        result_type mean() const noexcept
        {
            return m_mean;
        }

        result_type stddev() const noexcept
        {
            return m_stddev;
        }

        friend bool operator==(const param_type& lhs, const param_type& rhs) noexcept
        {
            return lhs.m_mean == rhs.m_mean && lhs.m_stddev == rhs.m_stddev;
        }

        friend bool operator!=(const param_type& lhs, const param_type& rhs) noexcept
        {
            return !(lhs == rhs);
        }

    private:

        result_type m_mean;
        result_type m_stddev;
    };

public:

    normal_distribution() noexcept : normal_distribution(0)
    {}

    explicit normal_distribution(T mean, T stddev = static_cast<T>(1)) noexcept
        : m_param(mean, stddev)
    {}

    explicit normal_distribution(const param_type& p) noexcept : m_param(p)
    {}

    result_type mean() const noexcept
    {
        return m_param.mean();
    }

    result_type stddev() const noexcept
    {
        return m_param.stddev();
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
        return std::numeric_limits<T>::lowest();
    }

    result_type max() const noexcept
    {
        return std::numeric_limits<T>::max();
    }

    void reset() noexcept
    {
        m_saved_available = false;
    }

    friend bool operator==(
        const normal_distribution& lhs,
        const normal_distribution& rhs) noexcept
    {
        return lhs.m_param == rhs.m_param;
    }

    friend bool operator!=(
        const normal_distribution& lhs,
        const normal_distribution& rhs) noexcept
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
    bool m_saved_available = false;
    T m_saved = static_cast<T>(0);
};

// https://github.com/gcc-mirror/gcc/blob/440be01b07941506d1c8819448bd17c8717d55f5/libstdc%2B%2B-v3/include/bits/random.tcc#L1809

// https://en.wikipedia.org/wiki/Box%E2%80%93Muller_transform

template <typename T>
template <typename RNG>
typename normal_distribution<T>::result_type normal_distribution<T>::operator()(RNG& rng, const param_type& p)
{
    using rng_type = typename RNG::result_type;

    static_assert(
        traits::is_integral<rng_type>::value && traits::is_unsigned<rng_type>::value,
        "RNG::result_type must be an unsigned integral type");

#define generate_canonical(rng) random::generate_canonical<result_type, std::numeric_limits<result_type>::digits, RNG>(rng)

    result_type ret;

    if (m_saved_available)
    {
        m_saved_available = false;
        ret = m_saved;
    }
    else
    {
        result_type x, y, r2;

        do
        {
            x = static_cast<result_type>(2) * generate_canonical(rng) - static_cast<result_type>(1);
            y = static_cast<result_type>(2) * generate_canonical(rng) - static_cast<result_type>(1);
            r2 = cpu::fp_barrier(x * x) + cpu::fp_barrier(y * y);

        } while (r2 > static_cast<result_type>(1) || r2 == static_cast<result_type>(0));

        // long double goes through double, so it gives the same values where it is wider
        using log_type = typename traits::conditional<traits::is_same<result_type, float>::value, float, double>::type;
        const result_type log_r2 = static_cast<result_type>(detail::reproducible_log(static_cast<log_type>(r2)));

        const result_type mult = math::sqrt(static_cast<result_type>(-2) *
            log_r2 / r2);
        ret = y * mult;

        m_saved = x * mult;
        m_saved_available = true;
    }

    ret = cpu::fp_barrier(ret * p.stddev()) + p.mean();
    return ret;

#undef generate_canonical
}

} // namespace random
} // namespace vx
