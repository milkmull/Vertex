#pragma once

#include "vertex/base/bit.hpp"
#include "vertex/base/limits.hpp"
#include "vertex/base/types.hpp"

namespace vx {
namespace random {

// xoshiro256++ by David Blackman and Sebastiano Vigna.
// 64 bit output, period 2^256 - 1. Not cryptographically secure.
// https://prng.di.unimi.it/

class xoshiro256pp
{
public:

    using result_type = uint64_t;

    static constexpr result_type min() noexcept
    {
        return std::numeric_limits<result_type>::min();
    }

    static constexpr result_type max() noexcept
    {
        return std::numeric_limits<result_type>::max();
    }

    static constexpr uint64_t default_seed = 0xCAFEF00DD15EA5E5ull;

public:

    xoshiro256pp() noexcept
    {
        seed(default_seed);
    }

    xoshiro256pp(uint64_t seed_value) noexcept
    {
        seed(seed_value);
    }

    // Fills the state using SplitMix64, which never produces an all zero state
    void seed(uint64_t seed_value) noexcept
    {
        for (uint64_t& word : m_state)
        {
            seed_value += 0x9E3779B97F4A7C15ull;
            uint64_t z = seed_value;
            z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ull;
            z = (z ^ (z >> 27)) * 0x94D049BB133111EBull;
            word = z ^ (z >> 31);
        }
    }

public:

    uint64_t operator()() noexcept
    {
        // work on copies, so the compiler can keep the state in registers
        uint64_t s0 = m_state[0];
        uint64_t s1 = m_state[1];
        uint64_t s2 = m_state[2];
        uint64_t s3 = m_state[3];

        const uint64_t result = bit::rotl(s0 + s3, 23) + s0;
        const uint64_t t = s1 << 17;

        s2 ^= s0;
        s3 ^= s1;
        s1 ^= s2;
        s0 ^= s3;
        s2 ^= t;
        s3 = bit::rotl(s3, 45);

        m_state[0] = s0;
        m_state[1] = s1;
        m_state[2] = s2;
        m_state[3] = s3;

        return result;
    }

    // Advances by 2^128 calls. Copy a generator and jump to get a non overlapping sequence.
    void jump() noexcept
    {
        static constexpr uint64_t polynomial[4] = {
            0x180EC6D33CFD0ABAull, 0xD5A61266F0C9392Cull, 0xA9582618E03FC9AAull, 0x39ABDC4529B1661Cull
        };
        apply_jump(polynomial);
    }

    // Advances by 2^192 calls. Use to separate groups of jump() sequences.
    void long_jump() noexcept
    {
        static constexpr uint64_t polynomial[4] = {
            0x76E15D3EFEFDCBBFull, 0xC5004E441C522FB3ull, 0x77710069854EE241ull, 0x39109BB02ACBE635ull
        };
        apply_jump(polynomial);
    }

private:

    void apply_jump(const uint64_t (&polynomial)[4]) noexcept
    {
        uint64_t state[4] = {};

        for (const uint64_t word : polynomial)
        {
            for (int b = 0; b < 64; ++b)
            {
                if (word & (1ull << b))
                {
                    for (int i = 0; i < 4; ++i)
                    {
                        state[i] ^= m_state[i];
                    }
                }
                operator()();
            }
        }

        for (int i = 0; i < 4; ++i)
        {
            m_state[i] = state[i];
        }
    }

private:

    uint64_t m_state[4];
};

} // namespace random
} // namespace vx
