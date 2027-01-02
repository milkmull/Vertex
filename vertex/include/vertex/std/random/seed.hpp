#pragma once

#include "vertex/base/types.hpp"
#include "vertex/os/entropy.hpp"
#include "vertex/os/time.hpp"

namespace vx {
namespace random {

// A different seed each time, from the entropy of the system. Save it to replay a sequence.
//
// This makes the seed unpredictable, but not what a generator does with it: none of the
// generators here are meant for security. Use os::get_entropy for that.
inline uint64_t generate_seed()
{
    uint64_t seed = 0;

    if (!os::get_entropy(reinterpret_cast<uint8_t*>(&seed), sizeof(seed)))
    {
        // Should never happen. The time still makes each run different, which is better than
        // stopping a program that only wants random numbers.
        seed = static_cast<uint64_t>(os::system_time().time_since_epoch().as_nanoseconds());
        seed ^= static_cast<uint64_t>(os::get_performance_counter()) * 0x9E3779B97F4A7C15ull;
    }

    return seed;
}

} // namespace random
} // namespace vx
