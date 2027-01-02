#include <utility>

#include "vertex/base/bit.hpp"

#include <bit>

using namespace vx;

template <typename... Args>
static VX_NO_INLINE auto test(Args... args)
{
    return bit::bit_floor_nz(std::forward<Args>(args)...);
}

int main()
{
    uint32_t x = 5;
    return test(x);
}
