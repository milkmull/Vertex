// Compares vx::random with <random> for the common generators, distributions and
// algorithms. Build in Release. Each case makes 1000 draws.
//
// The distribution cases use the same vx::random::pcg32 on both sides, so only the
// distribution differs. The values themselves differ between the two, by design.

#include <algorithm>
#include <cstddef>
#include <iostream>
#include <random>
#include <string>
#include <vector>

#include "vertex/core/random/bernoulli_distribution.hpp"
#include "vertex/core/random/discrete_distribution.hpp"
#include "vertex/core/random/normal_distribution.hpp"
#include "vertex/core/random/pcg.hpp"
#include "vertex/core/random/shuffle.hpp"
#include "vertex/core/random/uniform_real_distribution.hpp"
#include "vertex/core/random/xoshiro.hpp"
#include "vertex_test/profiler.hpp"

using namespace vx;
using vx::test::do_not_optimize;

namespace {

constexpr int DRAWS = 1000;

template <typename Engine, typename Dist>
void draw(Engine& engine, Dist& dist)
{
    double sum = 0.0;
    for (int i = 0; i < DRAWS; ++i)
    {
        sum += static_cast<double>(dist(engine));
    }
    do_not_optimize(sum);
}

template <typename Engine>
void raw(Engine& engine)
{
    uint64_t sum = 0;
    for (int i = 0; i < DRAWS; ++i)
    {
        sum += engine();
    }
    do_not_optimize(sum);
}

template <typename StdDist, typename VxDist>
void compare_dist(vx::test::profiler& prof, const std::string& name, StdDist std_dist, VxDist vx_dist)
{
    random::pcg32 std_engine(1);
    random::pcg32 vx_engine(1);

    prof.compare(name, 500, "std", [&](size_t)
        { draw(std_engine, std_dist); }, "vx", [&](size_t)
        { draw(vx_engine, vx_dist); });
}

template <size_t N>
void compare_discrete(vx::test::profiler& prof)
{
    double weights[N];
    for (size_t i = 0; i < N; ++i)
    {
        weights[i] = static_cast<double>(1 + (i * 7) % 11);
    }

    compare_dist(prof, "discrete " + std::to_string(N) + " weights",
        std::discrete_distribution<int>(weights, weights + N),
        random::discrete_distribution<int, N>(weights, weights + N));
}

} // namespace

int main()
{
    vx::test::profiler prof;
    if (!prof.start("profile_random.csv"))
    {
        std::cerr << "could not open profile_random.csv\n";
        return 1;
    }

    //=========================================================================
    // engines
    //=========================================================================

    {
        std::mt19937 mt(1);
        std::minstd_rand minstd(1);
        random::pcg32 pcg(1);

        prof.compare("32 bit: mt19937 / pcg32", 500, "std", [&](size_t)
            { raw(mt); }, "vx", [&](size_t)
            { raw(pcg); });

        prof.compare("32 bit: minstd / pcg32", 500, "std", [&](size_t)
            { raw(minstd); }, "vx", [&](size_t)
            { raw(pcg); });

        std::mt19937_64 mt64(1);
        random::xoshiro256pp xoshiro(1);

        prof.compare("64 bit: mt19937_64 / xoshiro", 500, "std", [&](size_t)
            { raw(mt64); }, "vx", [&](size_t)
            { raw(xoshiro); });

        // seeding, then a single draw
        uint32_t seed = 0;
        prof.compare("seed: mt19937 / pcg32 x100", 100, "std", [&](size_t)
            { uint64_t s = 0; for (int i = 0; i < 100; ++i) { std::mt19937 e(seed++); s += e(); } do_not_optimize(s); }, "vx", [&](size_t)
            { uint64_t s = 0; for (int i = 0; i < 100; ++i) { random::pcg32 e(seed++); s += e(); } do_not_optimize(s); });
    }

    //=========================================================================
    // distributions
    //=========================================================================

    compare_dist(prof, "int [0, 9]",
        std::uniform_int_distribution<int>(0, 9), random::uniform_int_distribution<int>(0, 9));
    compare_dist(prof, "int [0, 3e9]",
        std::uniform_int_distribution<uint32_t>(0, 3000000000u), random::uniform_int_distribution<uint32_t>(0, 3000000000u));
    compare_dist(prof, "int full 32 bit",
        std::uniform_int_distribution<uint32_t>(0, 0xFFFFFFFFu), random::uniform_int_distribution<uint32_t>(0, 0xFFFFFFFFu));
    compare_dist(prof, "int64 [0, 1e12]",
        std::uniform_int_distribution<int64_t>(0, 1000000000000ll), random::uniform_int_distribution<int64_t>(0, 1000000000000ll));

    compare_dist(prof, "float [0, 1)",
        std::uniform_real_distribution<float>(0, 1), random::uniform_real_distribution<float>(0, 1));
    compare_dist(prof, "float [-5, 5)",
        std::uniform_real_distribution<float>(-5, 5), random::uniform_real_distribution<float>(-5, 5));
    compare_dist(prof, "double [0, 1)",
        std::uniform_real_distribution<double>(0, 1), random::uniform_real_distribution<double>(0, 1));

    compare_dist(prof, "bernoulli 0.3",
        std::bernoulli_distribution(0.3), random::bernoulli_distribution(0.3));

    compare_dist(prof, "normal float",
        std::normal_distribution<float>(0, 1), random::normal_distribution<float>(0, 1));
    compare_dist(prof, "normal double",
        std::normal_distribution<double>(0, 1), random::normal_distribution<double>(0, 1));

    compare_discrete<4>(prof);
    compare_discrete<16>(prof);
    compare_discrete<256>(prof);

    //=========================================================================
    // algorithms
    //=========================================================================

    {
        std::vector<int> std_values(DRAWS, 1);
        std::vector<int> vx_values(DRAWS, 1);
        random::pcg32 std_engine(1);
        random::pcg32 vx_engine(1);

        prof.compare("shuffle 1000", 500, "std", [&](size_t)
            { std::shuffle(std_values.begin(), std_values.end(), std_engine); do_not_optimize(std_values); }, "vx", [&](size_t)
            { random::shuffle(vx_values.data(), vx_values.data() + DRAWS, vx_engine); do_not_optimize(vx_values); });
    }

    prof.summary();
    return 0;
}
