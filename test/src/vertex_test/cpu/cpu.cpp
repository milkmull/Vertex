#include "vertex_test/test.hpp"

#include "vertex/cpu/barrier.hpp"
#include "vertex/cpu/cache.hpp"
#include "vertex/cpu/endian.hpp"
#include "vertex/cpu/optimizer.hpp"
#include "vertex/cpu/pause.hpp"
#include "vertex/std/bit/endian.hpp"

#include <cmath>
#include <cstdint>
#include <cstring>
#include <limits>
#include <type_traits>

using namespace vx;

VX_TEST_CASE(cpu_cache)
{
    struct VX_CPU_CACHE_ALIGNED line
    {
        char c;
    };

    struct VX_CPU_FALSE_SHARING_ALIGNED slot
    {
        char c;
    };

    static_assert(sizeof(line) == cpu::cache_line_size, "");
    static_assert(alignof(line) == cpu::cache_line_size, "");
    static_assert(sizeof(slot) == cpu::false_sharing_size, "");

    line lines[2]{};
    VX_CHECK(cpu::is_cache_aligned(&lines[0]));
    VX_CHECK(cpu::is_cache_aligned(&lines[1]));
    VX_CHECK(!cpu::is_cache_aligned(&lines[0].c + 1));
}

// Ordering between threads is covered by the atomic fence tests. This only
// checks that every barrier compiles and runs.
VX_TEST_CASE(cpu_barriers)
{
    int x = 1;
    cpu::compiler_barrier();
#if !defined(VX_CPU_FORCE_GENERIC) // not available there
    cpu::read_barrier();
    cpu::write_barrier();
    cpu::full_barrier();
#endif
    cpu::pause();
    VX_CHECK(x == 1);
}

template <typename T>
void check_fp_barrier()
{
    // a * a is not exact, so a fused a * a - p is the rounding error instead of 0
    volatile T input = T(1) + std::numeric_limits<T>::epsilon();
    const T a = input;
    const T p = cpu::fp_barrier(a * a);
    VX_CHECK(cpu::fp_barrier(a * a) - p == T(0));

    VX_CHECK(cpu::fp_barrier(T(1.5)) == T(1.5));
    VX_CHECK(std::signbit(cpu::fp_barrier(T(-0.0))));
}

VX_TEST_CASE(cpu_optimizer)
{
    const int x = 42;
    cpu::do_not_optimize(x);
    cpu::do_not_optimize("text");
    VX_CHECK(x == 42);

    check_fp_barrier<float>();
    check_fp_barrier<double>();
    check_fp_barrier<long double>();
}

VX_TEST_CASE(cpu_endian)
{
    using cpu::endian::order;

    static_assert(std::is_same<endian::order, order>::value, "vx::endian is an alias");
    static_assert(order::native == order::little || order::native == order::big, "");

    static_assert(cpu::endian::convert(std::uint32_t{ 0x01020304 }, order::big, order::little) == 0x04030201u, "");
    static_assert(cpu::endian::convert(std::uint32_t{ 0x01020304 }, order::big, order::big) == 0x01020304u, "");
    static_assert(endian::big_to_native(endian::native_to_big(std::uint16_t{ 0x0102 })) == 0x0102, "");
    static_assert(endian::little_to_native(endian::native_to_little(std::uint64_t{ 0x0102 })) == 0x0102u, "");

    // check against the real byte order
    const unsigned char bytes[] = { 1, 2, 3, 4 };
    std::uint32_t value;
    std::memcpy(&value, bytes, sizeof(value));
    VX_CHECK(endian::big_to_native(value) == 0x01020304u);
    VX_CHECK(endian::little_to_native(value) == 0x04030201u);
}

int main()
{
    VX_RUN_TESTS();
    return 0;
}
