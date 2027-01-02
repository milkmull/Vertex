#include "vertex/os/time.hpp"
#include "vertex/std/time/time.hpp"

namespace vx {
namespace time {

#if defined(VX_TICKS_FROM_ZERO)

namespace {

struct ticks_start
{
    int64_t counter = os::get_performance_counter();
    int64_t frequency = os::get_performance_frequency(); // never changes
};

} // namespace

duration get_ticks()
{
    // set on the first call, so that this also works before main
    static const ticks_start start;

    const int64_t elapsed = os::get_performance_counter() - start.counter;
    return nanoseconds(detail::counter_to_nanoseconds(elapsed, start.frequency));
}

#endif // VX_TICKS_FROM_ZERO

} // namespace time
} // namespace vx
