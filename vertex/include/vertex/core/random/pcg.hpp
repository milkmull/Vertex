#pragma once

#include "vertex/base/bit.hpp"
#include "vertex/base/limits.hpp"
#include "vertex/base/types.hpp"

namespace vx {
namespace random {

// https://en.wikipedia.org/wiki/Permuted_congruential_generator
// https://github.com/imneme/pcg-cpp

static constexpr uint64_t pcg_default_multiplier = 6364136223846793005ull;
static constexpr uint64_t pcg_default_increment = 1442695040888963407ull;

// Stream policy with a compile time increment. Takes no storage.
template <uint64_t increment_value = pcg_default_increment>
class pcg_static_stream
{
protected:

    static constexpr uint64_t increment() noexcept
    {
        return increment_value;
    }
};

// Stream policy with a runtime increment. Each stream id selects a different sequence.
// The top bit of the id is discarded, so there are 2^63 distinct streams.
// Streams sharing a seed can look related, so prefer giving each one its own seed.
class pcg_dynamic_stream
{
protected:

    pcg_dynamic_stream() noexcept = default;

    explicit pcg_dynamic_stream(uint64_t stream) noexcept
    {
        set_stream(stream);
    }

    uint64_t increment() const noexcept
    {
        return m_increment;
    }

    void set_stream(uint64_t stream) noexcept
    {
        m_increment = (stream << 1) | 1u;
    }

private:

    uint64_t m_increment = pcg_default_increment;
};

// Custom parameters: for the full 2^64 period, the increment should be odd
// and `multiplier % 4` should be 1. A full period alone does not make a good
// multiplier, so prefer a published one. This is not enforced.
template <typename Stream, uint64_t multiplier = pcg_default_multiplier>
class pcg32_engine : private Stream
{
public:

    using result_type = uint32_t;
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

    pcg32_engine() noexcept
    {
        seed(default_seed);
    }

    pcg32_engine(uint64_t seed_value) noexcept
    {
        seed(seed_value);
    }

    // Requires a stream policy with a runtime increment
    pcg32_engine(uint64_t seed_value, uint64_t stream) noexcept
        : Stream(stream)
    {
        seed(seed_value);
    }

    // Keeps the current stream
    void seed(uint64_t seed_value) noexcept
    {
        m_state = seed_value + this->increment();
        operator()();
    }

    // Requires a stream policy with a runtime increment
    void seed(uint64_t seed_value, uint64_t stream) noexcept
    {
        this->set_stream(stream);
        seed(seed_value);
    }

public:

    uint32_t operator()() noexcept
    {
        uint64_t old_state = m_state;
        m_state = m_state * multiplier + this->increment();

        const uint32_t count = static_cast<uint32_t>(old_state >> 59);
        old_state ^= old_state >> 18;
        return bit::rotr(static_cast<uint32_t>(old_state >> 27), count);
    }

private:

    uint64_t m_state = 0;
};

template <uint64_t multiplier = pcg_default_multiplier, uint64_t increment = pcg_default_increment>
using pcg32_gen = pcg32_engine<pcg_static_stream<increment>, multiplier>;

using pcg32 = pcg32_gen<>;
using pcg32_stream = pcg32_engine<pcg_dynamic_stream>;

} // namespace random
} // namespace vx
