// The same seed must give the same values on every platform and compiler.
//
// The expected values come from a separate implementation of these algorithms, checked
// against the published pcg32, splitmix64 and xoshiro256++ reference values. If one of
// these fails, saved seeds no longer replay: do not just update the numbers.

#include <cstring>

#include "vertex/core/random/bernoulli_distribution.hpp"
#include "vertex/core/random/normal_distribution.hpp"
#include "vertex/core/random/pcg.hpp"
#include "vertex/core/random/sample.hpp"
#include "vertex/core/random/shuffle.hpp"
#include "vertex/core/random/uniform_real_distribution.hpp"
#include "vertex/core/random/xoshiro.hpp"
#include "vertex_test/test.hpp"

using namespace vx;

namespace {

constexpr uint64_t SEED = 12345;

// FNV-1a over the bits of 100000 values
template <typename RNG, typename Dist>
uint64_t hash_run(RNG& rng, Dist& dist)
{
    uint64_t hash = 1469598103934665603ull;
    for (int i = 0; i < 100000; ++i)
    {
        const auto value = dist(rng);
        uint64_t bits = 0;
        if constexpr (sizeof(value) == 4)
        {
            uint32_t narrow = 0;
            std::memcpy(&narrow, &value, 4);
            bits = narrow;
        }
        else
        {
            std::memcpy(&bits, &value, 8);
        }
        hash = (hash ^ bits) * 1099511628211ull;
    }
    return hash;
}

uint64_t hash_values(const int* values, size_t count)
{
    uint64_t hash = 1469598103934665603ull;
    for (size_t i = 0; i < count; ++i)
    {
        hash = (hash ^ static_cast<uint64_t>(values[i])) * 1099511628211ull;
    }
    return hash;
}

} // namespace

VX_TEST_CASE(engines)
{
    VX_SECTION("pcg32 default seed");
    {
        const uint32_t expected[] = {
            676697322u, 420258633u, 3418632178u, 3595600211u, 3265791279u,
            257272927u, 3607051826u, 1330014364u, 1691133457u, 2692391003u
        };
        random::pcg32 rng;
        for (const auto x : expected)
        {
            VX_CHECK(rng() == x);
        }
    }
    VX_SECTION("pcg32 seeded");
    {
        const uint32_t expected[] = {
            1411482639u, 3165192603u, 3360792183u, 2433038347u, 628889468u,
            3778631550u, 2430531221u, 2504758782u, 1116223725u, 3013600377u
        };
        random::pcg32 rng(SEED);
        for (const auto x : expected)
        {
            VX_CHECK(rng() == x);
        }
    }
    VX_SECTION("pcg32 stream");
    {
        const uint32_t expected[] = {
            4127262169u, 3468701408u, 2272573525u, 4086873097u, 895617009u,
            3161984052u, 94145521u, 447918099u, 1788488733u, 952024273u
        };
        random::pcg32_stream rng(SEED, 54);
        for (const auto x : expected)
        {
            VX_CHECK(rng() == x);
        }
    }
    VX_SECTION("xoshiro256++ seeded");
    {
        const uint64_t expected[] = {
            0x8D948A82DEF8A568ull, 0x3477F953796702A0ull, 0x15CAA2FCE6DB8D69ull,
            0x2CEF8853C20C6DD0ull, 0x43FF3FFF9C039CD9ull, 0xB9C18B4A72333287ull,
            0x3BFB60E63D63CC32ull, 0xCD0AE50EDEAB4142ull
        };
        random::xoshiro256pp rng(SEED);
        for (const auto x : expected)
        {
            VX_CHECK(rng() == x);
        }
    }
    VX_SECTION("xoshiro256++ jump");
    {
        const uint64_t expected[] = {
            0xE4EBF8BA2DAF15F0ull, 0xE2B064868A4F356Dull, 0x98CC9D88FADE8767ull,
            0x0076457D1BC85B4Eull, 0x58EC3BA06DE9A766ull, 0xBABD4DD00048EFDFull,
            0x20AA438AB9E51A67ull, 0x92CD5C4C78DD933Dull
        };
        random::xoshiro256pp rng(SEED);
        rng.jump();
        for (const auto x : expected)
        {
            VX_CHECK(rng() == x);
        }
    }
    VX_SECTION("xoshiro256++ long jump");
    {
        const uint64_t expected[] = {
            0x944D9A4CB7962900ull, 0xE09121F7A3B650D3ull, 0x99D7FB3B685327B9ull,
            0x44C62FA8B53696E7ull, 0xE9B157A4FFC8F011ull, 0x4B7015746A69E6B3ull,
            0x571D75E025EC69F6ull, 0xB17999B97C3486DAull
        };
        random::xoshiro256pp rng(SEED);
        rng.long_jump();
        for (const auto x : expected)
        {
            VX_CHECK(rng() == x);
        }
    }
}

VX_TEST_CASE(uniform_int_pcg32)
{
    VX_SECTION("int8_t [-100, 100]");
    {
        const int8_t expected[] = {
            -34, 48, 57, 13, -71,
            76, 13, 17, -48, 41
        };
        random::pcg32 rng(SEED);
        random::uniform_int_distribution<int8_t> dist(-100, 100);
        for (const auto x : expected)
        {
            VX_CHECK(dist(rng) == x);
        }
    }
    VX_SECTION("uint8_t [0, 255]");
    {
        const uint8_t expected[] = {
            84, 188, 200, 145, 37,
            225, 144, 149, 66, 179
        };
        random::pcg32 rng(SEED);
        random::uniform_int_distribution<uint8_t> dist(0, 255);
        for (const auto x : expected)
        {
            VX_CHECK(dist(rng) == x);
        }
    }
    VX_SECTION("int32_t [-5, 5]");
    {
        const int32_t expected[] = {
            -2, 3, 3, 1, -4,
            4, 1, 1, -3, 2
        };
        random::pcg32 rng(SEED);
        random::uniform_int_distribution<int32_t> dist(-5, 5);
        for (const auto x : expected)
        {
            VX_CHECK(dist(rng) == x);
        }
    }
    VX_SECTION("uint32_t [0, 4294967295]");
    {
        const uint32_t expected[] = {
            1411482639u, 3165192603u, 3360792183u, 2433038347u, 628889468u,
            3778631550u, 2430531221u, 2504758782u, 1116223725u, 3013600377u
        };
        random::pcg32 rng(SEED);
        random::uniform_int_distribution<uint32_t> dist(0u, 4294967295u);
        for (const auto x : expected)
        {
            VX_CHECK(dist(rng) == x);
        }
    }
    VX_SECTION("uint32_t [10, 3000000010]");
    {
        const uint32_t expected[] = {
            985909244u, 2210861503u, 1699457663u, 2639343658u, 1697706456u,
            1749553808u, 779673275u, 729179026u, 447128527u, 718162246u
        };
        random::pcg32 rng(SEED);
        random::uniform_int_distribution<uint32_t> dist(10u, 3000000010u);
        for (const auto x : expected)
        {
            VX_CHECK(dist(rng) == x);
        }
    }
    VX_SECTION("uint64_t [0, 1000000000000]");
    {
        const uint64_t expected[] = {
            0x0000004CBCA9019Bull, 0x000000B69105380Bull, 0x00000022E139577Eull, 0x00000083954B95FEull, 0x0000003CB39FE479ull,
            0x0000004DD76C229Full, 0x000000D23E39289Full, 0x000000512627ABE8ull, 0x00000037F716337Bull, 0x0000003CE8C30572ull
        };
        random::pcg32 rng(SEED);
        random::uniform_int_distribution<uint64_t> dist(0x0000000000000000ull, 0x000000E8D4A51000ull);
        for (const auto x : expected)
        {
            VX_CHECK(dist(rng) == x);
        }
    }
    VX_SECTION("int64_t [-9223372036854775808, 9223372036854775807]");
    {
        const int64_t expected[] = {
            -3161100260312809061ll, 5211120480215709707ll, -6522312335217305730ll, 1215680071751931390ll, -4429227639946877831ll,
            -3115945361715486049ll, 7416143421439027359ll, -2777017383554405400ll, -4807453707420159109ll, -4397588036619926158ll
        };
        random::pcg32 rng(SEED);
        random::uniform_int_distribution<int64_t> dist((-9223372036854775807ll - 1), 9223372036854775807ll);
        for (const auto x : expected)
        {
            VX_CHECK(dist(rng) == x);
        }
    }
}

VX_TEST_CASE(uniform_int_xoshiro256pp)
{
    VX_SECTION("int8_t [-100, 100]");
    {
        const int8_t expected[] = {
            11, -59, -83, -65, -47,
            45, -53, 60, -22, 53
        };
        random::xoshiro256pp rng(SEED);
        random::uniform_int_distribution<int8_t> dist(-100, 100);
        for (const auto x : expected)
        {
            VX_CHECK(dist(rng) == x);
        }
    }
    VX_SECTION("uint8_t [0, 255]");
    {
        const uint8_t expected[] = {
            141, 52, 21, 44, 67,
            185, 59, 205, 100, 196
        };
        random::xoshiro256pp rng(SEED);
        random::uniform_int_distribution<uint8_t> dist(0, 255);
        for (const auto x : expected)
        {
            VX_CHECK(dist(rng) == x);
        }
    }
    VX_SECTION("int32_t [-5, 5]");
    {
        const int32_t expected[] = {
            1, -3, -5, -4, -3,
            2, -3, 3, -1, 3
        };
        random::xoshiro256pp rng(SEED);
        random::uniform_int_distribution<int32_t> dist(-5, 5);
        for (const auto x : expected)
        {
            VX_CHECK(dist(rng) == x);
        }
    }
    VX_SECTION("uint32_t [0, 4294967295]");
    {
        const uint32_t expected[] = {
            2375322243u, 880277843u, 365601532u, 753895507u, 1140801535u,
            3116469067u, 1006330086u, 3440043279u, 1687710290u, 3289534844u
        };
        random::xoshiro256pp rng(SEED);
        random::uniform_int_distribution<uint32_t> dist(0u, 4294967295u);
        for (const auto x : expected)
        {
            VX_CHECK(dist(rng) == x);
        }
    }
    VX_SECTION("uint32_t [10, 3000000010]");
    {
        const uint32_t expected[] = {
            614866980u, 526589938u, 2176828506u, 2402842482u, 1178852029u,
            2297713555u, 785375843u, 725971005u, 1209328017u, 1848787512u
        };
        random::xoshiro256pp rng(SEED);
        random::uniform_int_distribution<uint32_t> dist(10u, 3000000010u);
        for (const auto x : expected)
        {
            VX_CHECK(dist(rng) == x);
        }
    }
    VX_SECTION("uint64_t [0, 1000000000000]");
    {
        const uint64_t expected[] = {
            0x00000080C437DB86ull, 0x0000002FB84F25EDull, 0x00000013D1BD9276ull, 0x00000028DE66E4BCull, 0x0000003DD7CD3C8Eull,
            0x000000A8F1B2537Full, 0x000000368DA2AD53ull, 0x000000BA7C30DC80ull, 0x0000005B7DAF7550ull, 0x000000B253777BE8ull
        };
        random::xoshiro256pp rng(SEED);
        random::uniform_int_distribution<uint64_t> dist(0x0000000000000000ull, 0x000000E8D4A51000ull);
        for (const auto x : expected)
        {
            VX_CHECK(dist(rng) == x);
        }
    }
    VX_SECTION("int64_t [-9223372036854775808, 9223372036854775807]");
    {
        const int64_t expected[] = {
            978559313737459048ll, -5442607487739559264ll, -7653125409674130071ll, -5985415486432842288ll, -4323666750185693991ll,
            4161760682526847623ll, -4901217227473957838ll, 5551501342715625794ll, -1974711534773991081ll, 4905072537350941870ll
        };
        random::xoshiro256pp rng(SEED);
        random::uniform_int_distribution<int64_t> dist((-9223372036854775807ll - 1), 9223372036854775807ll);
        for (const auto x : expected)
        {
            VX_CHECK(dist(rng) == x);
        }
    }
}

VX_TEST_CASE(uniform_real)
{
    VX_SECTION("float pcg32");
    {
        const float expected[] = {
            -0x1.b6b0d80000000p+0f, 0x1.2f4d040000000p+1f, 0x1.6998180000000p+1f, 0x1.5468600000000p-1f, -0x1.c4938c0000000p+1f,
            0x1.e61eb00000000p+1f, 0x1.516b400000000p-1f, 0x1.a9e7a00000000p-1f, -0x1.3356e80000000p+1f, 0x1.021f740000000p+1f
        };
        random::pcg32 rng(SEED);
        random::uniform_real_distribution<float> dist(-5.0f, 5.0f);
        for (const auto x : expected)
        {
            VX_CHECK(dist(rng) == x);
        }
    }
    VX_SECTION("double pcg32");
    {
        const double expected[] = {
            0x1.5086103ef2a40p-2, 0x1.90a33cef220a7p-1, 0x1.2be0bbe709ca8p-3, 0x1.21bded2b2a972p-1,
            0x1.0a20e3b6ce7f8p-2, 0x1.5307c0cf5db08p-2, 0x1.cdd6de4c7c725p-1, 0x1.65d8359c989eap-2,
            0x1.ea43f297b8b18p-3, 0x1.0be283eba30c0p-2
        };
        random::pcg32 rng(SEED);
        random::uniform_real_distribution<double> dist;
        for (const auto x : expected)
        {
            VX_CHECK(dist(rng) == x);
        }
    }
    VX_SECTION("float xoshiro256pp");
    {
        const float expected[] = {
            0x1.0f9ac00000000p-1f, -0x1.79a8240000000p+1f, -0x1.09856c0000000p+2f, -0x1.9f52580000000p+1f, -0x1.2c03c40000000p+1f,
            0x1.20c7b80000000p+1f, -0x1.5417200000000p+1f, 0x1.8136780000000p+1f, -0x1.120bdc0000000p+0f, 0x1.545b940000000p+1f
        };
        random::xoshiro256pp rng(SEED);
        random::uniform_real_distribution<float> dist(-5.0f, 5.0f);
        for (const auto x : expected)
        {
            VX_CHECK(dist(rng) == x);
        }
    }
    VX_SECTION("double xoshiro256pp");
    {
        const double expected[] = {
            0x1.1b291505bdf14p-1, 0x1.a3bfca9bcb380p-3, 0x1.5caa2fce6db88p-4, 0x1.677c429e10634p-3,
            0x1.0ffcfffe700e6p-2, 0x1.73831694e4666p-1, 0x1.dfdb0731eb1e4p-3, 0x1.9a15ca1dbd568p-1,
            0x1.9261a9494fb82p-2, 0x1.8824a2f814a75p-1
        };
        random::xoshiro256pp rng(SEED);
        random::uniform_real_distribution<double> dist;
        for (const auto x : expected)
        {
            VX_CHECK(dist(rng) == x);
        }
    }
}

VX_TEST_CASE(bernoulli)
{
        const bool expected[] = {
            false, false, true, false, true, false, false, false,
            true, true, false, false, false, false, false, false,
            false, true, false, false, false, false, false, false,
            true, false, false, false, true, true, true, true,
            false, false, false, true, false, false, true, false
        };
        random::pcg32 rng(SEED);
        random::bernoulli_distribution dist(0.3);
        for (const auto x : expected)
        {
            VX_CHECK(dist(rng) == x);
        }
}

VX_TEST_CASE(normal)
{
    VX_SECTION("float pcg32");
    {
        const float expected[] = {
            0x1.63e3a20000000p+2f, -0x1.2677100000000p-1f, 0x1.81c4a80000000p+1f, 0x1.93b0840000000p+2f,
            0x1.f6ba020000000p+2f, 0x1.a8df960000000p+2f, 0x1.28b3180000000p+2f, -0x1.2376840000000p+0f,
            0x1.3375800000000p+2f, 0x1.39dcb80000000p-1f, 0x1.4cfdfa0000000p+0f, 0x1.8c0b940000000p+1f
        };
        random::pcg32 rng(SEED);
        random::normal_distribution<float> dist(2, 3);
        for (const auto x : expected)
        {
            VX_CHECK(dist(rng) == x);
        }
    }
    VX_SECTION("double pcg32");
    {
        const double expected[] = {
            0x1.5351e2f006834p+2, -0x1.811858b8f7400p-9, 0x1.50c511c75eeeep+1, -0x1.62af603e7ef30p+0,
            -0x1.09d1d77ca269cp-1, -0x1.94b892dffdadap+0, 0x1.2dac823417ec8p+0, 0x1.0c6bd5d85ac43p+2,
            -0x1.8cd310c8aad50p-2, -0x1.38580e3b667c0p-1, 0x1.3398a267095b8p+0, 0x1.1d8f18a1b7eecp+3
        };
        random::pcg32 rng(SEED);
        random::normal_distribution<double> dist(2, 3);
        for (const auto x : expected)
        {
            VX_CHECK(dist(rng) == x);
        }
    }
    VX_SECTION("float xoshiro256pp");
    {
        const float expected[] = {
            -0x1.1ca38c0000000p+1f, 0x1.6134640000000p+1f, 0x1.2e947c0000000p+2f, -0x1.aaf9800000000p-1f,
            0x1.06df980000000p+2f, 0x1.1d9b400000000p-3f, 0x1.89b3b60000000p+2f, 0x1.5083d00000000p-2f,
            -0x1.6734f00000000p-2f, 0x1.9bfe400000000p-3f, 0x1.7cf6f00000000p-2f, -0x1.2ae4740000000p+1f
        };
        random::xoshiro256pp rng(SEED);
        random::normal_distribution<float> dist(2, 3);
        for (const auto x : expected)
        {
            VX_CHECK(dist(rng) == x);
        }
    }
    VX_SECTION("double xoshiro256pp");
    {
        const double expected[] = {
            -0x1.1ca38cc8df358p+1, 0x1.61346945e2935p+1, 0x1.2e947ff1fe2a7p+2, -0x1.aaf9787c13a54p-1,
            0x1.06df994cbfa65p+2, 0x1.1d9b1e7b27280p-3, 0x1.89b3b791de352p+2, 0x1.5083dec4f7470p-2,
            -0x1.673511679f698p-2, 0x1.9bfdf29c0c840p-3, 0x1.7cf70540d46e0p-2, -0x1.2ae4761b90e04p+1
        };
        random::xoshiro256pp rng(SEED);
        random::normal_distribution<double> dist(2, 3);
        for (const auto x : expected)
        {
            VX_CHECK(dist(rng) == x);
        }
    }
}

VX_TEST_CASE(discrete)
{
        const int expected[] = {
            2, 3, 2, 3, 2, 2, 3, 2, 2, 2,
            3, 3, 4, 3, 3, 3, 3, 2, 3, 3,
            3, 3, 3, 3, 0, 3, 3, 3, 2, 0
        };
        random::pcg32 rng(SEED);
        random::discrete_distribution<int, 8> dist({ 1.0, 0.0, 2.5, 4.0, 0.5 });
        for (const auto x : expected)
        {
            VX_CHECK(dist(rng) == x);
        }
}

VX_TEST_CASE(algorithms)
{
    VX_SECTION("shuffle 8 pcg32");
    {
        const int expected[] = {
            5, 1, 0, 3, 7, 6, 4, 2,
            3, 4, 0, 2, 6, 5, 7, 1,
            7, 3, 6, 5, 1, 4, 0, 2,
            4, 0, 3, 5, 2, 6, 1, 7
        };
        random::pcg32 rng(SEED);
        for (size_t round = 0; round < 4; ++round)
        {
            int values[8] = {};
            for (int i = 0; i < 8; ++i)
            {
                values[i] = i;
            }
            random::shuffle(values, values + 8, rng);
            for (size_t i = 0; i < 8; ++i)
            {
                VX_CHECK(values[i] == expected[round * 8 + i]);
            }
        }
    }
    VX_SECTION("shuffle 9 pcg32");
    {
        const int expected[] = {
            6, 8, 1, 4, 3, 0, 5, 7, 2,
            5, 4, 8, 3, 7, 0, 6, 2, 1,
            0, 6, 3, 7, 1, 5, 4, 8, 2,
            5, 3, 7, 2, 6, 4, 1, 0, 8
        };
        random::pcg32 rng(SEED);
        for (size_t round = 0; round < 4; ++round)
        {
            int values[9] = {};
            for (int i = 0; i < 9; ++i)
            {
                values[i] = i;
            }
            random::shuffle(values, values + 9, rng);
            for (size_t i = 0; i < 9; ++i)
            {
                VX_CHECK(values[i] == expected[round * 9 + i]);
            }
        }
    }
    VX_SECTION("long shuffle pcg32");
    {
        static int values[40000];
        for (int i = 0; i < 40000; ++i)
        {
            values[i] = i;
        }
        random::pcg32 rng(SEED);
        random::shuffle(values, values + 40000, rng);
        VX_CHECK(hash_values(values, 40000) == 0x6A8755B41364423Dull);
    }
    VX_SECTION("shuffle 8 xoshiro256pp");
    {
        const int expected[] = {
            6, 3, 7, 0, 5, 1, 2, 4,
            3, 5, 7, 6, 1, 4, 0, 2,
            7, 5, 0, 6, 2, 4, 1, 3,
            0, 3, 7, 4, 5, 2, 6, 1
        };
        random::xoshiro256pp rng(SEED);
        for (size_t round = 0; round < 4; ++round)
        {
            int values[8] = {};
            for (int i = 0; i < 8; ++i)
            {
                values[i] = i;
            }
            random::shuffle(values, values + 8, rng);
            for (size_t i = 0; i < 8; ++i)
            {
                VX_CHECK(values[i] == expected[round * 8 + i]);
            }
        }
    }
    VX_SECTION("shuffle 9 xoshiro256pp");
    {
        const int expected[] = {
            5, 3, 8, 6, 0, 2, 1, 7, 4,
            4, 7, 8, 6, 1, 0, 5, 3, 2,
            6, 8, 0, 7, 1, 2, 5, 4, 3,
            5, 7, 6, 0, 3, 4, 8, 1, 2
        };
        random::xoshiro256pp rng(SEED);
        for (size_t round = 0; round < 4; ++round)
        {
            int values[9] = {};
            for (int i = 0; i < 9; ++i)
            {
                values[i] = i;
            }
            random::shuffle(values, values + 9, rng);
            for (size_t i = 0; i < 9; ++i)
            {
                VX_CHECK(values[i] == expected[round * 9 + i]);
            }
        }
    }
    VX_SECTION("long shuffle xoshiro256pp");
    {
        static int values[40000];
        for (int i = 0; i < 40000; ++i)
        {
            values[i] = i;
        }
        random::xoshiro256pp rng(SEED);
        random::shuffle(values, values + 40000, rng);
        VX_CHECK(hash_values(values, 40000) == 0xCE91E2068D77776Dull);
    }
    VX_SECTION("sample");
    {
        const int expected[] = {
            102, 105, 105, 103, 101, 106,
            103, 104, 101, 104, 102, 105
        };
        const int population[7] = { 100, 101, 102, 103, 104, 105, 106 };
        int picked[12] = {};
        random::pcg32 rng(SEED);
        random::sample(population, population + 7, picked, 12, rng);
        for (size_t i = 0; i < 12; ++i)
        {
            VX_CHECK(picked[i] == expected[i]);
        }
    }
}

VX_TEST_CASE(long_runs)
{
    VX_SECTION("int32 pcg32");
    {
        random::pcg32 rng(SEED);
        random::uniform_int_distribution<int32_t> dist(-1000, 1000);
        VX_CHECK(hash_run(rng, dist) == 0xEC1E9F531EF417B2ull);
    }
    VX_SECTION("uint64 pcg32");
    {
        random::pcg32 rng(SEED);
        random::uniform_int_distribution<uint64_t> dist(0, 0xC000000000000000ull);
        VX_CHECK(hash_run(rng, dist) == 0x40D3A9A310DF7FDAull);
    }
    VX_SECTION("float pcg32");
    {
        random::pcg32 rng(SEED);
        random::uniform_real_distribution<float> dist(-3.0f, 7.0f);
        VX_CHECK(hash_run(rng, dist) == 0xBFC44DBA29D41CDBull);
    }
    VX_SECTION("double pcg32");
    {
        random::pcg32 rng(SEED);
        random::uniform_real_distribution<double> dist(-3.0, 7.0);
        VX_CHECK(hash_run(rng, dist) == 0xE5E5A2D941BC524Cull);
    }
    VX_SECTION("normal float pcg32");
    {
        random::pcg32 rng(SEED);
        random::normal_distribution<float> dist(2, 3);
        VX_CHECK(hash_run(rng, dist) == 0x4AE9F50F43EB1887ull);
    }
    VX_SECTION("normal double pcg32");
    {
        random::pcg32 rng(SEED);
        random::normal_distribution<double> dist(2, 3);
        VX_CHECK(hash_run(rng, dist) == 0x60A82102100010EAull);
    }
    VX_SECTION("int32 xoshiro256pp");
    {
        random::xoshiro256pp rng(SEED);
        random::uniform_int_distribution<int32_t> dist(-1000, 1000);
        VX_CHECK(hash_run(rng, dist) == 0x196A6A2859DDB5B8ull);
    }
    VX_SECTION("uint64 xoshiro256pp");
    {
        random::xoshiro256pp rng(SEED);
        random::uniform_int_distribution<uint64_t> dist(0, 0xC000000000000000ull);
        VX_CHECK(hash_run(rng, dist) == 0xA334EA92D62E2D7Bull);
    }
    VX_SECTION("float xoshiro256pp");
    {
        random::xoshiro256pp rng(SEED);
        random::uniform_real_distribution<float> dist(-3.0f, 7.0f);
        VX_CHECK(hash_run(rng, dist) == 0x3C911AB61BB16B18ull);
    }
    VX_SECTION("double xoshiro256pp");
    {
        random::xoshiro256pp rng(SEED);
        random::uniform_real_distribution<double> dist(-3.0, 7.0);
        VX_CHECK(hash_run(rng, dist) == 0x8E02B9421D0D81D8ull);
    }
    VX_SECTION("normal float xoshiro256pp");
    {
        random::xoshiro256pp rng(SEED);
        random::normal_distribution<float> dist(2, 3);
        VX_CHECK(hash_run(rng, dist) == 0x20F32F94E5F4894Eull);
    }
    VX_SECTION("normal double xoshiro256pp");
    {
        random::xoshiro256pp rng(SEED);
        random::normal_distribution<double> dist(2, 3);
        VX_CHECK(hash_run(rng, dist) == 0x15A974CCF7AADBD9ull);
    }
}

int main()
{
    VX_RUN_TESTS();
    return 0;
}
