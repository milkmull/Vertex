// Behaviour and quality tests for vertex/core/random.
// Fixed values for a given seed are checked in random_reproducibility.cpp.
//
// Every generator is seeded, so results never vary between runs. The limits are set at
// about a 1 in 1000 chance of a good generator exceeding them.

#include <cmath>
#include <cstddef>
#include <iterator>

#include "vertex/core/random/bernoulli_distribution.hpp"
#include "vertex/core/random/normal_distribution.hpp"
#include "vertex/core/random/rng.hpp"
#include "vertex/core/random/sample.hpp"
#include "vertex/core/random/shuffle.hpp"
#include "vertex/core/random/xoshiro.hpp"
#include "vertex_test/test.hpp"

using namespace vx;

namespace {

//=============================================================================
// statistics
//=============================================================================

// standard deviations for a one sided chance of 0.001
constexpr double Z = 3.09;
// standard deviations for a two sided chance of 0.001
constexpr double Z2 = 3.29;

// critical value of chi-squared with `df` degrees of freedom (Wilson-Hilferty)
double chi_limit(size_t df)
{
    const double k = static_cast<double>(df);
    const double t = 1.0 - 2.0 / (9.0 * k) + Z * std::sqrt(2.0 / (9.0 * k));
    return k * t * t * t;
}

// `expected` holds probabilities. Outcomes with probability 0 must never occur.
bool chi_squared_ok(const size_t* counts, const double* expected, size_t bins)
{
    size_t samples = 0;
    for (size_t i = 0; i < bins; ++i)
    {
        samples += counts[i];
    }

    double chi = 0.0;
    size_t used = 0;
    for (size_t i = 0; i < bins; ++i)
    {
        if (expected[i] == 0.0)
        {
            if (counts[i] != 0)
            {
                return false;
            }
            continue;
        }

        const double e = expected[i] * static_cast<double>(samples);
        const double diff = static_cast<double>(counts[i]) - e;
        chi += diff * diff / e;
        ++used;
    }

    return chi <= chi_limit(used - 1);
}

template <size_t BINS>
bool uniform_counts_ok(const size_t (&counts)[BINS])
{
    double expected[BINS];
    for (double& e : expected)
    {
        e = 1.0 / BINS;
    }
    return chi_squared_ok(counts, expected, BINS);
}

struct moments
{
    double n = 0, mean = 0, m2 = 0, m3 = 0, m4 = 0;

    // updated one value at a time, so a large mean does not swamp the spread
    void add(double x)
    {
        const double n1 = n++;
        const double delta = x - mean;
        const double dn = delta / n;
        const double dn2 = dn * dn;
        const double term = delta * dn * n1;
        mean += dn;
        m4 += term * dn2 * (n * n - 3 * n + 3) + 6 * dn2 * m2 - 4 * dn * m3;
        m3 += term * dn * (n - 2) - 3 * dn * m2;
        m2 += term;
    }

    double variance() const
    {
        return m2 / n;
    }
    double skewness() const
    {
        return std::sqrt(n) * m3 / std::pow(m2, 1.5);
    }
    double excess_kurtosis() const
    {
        return n * m4 / (m2 * m2) - 3.0;
    }
};

// pairs of values in [0, 1) should fill a grid evenly, which catches correlation
template <typename Next>
bool pairs_ok(Next next)
{
    size_t counts[16 * 16] = {};
    for (int i = 0; i < 200000; ++i)
    {
        const auto x = static_cast<size_t>(next() * 16.0);
        const auto y = static_cast<size_t>(next() * 16.0);
        ++counts[(x < 16 ? x : 15) * 16 + (y < 16 ? y : 15)];
    }
    return uniform_counts_ok(counts);
}

//=============================================================================
// engine quality
//=============================================================================

// every output bit is set about half the time
template <typename Engine>
bool bits_balanced(Engine engine)
{
    constexpr int bits = sizeof(typename Engine::result_type) * 8;
    constexpr int samples = 200000;

    size_t ones[bits] = {};
    for (int i = 0; i < samples; ++i)
    {
        const auto x = engine();
        for (int b = 0; b < bits; ++b)
        {
            ones[b] += (x >> b) & 1u;
        }
    }

    // a wider limit, as this is up to 64 checks
    const double limit = 4.2 * std::sqrt(samples * 0.25);
    for (int b = 0; b < bits; ++b)
    {
        if (std::fabs(static_cast<double>(ones[b]) - samples * 0.5) > limit)
        {
            return false;
        }
    }
    return true;
}

template <typename Engine>
bool bytes_uniform(Engine engine)
{
    constexpr int bytes = sizeof(typename Engine::result_type);
    size_t counts[256] = {};
    for (int i = 0; i < 200000; ++i)
    {
        const auto x = engine();
        for (int b = 0; b < bytes; ++b)
        {
            ++counts[(x >> (b * 8)) & 0xFF];
        }
    }
    return uniform_counts_ok(counts);
}

// the top nibbles of consecutive outputs are independent
template <typename Engine>
bool consecutive_independent(Engine engine)
{
    constexpr int shift = sizeof(typename Engine::result_type) * 8 - 4;
    size_t counts[256] = {};
    for (int i = 0; i < 200000; ++i)
    {
        const auto a = static_cast<size_t>(engine() >> shift);
        const auto b = static_cast<size_t>(engine() >> shift);
        ++counts[a * 16 + b];
    }
    return uniform_counts_ok(counts);
}

//=============================================================================
// distribution quality
//=============================================================================

template <size_t BINS, typename T, typename RNG>
bool uniform_int_ok(RNG& rng, T lo, T hi)
{
    random::uniform_int_distribution<T> dist(lo, hi);
    using U = typename traits::make_unsigned<T>::type;

    // number of values in the range, minus one
    const double span = static_cast<double>(static_cast<U>(static_cast<U>(hi) - static_cast<U>(lo)));

    size_t counts[BINS] = {};
    for (int i = 0; i < 200000; ++i)
    {
        const T x = dist(rng);
        if (x < lo || x > hi)
        {
            return false;
        }
        const auto offset = static_cast<double>(static_cast<U>(static_cast<U>(x) - static_cast<U>(lo)));
        const auto bin = static_cast<size_t>(offset / (span + 1.0) * BINS);
        ++counts[bin < BINS ? bin : BINS - 1];
    }

    // bins hold unequal numbers of values when the range does not divide evenly
    double expected[BINS];
    for (size_t k = 0; k < BINS; ++k)
    {
        const double first = std::ceil(static_cast<double>(k) * (span + 1.0) / BINS);
        const double last = std::ceil(static_cast<double>(k + 1) * (span + 1.0) / BINS);
        expected[k] = (last - first) / (span + 1.0);
    }
    return chi_squared_ok(counts, expected, BINS);
}

template <typename T, typename RNG>
bool uniform_real_ok(RNG& rng, T lo, T hi)
{
    random::uniform_real_distribution<T> dist(lo, hi);
    const double width = static_cast<double>(hi) - static_cast<double>(lo);

    size_t counts[50] = {};
    moments m;
    constexpr int samples = 200000;

    for (int i = 0; i < samples; ++i)
    {
        const T x = dist(rng);
        if (x < lo || x >= hi)
        {
            return false;
        }
        const double unit = (static_cast<double>(x) - static_cast<double>(lo)) / width;
        const auto bin = static_cast<size_t>(unit * 50.0);
        ++counts[bin < 50 ? bin : 49];
        m.add(unit);
    }

    const bool mean_ok = std::fabs(m.mean - 0.5) <= Z2 * std::sqrt(1.0 / 12.0 / samples);
    const bool var_ok = std::fabs(m.variance() - 1.0 / 12.0) <= Z2 * std::sqrt(1.0 / 180.0 / samples);
    return uniform_counts_ok(counts) && mean_ok && var_ok;
}

template <typename RNG>
bool bernoulli_ok(RNG& rng, double p)
{
    random::bernoulli_distribution dist(p);
    constexpr int samples = 200000;
    int hits = 0;
    for (int i = 0; i < samples; ++i)
    {
        hits += dist(rng) ? 1 : 0;
    }
    return std::fabs(hits - samples * p) <= Z2 * std::sqrt(samples * p * (1.0 - p));
}

// moments, shape of the whole curve, and tails
template <typename T, typename RNG>
bool normal_ok(RNG& rng, double mean, double stddev)
{
    random::normal_distribution<T> dist(static_cast<T>(mean), static_cast<T>(stddev));
    constexpr int samples = 200000;

    moments m;
    size_t counts[20] = {};
    size_t beyond[4] = {}; // further than 1, 2, 3 and 4 deviations

    for (int i = 0; i < samples; ++i)
    {
        const double z = (static_cast<double>(dist(rng)) - mean) / stddev;
        m.add(z);

        // mapping through the cumulative distribution must give uniform values
        const double u = 0.5 * std::erfc(-z / std::sqrt(2.0));
        const auto bin = static_cast<size_t>(u * 20.0);
        ++counts[bin < 20 ? bin : 19];

        for (int k = 0; k < 4; ++k)
        {
            beyond[k] += std::fabs(z) > k + 1 ? 1 : 0;
        }
    }

    for (int k = 0; k < 4; ++k)
    {
        const double p = std::erfc((k + 1) / std::sqrt(2.0));
        const double spread = std::sqrt(samples * p * (1.0 - p));
        if (std::fabs(static_cast<double>(beyond[k]) - samples * p) > Z2 * spread + 1.0)
        {
            return false;
        }
    }

    const double n = samples;
    return uniform_counts_ok(counts) &&
        std::fabs(m.mean) <= Z2 * std::sqrt(1.0 / n) &&
        std::fabs(m.variance() - 1.0) <= Z2 * std::sqrt(2.0 / n) &&
        std::fabs(m.skewness()) <= Z2 * std::sqrt(6.0 / n) &&
        std::fabs(m.excess_kurtosis()) <= Z2 * std::sqrt(24.0 / n);
}

// all N! orderings are equally likely, which is stronger than checking positions
template <size_t N, size_t ORDERINGS, typename RNG>
bool shuffle_ok(RNG& rng)
{
    size_t counts[ORDERINGS] = {};
    for (size_t i = 0; i < ORDERINGS * 1000; ++i)
    {
        int v[N];
        for (size_t k = 0; k < N; ++k)
        {
            v[k] = static_cast<int>(k);
        }
        random::shuffle(v, v + N, rng);

        // index of this ordering among all of them
        size_t index = 0;
        for (size_t a = 0; a < N; ++a)
        {
            size_t smaller = 0;
            for (size_t b = a + 1; b < N; ++b)
            {
                smaller += v[b] < v[a] ? 1 : 0;
            }
            index = index * (N - a) + smaller;
        }
        ++counts[index];
    }
    return uniform_counts_ok(counts);
}

// Still a permutation, and values end up anywhere: where each tenth of the input lands
// is spread evenly over the tenths of the output
template <typename RNG>
bool long_shuffle_ok(RNG& rng, int size)
{
    static int values[100001];
    static bool seen[100001];
    size_t counts[100] = {};

    for (int round = 0; round < 20; ++round)
    {
        for (int i = 0; i < size; ++i)
        {
            values[i] = i;
            seen[i] = false;
        }
        random::shuffle(values, values + size, rng);

        for (int i = 0; i < size; ++i)
        {
            const int v = values[i];
            if (v < 0 || v >= size || seen[v])
            {
                return false;
            }
            seen[v] = true;

            const auto from = static_cast<size_t>(static_cast<long long>(v) * 10 / size);
            const auto to = static_cast<size_t>(static_cast<long long>(i) * 10 / size);
            ++counts[from * 10 + to];
        }
    }
    return uniform_counts_ok(counts);
}

// a random access iterator that is not a pointer, walking backwards through memory
struct reverse_index
{
    using iterator_category = std::random_access_iterator_tag;
    using value_type = int;
    using difference_type = std::ptrdiff_t;
    using pointer = int*;
    using reference = int&;

    int* last;

    int& operator*() const
    {
        return *last;
    }
    reverse_index operator+(difference_type n) const
    {
        return { last - n };
    }
    reverse_index operator-(difference_type n) const
    {
        return { last + n };
    }
};

// a generator with a range that is not a power of two, and smaller than int types
struct tiny_engine
{
    using result_type = uint32_t;
    static constexpr result_type min()
    {
        return 1;
    }
    static constexpr result_type max()
    {
        return 1000;
    }

    random::pcg32 source;

    result_type operator()()
    {
        uint32_t x = source() >> 22;
        while (x >= 1000)
        {
            x = source() >> 22;
        }
        return x + 1;
    }
};

// the first output of a new generator for each seed in turn
struct seed_walker
{
    using result_type = uint32_t;

    uint32_t seed = 0;

    result_type operator()()
    {
        return random::pcg32(seed++)();
    }
};

struct counting_source
{
    uint64_t next = 100;
    uint64_t operator()()
    {
        return next++;
    }
};

struct fixed_source
{
    uint64_t operator()() const
    {
        return 42;
    }
};

} // namespace

//=============================================================================
// the checks themselves
//=============================================================================

VX_TEST_CASE(checks_reject_bad_generators)
{
    random::pcg32 rng(1);

    VX_SECTION("modulo bias");
    {
        // 2^32 % (3 * 2^30) makes the first third twice as likely
        size_t counts[3] = {};
        for (int i = 0; i < 100000; ++i)
        {
            ++counts[(rng() % 0xC0000000u) >> 30];
        }
        VX_CHECK(!uniform_counts_ok(counts));
    }

    VX_SECTION("correlated pairs");
    {
        double last = 0.0;
        int turn = 0;
        random::uniform_real_distribution<double> dist;
        VX_CHECK(!pairs_ok([&]()
            { return (turn++ % 2) ? last * 0.9 + 0.1 * dist(rng) : (last = dist(rng)); }));
    }

    VX_SECTION("biased shuffle");
    {
        // swapping every position with any position is a common mistake
        size_t counts[6] = {};
        random::uniform_int_distribution<int> any(0, 2);
        for (int i = 0; i < 60000; ++i)
        {
            int v[3] = { 0, 1, 2 };
            for (int k = 0; k < 3; ++k)
            {
                const int j = any(rng);
                const int t = v[k];
                v[k] = v[j];
                v[j] = t;
            }
            ++counts[v[0] * 2 + (v[1] > v[2] ? 1 : 0)];
        }
        VX_CHECK(!uniform_counts_ok(counts));
    }
}

//=============================================================================
// engines
//=============================================================================

VX_TEST_CASE(engine_quality)
{
    VX_SECTION("pcg32");
    {
        VX_CHECK(bits_balanced(random::pcg32(1)));
        VX_CHECK(bytes_uniform(random::pcg32(2)));
        VX_CHECK(consecutive_independent(random::pcg32(3)));
    }

    VX_SECTION("xoshiro256++");
    {
        VX_CHECK(bits_balanced(random::xoshiro256pp(1)));
        VX_CHECK(bytes_uniform(random::xoshiro256pp(2)));
        VX_CHECK(consecutive_independent(random::xoshiro256pp(3)));
    }

    VX_SECTION("neighbouring seeds are unrelated");
    {
        VX_CHECK(consecutive_independent(seed_walker{}));
    }
}

//=============================================================================
// uniform int
//=============================================================================

VX_TEST_CASE(uniform_int)
{
    random::pcg32 small(11);
    random::xoshiro256pp wide(12);

    VX_SECTION("endpoints");
    {
        random::uniform_int_distribution<int> one(7, 7);
        random::uniform_int_distribution<int8_t> narrow(-2, 2);
        bool seen[5] = {};
        for (int i = 0; i < 1000; ++i)
        {
            VX_CHECK(one(small) == 7);
            const int x = narrow(small);
            VX_CHECK(x >= -2 && x <= 2);
            seen[x + 2] = true;
        }
        VX_CHECK(seen[0] && seen[1] && seen[2] && seen[3] && seen[4]);
    }

    VX_SECTION("types and ranges");
    {
        VX_CHECK((uniform_int_ok<10, int8_t>(small, -128, 127)));
        VX_CHECK((uniform_int_ok<7, int32_t>(small, -3, 3)));
        VX_CHECK((uniform_int_ok<16, uint32_t>(small, 0u, 0xFFFFFFFFu)));
        VX_CHECK((uniform_int_ok<16, int32_t>(small, -2147483647 - 1, 2147483647)));
        VX_CHECK((uniform_int_ok<10, int64_t>(small, -5000000000000ll, 5000000000000ll)));
        VX_CHECK((uniform_int_ok<16, uint64_t>(small, 0ull, 0xFFFFFFFFFFFFFFFFull)));
        VX_CHECK((uniform_int_ok<10, uint64_t>(wide, 0ull, 999ull)));
        VX_CHECK((uniform_int_ok<10, uint64_t>(wide, 0ull, 10000000000ull)));
    }

    VX_SECTION("ranges where bias would show");
    {
        VX_CHECK((uniform_int_ok<3, uint32_t>(small, 0u, 0xBFFFFFFFu)));
        VX_CHECK((uniform_int_ok<3, uint32_t>(wide, 0u, 0xBFFFFFFFu)));
        VX_CHECK((uniform_int_ok<3, uint64_t>(small, 0ull, 0xBFFFFFFFFFFFFFFFull)));
        VX_CHECK((uniform_int_ok<3, uint64_t>(wide, 0ull, 0xBFFFFFFFFFFFFFFFull)));
    }

    VX_SECTION("generator with an awkward range");
    {
        tiny_engine tiny;
        VX_CHECK((uniform_int_ok<7, uint32_t>(tiny, 0u, 6u)));
        VX_CHECK((uniform_int_ok<10, uint32_t>(tiny, 0u, 999999u)));
        VX_CHECK(uniform_real_ok<double>(tiny, 0.0, 1.0));
    }
}

//=============================================================================
// real, bernoulli, normal
//=============================================================================

VX_TEST_CASE(uniform_real)
{
    random::pcg32 small(21);
    random::xoshiro256pp wide(22);

    VX_SECTION("quality");
    {
        VX_CHECK(uniform_real_ok<float>(small, 0.0f, 1.0f));
        VX_CHECK(uniform_real_ok<float>(small, -100.0f, 250.0f));
        VX_CHECK(uniform_real_ok<double>(small, 0.0, 1.0));
        VX_CHECK(uniform_real_ok<double>(wide, -1e9, 1e9));

        random::uniform_real_distribution<double> unit;
        VX_CHECK(pairs_ok([&]()
            { return unit(small); }));
        VX_CHECK(pairs_ok([&]()
            { return unit(wide); }));
    }

    VX_SECTION("never returns the upper bound");
    {
        random::uniform_real_distribution<float> sliver(1.0f, 1.00000011920928955078125f);
        for (int i = 0; i < 1000; ++i)
        {
            VX_CHECK(sliver(small) == 1.0f);
        }
    }

    VX_SECTION("range wider than the type");
    {
        random::uniform_real_distribution<float> huge(-3e38f, 3e38f);
        int negative = 0;
        for (int i = 0; i < 10000; ++i)
        {
            const float x = huge(small);
            VX_CHECK(x >= -3e38f && x < 3e38f);
            negative += x < 0.0f ? 1 : 0;
        }
        VX_CHECK(negative > 4800 && negative < 5200);
    }
}

VX_TEST_CASE(bernoulli)
{
    random::pcg32 rng(31);

    VX_SECTION("proportions");
    {
        VX_CHECK(bernoulli_ok(rng, 0.5));
        VX_CHECK(bernoulli_ok(rng, 0.01));
        VX_CHECK(bernoulli_ok(rng, 0.75));
        VX_CHECK(bernoulli_ok(rng, 0.999));
    }

    VX_SECTION("certain outcomes");
    {
        random::bernoulli_distribution never(0.0);
        random::bernoulli_distribution always(1.0);
        for (int i = 0; i < 10000; ++i)
        {
            VX_CHECK(!never(rng));
            VX_CHECK(always(rng));
        }
    }
}

VX_TEST_CASE(normal)
{
    random::pcg32 small(41);
    random::xoshiro256pp wide(42);

    VX_SECTION("shape");
    {
        VX_CHECK(normal_ok<float>(small, 0.0, 1.0));
        VX_CHECK(normal_ok<double>(small, 0.0, 1.0));
        VX_CHECK(normal_ok<double>(wide, -250.0, 0.001));
        VX_CHECK(normal_ok<double>(wide, 1e6, 1.0));
    }

    VX_SECTION("consecutive values are independent");
    {
        // values are made two at a time
        random::normal_distribution<double> dist;
        VX_CHECK(pairs_ok([&]()
            { return 0.5 * std::erfc(-dist(small) / std::sqrt(2.0)); }));
    }

    VX_SECTION("zero deviation and reset");
    {
        random::normal_distribution<double> flat(5.0, 0.0);
        for (int i = 0; i < 100; ++i)
        {
            VX_CHECK(flat(small) == 5.0);
        }

        // reset drops the saved second value
        random::pcg32 a(9), b(9);
        random::normal_distribution<double> x, y;
        const double first = x(a);
        x(a);
        x.reset();
        VX_CHECK(y(b) == first);
        y.reset();
        VX_CHECK(x(a) == y(b));
    }
}

//=============================================================================
// discrete
//=============================================================================

VX_TEST_CASE(discrete)
{
    random::pcg32 rng(51);
    using dist_type = random::discrete_distribution<int, 8>;

    VX_SECTION("weights");
    {
        dist_type dist({ 1.0, 0.0, 2.0, 5.0, 0.0 });
        VX_CHECK(dist.size() == 5 && dist.capacity() == 8);
        VX_CHECK(dist.min() == 0 && dist.max() == 4);
        VX_CHECK(dist.total_weight() == 8.0);
        VX_CHECK(dist.probability(0) == 0.125 && dist.probability(1) == 0.0);
        VX_CHECK(dist.probability(2) == 0.25 && dist.probability(3) == 0.625);

        size_t counts[5] = {};
        for (int i = 0; i < 200000; ++i)
        {
            const int x = dist(rng);
            VX_CHECK(x >= 0 && x < 5);
            ++counts[x];
        }
        const double expected[5] = { 0.125, 0.0, 0.25, 0.625, 0.0 };
        VX_CHECK(chi_squared_ok(counts, expected, 5));
    }

    VX_SECTION("one outcome");
    {
        dist_type none;
        dist_type one({ 3.0 });
        for (int i = 0; i < 1000; ++i)
        {
            VX_CHECK(none(rng) == 0);
            VX_CHECK(one(rng) == 0);
        }
        VX_CHECK(none.size() == 1 && one.size() == 1);
    }

    VX_SECTION("assign");
    {
        const int three[3] = { 1, 2, 3 };
        const int nine[9] = { 1, 1, 1, 1, 1, 1, 1, 1, 1 };

        dist_type dist;
        VX_CHECK(dist.assign(three, three + 3));
        VX_CHECK(dist.size() == 3 && dist.total_weight() == 6.0);
        VX_CHECK(!dist.assign(nine, nine + 9));
        VX_CHECK(dist.size() == 3 && dist.total_weight() == 6.0);
        VX_CHECK(dist == dist_type({ 1.0, 2.0, 3.0 }));
        VX_CHECK(dist != dist_type({ 2.0, 4.0, 6.0 }));
        VX_CHECK(dist.assign(nine, nine + 8));
        VX_CHECK(dist.size() == 8);
        VX_CHECK(dist.assign(nine, nine));
        VX_CHECK(dist.size() == 1);
    }

    VX_SECTION("weights from a function");
    {
        // evaluated at 0.5, 1.5, 2.5 and 3.5
        dist_type dist(4, 0.0, 4.0, [](double x)
            { return x; });
        VX_CHECK(dist.size() == 4 && dist.total_weight() == 8.0);
        VX_CHECK(dist.probability(0) == 0.0625 && dist.probability(3) == 0.4375);
    }
}

//=============================================================================
// algorithms
//=============================================================================

VX_TEST_CASE(algorithms)
{
    random::pcg32 rng(61);

    VX_SECTION("shuffle");
    {
        VX_CHECK((shuffle_ok<3, 6>(rng)));
        VX_CHECK((shuffle_ok<4, 24>(rng)));
        VX_CHECK((shuffle_ok<5, 120>(rng)));

        random::xoshiro256pp wide(62);
        VX_CHECK((shuffle_ok<4, 24>(wide)));
        VX_CHECK((shuffle_ok<5, 120>(wide)));

        // takes the one position per draw path
        tiny_engine tiny;
        VX_CHECK((shuffle_ok<4, 24>(tiny)));

        VX_CHECK(long_shuffle_ok(rng, 16384));
        VX_CHECK(long_shuffle_ok(rng, 16385));
        VX_CHECK(long_shuffle_ok(wide, 100001));

        int empty[1] = { 5 };
        random::shuffle(empty, empty, rng);
        random::shuffle(empty, empty + 1, rng);
        VX_CHECK(empty[0] == 5);
    }

    VX_SECTION("sample");
    {
        const int population[10] = { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9 };
        size_t counts[10] = {};
        for (int i = 0; i < 20000; ++i)
        {
            int out[10] = {};
            VX_CHECK(random::sample(population, population + 10, out, 10, rng) == out + 10);
            for (const int x : out)
            {
                ++counts[x];
            }
        }
        VX_CHECK(uniform_counts_ok(counts));

        int untouched = -1;
        VX_CHECK(random::sample(population, population, &untouched, 3, rng) == &untouched);
        VX_CHECK(random::sample(population, population + 10, &untouched, 0, rng) == &untouched);
        VX_CHECK(untouched == -1);
    }

    VX_SECTION("weighted sample");
    {
        const int population[3] = { 10, 20, 30 };
        random::discrete_distribution<int, 3> weights({ 1.0, 0.0, 3.0 });
        size_t counts[3] = {};
        for (int i = 0; i < 100000; ++i)
        {
            int x = 0;
            random::sample(population, population + 3, &x, 1, weights, rng);
            ++counts[x / 10 - 1];
        }
        const double expected[3] = { 0.25, 0.0, 0.75 };
        VX_CHECK(chi_squared_ok(counts, expected, 3));
    }

    VX_SECTION("pointer and size forms match the range forms");
    {
        int a[50], b[50], c[50];
        for (int i = 0; i < 50; ++i)
        {
            a[i] = b[i] = i;
            c[i] = 49 - i; // read backwards, so it starts in the same order
        }

        random::pcg32 ra(9), rb(9), rc(9);
        random::shuffle(a, a + 50, ra);
        random::shuffle(b, 50, rb);
        random::shuffle_n(reverse_index{ c + 49 }, 50, rc);
        for (int i = 0; i < 50; ++i)
        {
            VX_CHECK(a[i] == b[i]);
            VX_CHECK(a[i] == c[49 - i]);
        }

        const int population[7] = { 1, 2, 3, 4, 5, 6, 7 };
        int x[20], y[20], z[20];
        random::sample(population, population + 7, x, 20, ra);
        VX_CHECK(random::sample(population, 7, y, 20, rb) == y + 20);
        VX_CHECK(random::sample_n(population, 7, z, 20, rc) == z + 20);
        for (int i = 0; i < 20; ++i)
        {
            VX_CHECK(x[i] == y[i] && x[i] == z[i]);
        }

        random::discrete_distribution<int, 7> weights({ 1, 0, 2, 0, 3, 0, 4 });
        random::sample(population, population + 7, x, 20, weights, ra);
        random::sample(population, 7, y, 20, weights, rb);
        random::sample_n(population, 7, z, 20, weights, rc);
        for (int i = 0; i < 20; ++i)
        {
            VX_CHECK(x[i] == y[i] && x[i] == z[i]);
            VX_CHECK(x[i] % 2 == 1);
        }

        VX_CHECK(random::sample(population, 0, x, 3, ra) == x);
    }
}

//=============================================================================
// rng
//=============================================================================

VX_TEST_CASE(rng)
{
    VX_SECTION("seeding");
    {
        random::gen a(42);
        random::pcg32 b(42);
        VX_CHECK(a() == b());

        // all 64 bits of the seed are used
        random::gen high(0x100000001ull), low(1ull);
        VX_CHECK(high() != low());

        random::basic_rng<random::xoshiro256pp> x(7);
        random::xoshiro256pp y(7);
        VX_CHECK(x() == y());
    }

    VX_SECTION("seed sources");
    {
        random::basic_rng<random::pcg32, fixed_source> fixed;
        VX_CHECK(fixed.seed() == 42);
        VX_CHECK(fixed() == random::pcg32(42)());

        counting_source source;
        random::gen a(0);
        VX_CHECK(a.seed_from(source) == 100);
        VX_CHECK(a.seed_from(source) == 101);

        // the default gives a new seed each time, and it can be replayed
        random::gen b;
        const uint64_t first = b.seed();
        const uint32_t value = b();
        VX_CHECK(b.seed() != first);
        b.seed(first);
        VX_CHECK(b() == value);
    }

    VX_SECTION("helpers stay in range");
    {
        random::gen g(71);
        for (int i = 0; i < 10000; ++i)
        {
            const float f = g.randf();
            const double d = g.randf<double>();
            VX_CHECK(f >= 0.0f && f < 1.0f && d >= 0.0 && d < 1.0);

            const int r = g.randi_range(-3, 3);
            VX_CHECK(r >= -3 && r <= 3);

            const double v = g.randf_range(2.0, 3.0);
            VX_CHECK(v >= 2.0 && v < 3.0);

            const char c = g.ascii();
            VX_CHECK(c >= 32 && c <= 126);
        }
    }
}

int main()
{
    VX_RUN_TESTS();
    return 0;
}
