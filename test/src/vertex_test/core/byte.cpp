#include "vertex/core/byte.hpp"
#include "vertex_test/test.hpp"

VX_TEST_CASE(test_conversion)
{
    VX_STATIC_CHECK(vx::to_integer<int>(vx::to_byte(0xAB)) == 0xAB);
    VX_STATIC_CHECK(vx::to_integer<int>(vx::to_byte(0x1FF)) == 0xFF); // truncates

    VX_CHECK(vx::to_integer<unsigned>(vx::to_byte(200)) == 200u);
}

VX_TEST_CASE(test_bitwise)
{
    constexpr vx::byte a = vx::to_byte(0xF0);
    constexpr vx::byte b = vx::to_byte(0x3C);

    VX_STATIC_CHECK((a | b) == vx::to_byte(0xFC));
    VX_STATIC_CHECK((a & b) == vx::to_byte(0x30));
    VX_STATIC_CHECK((a ^ b) == vx::to_byte(0xCC));
    VX_STATIC_CHECK(~a == vx::to_byte(0x0F));

    vx::byte v = a;
    v |= b;
    VX_CHECK(v == vx::to_byte(0xFC));
    v &= b;
    VX_CHECK(v == b);
    v ^= a;
    VX_CHECK(v == vx::to_byte(0xCC));
}

VX_TEST_CASE(test_shift)
{
    constexpr vx::byte a = vx::to_byte(0x81);

    VX_STATIC_CHECK((a << 1) == vx::to_byte(0x02)); // high bit is dropped
    VX_STATIC_CHECK((a >> 7) == vx::to_byte(0x01));

    vx::byte v = a;
    v <<= 1;
    VX_CHECK(v == vx::to_byte(0x02));
    v >>= 1;
    VX_CHECK(v == vx::to_byte(0x01));
}

int main(int argc, char** argv)
{
    return VX_RUN_TESTS(argc, argv);
}
