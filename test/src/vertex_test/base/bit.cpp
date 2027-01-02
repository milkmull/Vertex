#include <type_traits>

#include "vertex/base/bit.hpp"
#include "vertex_test/test.hpp"

//=============================================================================
// Compile-time checks (generic ops via traits::is_constant_evaluated)
//=============================================================================

static_assert(vx::bit::byteswap(static_cast<uint8_t>(0x12)) == 0x12, "byteswap 8");
static_assert(vx::bit::byteswap(static_cast<uint16_t>(0x1234)) == 0x3412, "byteswap 16");
static_assert(vx::bit::byteswap(static_cast<uint32_t>(0x12345678)) == 0x78563412u, "byteswap 32");
static_assert(vx::bit::byteswap(static_cast<uint64_t>(0x123456789ABCDEF0ull)) == 0xF0DEBC9A78563412ull, "byteswap 64");

static_assert(vx::bit::bit_reverse(static_cast<uint8_t>(0xB4)) == 0x2D, "bit_reverse 8");
static_assert(vx::bit::bit_reverse(static_cast<uint16_t>(0x1234)) == 0x2C48, "bit_reverse 16");
static_assert(vx::bit::bit_reverse(static_cast<uint32_t>(0x12345678)) == 0x1E6A2C48u, "bit_reverse 32");
static_assert(vx::bit::bit_reverse(static_cast<uint64_t>(0x0123456789ABCDEFull)) == 0xF7B3D591E6A2C480ull, "bit_reverse 64");

static_assert(vx::bit::popcount(static_cast<uint8_t>(0xB4)) == 4, "popcount 8");
static_assert(vx::bit::popcount(static_cast<uint16_t>(0x1234)) == 5, "popcount 16");
static_assert(vx::bit::popcount(static_cast<uint32_t>(0x12345678)) == 13, "popcount 32");
static_assert(vx::bit::popcount(static_cast<uint64_t>(0x5555555555555555ull)) == 32, "popcount 64");

static_assert(vx::bit::parity(static_cast<uint8_t>(0x07)) == true, "parity 8");
static_assert(vx::bit::parity(static_cast<uint16_t>(0x8001)) == false, "parity 16");
static_assert(vx::bit::parity(static_cast<uint32_t>(0x80000000)) == true, "parity 32");
static_assert(vx::bit::parity(static_cast<uint64_t>(0x8000000000000001ull)) == false, "parity 64");

static_assert(vx::bit::has_single_bit(static_cast<uint8_t>(0x10)) == true, "has_single_bit 8");
static_assert(vx::bit::has_single_bit(static_cast<uint16_t>(0x0300)) == false, "has_single_bit 16");
static_assert(vx::bit::has_single_bit(static_cast<uint32_t>(0x00010000)) == true, "has_single_bit 32");
static_assert(vx::bit::has_single_bit(static_cast<uint64_t>(0)) == false, "has_single_bit 64");

static_assert(vx::bit::countl_zero(static_cast<uint8_t>(0x10)) == 3, "countl_zero 8");
static_assert(vx::bit::countl_zero(static_cast<uint16_t>(0)) == 16, "countl_zero 16");
static_assert(vx::bit::countl_zero(static_cast<uint32_t>(0x00010000)) == 15, "countl_zero 32");
static_assert(vx::bit::countl_zero(static_cast<uint64_t>(0x0000000100000000ull)) == 31, "countl_zero 64");

static_assert(vx::bit::countl_one(static_cast<uint8_t>(0xF0)) == 4, "countl_one 8");
static_assert(vx::bit::countl_one(static_cast<uint16_t>(0xFF00)) == 8, "countl_one 16");
static_assert(vx::bit::countl_one(static_cast<uint32_t>(0xFFFF0000u)) == 16, "countl_one 32");
static_assert(vx::bit::countl_one(static_cast<uint64_t>(0xFFFFFFFF00000000ull)) == 32, "countl_one 64");

static_assert(vx::bit::countr_zero(static_cast<uint8_t>(0x10)) == 4, "countr_zero 8");
static_assert(vx::bit::countr_zero(static_cast<uint16_t>(0x0100)) == 8, "countr_zero 16");
static_assert(vx::bit::countr_zero(static_cast<uint32_t>(0)) == 32, "countr_zero 32");
static_assert(vx::bit::countr_zero(static_cast<uint64_t>(0x0000000100000000ull)) == 32, "countr_zero 64");

static_assert(vx::bit::countr_one(static_cast<uint8_t>(0x0F)) == 4, "countr_one 8");
static_assert(vx::bit::countr_one(static_cast<uint16_t>(0x00FF)) == 8, "countr_one 16");
static_assert(vx::bit::countr_one(static_cast<uint32_t>(0x0000FFFF)) == 16, "countr_one 32");
static_assert(vx::bit::countr_one(static_cast<uint64_t>(0xFFFFFFFFull)) == 32, "countr_one 64");

static_assert(vx::bit::bit_width(static_cast<uint8_t>(0x10)) == 5, "bit_width 8");
static_assert(vx::bit::bit_width(static_cast<uint16_t>(0x0100)) == 9, "bit_width 16");
static_assert(vx::bit::bit_width(static_cast<uint32_t>(0x00010000)) == 17, "bit_width 32");
static_assert(vx::bit::bit_width(static_cast<uint64_t>(0x0000000100000000ull)) == 33, "bit_width 64");

static_assert(vx::bit::log2_floor(static_cast<uint8_t>(0x10)) == 4, "log2_floor 8");
static_assert(vx::bit::log2_floor(static_cast<uint16_t>(0x0100)) == 8, "log2_floor 16");
static_assert(vx::bit::log2_floor(static_cast<uint32_t>(1000)) == 9, "log2_floor 32");
static_assert(vx::bit::log2_floor(static_cast<uint64_t>(0x0000000100000000ull)) == 32, "log2_floor 64");

static_assert(vx::bit::log2_ceil(static_cast<uint8_t>(0x11)) == 5, "log2_ceil 8");
static_assert(vx::bit::log2_ceil(static_cast<uint16_t>(0x0101)) == 9, "log2_ceil 16");
static_assert(vx::bit::log2_ceil(static_cast<uint32_t>(1000)) == 10, "log2_ceil 32");
static_assert(vx::bit::log2_ceil(static_cast<uint64_t>(0x0000000100000001ull)) == 33, "log2_ceil 64");

static_assert(vx::bit::bit_floor(static_cast<uint8_t>(0x7F)) == 0x40, "bit_floor 8");
static_assert(vx::bit::bit_floor(static_cast<uint16_t>(0x0123)) == 0x0100, "bit_floor 16");
static_assert(vx::bit::bit_floor(static_cast<uint32_t>(0x12345678)) == 0x10000000u, "bit_floor 32");
static_assert(vx::bit::bit_floor(static_cast<uint64_t>(0x0123456789ABCDEFull)) == 0x0100000000000000ull, "bit_floor 64");

static_assert(vx::bit::bit_ceil(static_cast<uint8_t>(0x11)) == 0x20, "bit_ceil 8");
static_assert(vx::bit::bit_ceil(static_cast<uint16_t>(0x0101)) == 0x0200, "bit_ceil 16");
static_assert(vx::bit::bit_ceil(static_cast<uint32_t>(0x00010001)) == 0x00020000u, "bit_ceil 32");
static_assert(vx::bit::bit_ceil(static_cast<uint64_t>(0x0000000100000001ull)) == 0x0000000200000000ull, "bit_ceil 64");

static_assert(vx::bit::rotl(static_cast<uint8_t>(0x81), 1) == 0x03, "rotl 8");
static_assert(vx::bit::rotl(static_cast<uint16_t>(0x1234), 4) == 0x2341, "rotl 16");
static_assert(vx::bit::rotl(static_cast<uint32_t>(0x12345678), 8) == 0x34567812u, "rotl 32");
static_assert(vx::bit::rotl(static_cast<uint64_t>(0x0123456789ABCDEFull), 8) == 0x23456789ABCDEF01ull, "rotl 64");

static_assert(vx::bit::rotr(static_cast<uint8_t>(0x81), 1) == 0xC0, "rotr 8");
static_assert(vx::bit::rotr(static_cast<uint16_t>(0x1234), 4) == 0x4123, "rotr 16");
static_assert(vx::bit::rotr(static_cast<uint32_t>(0x12345678), 8) == 0x78123456u, "rotr 32");
static_assert(vx::bit::rotr(static_cast<uint64_t>(0x0123456789ABCDEFull), 8) == 0xEF0123456789ABCDull, "rotr 64");

static_assert(vx::bit::is_pow2(static_cast<uint32_t>(64)) == true, "is_pow2");
static_assert(vx::bit::is_aligned(static_cast<uint32_t>(96), static_cast<uint32_t>(12)) == true, "is_aligned");
static_assert(vx::bit::is_aligned_pow2(static_cast<uint32_t>(96), static_cast<uint32_t>(32)) == true, "is_aligned_pow2");
static_assert(vx::bit::align_down_pow2(static_cast<uint32_t>(100), static_cast<uint32_t>(16)) == 96u, "align_down_pow2");
static_assert(vx::bit::align_up_pow2(static_cast<uint32_t>(100), static_cast<uint32_t>(16)) == 112u, "align_up_pow2");

static_assert(vx::bit::has_single_bit_nz(static_cast<uint32_t>(0x00010000)) == true, "has_single_bit_nz");
static_assert(vx::bit::countl_zero_nz(static_cast<uint32_t>(0x00010000)) == 15, "countl_zero_nz");
static_assert(vx::bit::countr_zero_nz(static_cast<uint32_t>(0x00010000)) == 16, "countr_zero_nz");
static_assert(vx::bit::countl_one_nmax(static_cast<uint32_t>(0xFFFF0000u)) == 16, "countl_one_nmax");
static_assert(vx::bit::countr_one_nmax(static_cast<uint32_t>(0x0000FFFF)) == 16, "countr_one_nmax");
static_assert(vx::bit::log2_floor_nz(static_cast<uint32_t>(1000)) == 9, "log2_floor_nz");
static_assert(vx::bit::bit_floor_nz(static_cast<uint32_t>(0x12345678)) == 0x10000000u, "bit_floor_nz");
static_assert(vx::bit::bit_ceil_nz(static_cast<uint32_t>(0x00010001)) == 0x00020000u, "bit_ceil_nz");

//=============================================================================
// Overload hygiene: signed / bool / float must be rejected
//=============================================================================

namespace {

template <typename...>
struct make_void
{
    typedef void type;
};

template <typename T>
T declare_value();

template <typename T, typename = void>
struct accepts_popcount
{
    static constexpr bool value = false;
};

template <typename T>
struct accepts_popcount<T, typename make_void<decltype(vx::bit::popcount(declare_value<T>()))>::type>
{
    static constexpr bool value = true;
};

template <typename T, typename = void>
struct accepts_rotl
{
    static constexpr bool value = false;
};

template <typename T>
struct accepts_rotl<T, typename make_void<decltype(vx::bit::rotl(declare_value<T>(), 1))>::type>
{
    static constexpr bool value = true;
};

} // namespace

static_assert(accepts_popcount<uint8_t>::value, "popcount accepts uint8_t");
static_assert(accepts_popcount<uint16_t>::value, "popcount accepts uint16_t");
static_assert(accepts_popcount<uint32_t>::value, "popcount accepts uint32_t");
static_assert(accepts_popcount<uint64_t>::value, "popcount accepts uint64_t");
static_assert(!accepts_popcount<int>::value, "popcount rejects int");
static_assert(!accepts_popcount<int64_t>::value, "popcount rejects int64_t");
static_assert(!accepts_popcount<bool>::value, "popcount rejects bool");
static_assert(!accepts_popcount<float>::value, "popcount rejects float");
static_assert(accepts_rotl<uint32_t>::value, "rotl accepts uint32_t");
static_assert(!accepts_rotl<int32_t>::value, "rotl rejects int32_t");
static_assert(!accepts_rotl<bool>::value, "rotl rejects bool");

//=============================================================================
// bit_cast
//=============================================================================

VX_TEST_CASE(bit_cast)
{
    struct bytes4
    {
        uint8_t a, b, c, d;
    };

    VX_SECTION("float <-> uint32_t");
    {
        VX_CHECK(vx::bit::bit_cast<uint32_t>(1.0f) == 0x3F800000u);
        VX_CHECK(vx::bit::bit_cast<uint32_t>(-0.0f) == 0x80000000u);
        VX_CHECK(vx::bit::bit_cast<float>(static_cast<uint32_t>(0x3F800000u)) == 1.0f);
        VX_CHECK(vx::bit::bit_cast<float>(static_cast<uint32_t>(0x40000000u)) == 2.0f);
    };

    VX_SECTION("double <-> uint64_t");
    {
        VX_CHECK(vx::bit::bit_cast<uint64_t>(1.0) == 0x3FF0000000000000ull);
        VX_CHECK(vx::bit::bit_cast<uint64_t>(-0.0) == 0x8000000000000000ull);
        VX_CHECK(vx::bit::bit_cast<double>(static_cast<uint64_t>(0x4000000000000000ull)) == 2.0);
    };

    VX_SECTION("signed <-> unsigned");
    {
        VX_CHECK(vx::bit::bit_cast<uint32_t>(static_cast<int32_t>(-1)) == 0xFFFFFFFFu);
        VX_CHECK(vx::bit::bit_cast<int32_t>(static_cast<uint32_t>(0xFFFFFFFFu)) == -1);
        VX_CHECK(vx::bit::bit_cast<int64_t>(static_cast<uint64_t>(0xFFFFFFFFFFFFFFFFull)) == -1);
    };

    VX_SECTION("round trip through struct");
    {
        const uint32_t value = 0xDEADBEEFu;
        const bytes4 b = vx::bit::bit_cast<bytes4>(value);
        VX_CHECK(vx::bit::bit_cast<uint32_t>(b) == value);
    };
}

//=============================================================================
// byteswap
//=============================================================================

VX_TEST_CASE(byteswap)
{
    VX_SECTION("byteswap uint8_t");
    {
        VX_CHECK(vx::bit::byteswap(static_cast<uint8_t>(0x00)) == 0x00);
        VX_CHECK(vx::bit::byteswap(static_cast<uint8_t>(0x12)) == 0x12);
        VX_CHECK(vx::bit::byteswap(static_cast<uint8_t>(0xAB)) == 0xAB);
    };

    VX_SECTION("byteswap uint16_t");
    {
        VX_CHECK(vx::bit::byteswap(static_cast<uint16_t>(0x0000)) == 0x0000);
        VX_CHECK(vx::bit::byteswap(static_cast<uint16_t>(0x1234)) == 0x3412);
        VX_CHECK(vx::bit::byteswap(static_cast<uint16_t>(0x00FF)) == 0xFF00);
        VX_CHECK(vx::bit::byteswap(static_cast<uint16_t>(0xFFFF)) == 0xFFFF);
    };

    VX_SECTION("byteswap uint32_t");
    {
        VX_CHECK(vx::bit::byteswap(static_cast<uint32_t>(0x00000000)) == 0x00000000u);
        VX_CHECK(vx::bit::byteswap(static_cast<uint32_t>(0x12345678)) == 0x78563412u);
        VX_CHECK(vx::bit::byteswap(static_cast<uint32_t>(0x000000FF)) == 0xFF000000u);
        VX_CHECK(vx::bit::byteswap(static_cast<uint32_t>(0xFFFFFFFF)) == 0xFFFFFFFFu);
    };

    VX_SECTION("byteswap uint64_t");
    {
        VX_CHECK(vx::bit::byteswap(static_cast<uint64_t>(0x0000000000000000ull)) == 0x0000000000000000ull);
        VX_CHECK(vx::bit::byteswap(static_cast<uint64_t>(0x123456789ABCDEF0ull)) == 0xF0DEBC9A78563412ull);
        VX_CHECK(vx::bit::byteswap(static_cast<uint64_t>(0x0000000000000001ull)) == 0x0100000000000000ull);
        VX_CHECK(vx::bit::byteswap(static_cast<uint64_t>(0xFFFFFFFFFFFFFFFFull)) == 0xFFFFFFFFFFFFFFFFull);
    };
}

//=============================================================================
// bit_reverse
//=============================================================================

VX_TEST_CASE(bit_reverse)
{
    VX_SECTION("bit_reverse uint8_t");
    {
        VX_CHECK(vx::bit::bit_reverse(static_cast<uint8_t>(0x00)) == 0x00);
        VX_CHECK(vx::bit::bit_reverse(static_cast<uint8_t>(0xFF)) == 0xFF);
        VX_CHECK(vx::bit::bit_reverse(static_cast<uint8_t>(0x01)) == 0x80);
        VX_CHECK(vx::bit::bit_reverse(static_cast<uint8_t>(0x80)) == 0x01);
        VX_CHECK(vx::bit::bit_reverse(static_cast<uint8_t>(0x0F)) == 0xF0);
        VX_CHECK(vx::bit::bit_reverse(static_cast<uint8_t>(0xB4)) == 0x2D);
    };

    VX_SECTION("bit_reverse uint16_t");
    {
        VX_CHECK(vx::bit::bit_reverse(static_cast<uint16_t>(0x0000)) == 0x0000);
        VX_CHECK(vx::bit::bit_reverse(static_cast<uint16_t>(0xFFFF)) == 0xFFFF);
        VX_CHECK(vx::bit::bit_reverse(static_cast<uint16_t>(0x0001)) == 0x8000);
        VX_CHECK(vx::bit::bit_reverse(static_cast<uint16_t>(0x00FF)) == 0xFF00);
        VX_CHECK(vx::bit::bit_reverse(static_cast<uint16_t>(0x1234)) == 0x2C48);
    };

    VX_SECTION("bit_reverse uint32_t");
    {
        VX_CHECK(vx::bit::bit_reverse(static_cast<uint32_t>(0x00000000)) == 0x00000000u);
        VX_CHECK(vx::bit::bit_reverse(static_cast<uint32_t>(0xFFFFFFFF)) == 0xFFFFFFFFu);
        VX_CHECK(vx::bit::bit_reverse(static_cast<uint32_t>(0x00000001)) == 0x80000000u);
        VX_CHECK(vx::bit::bit_reverse(static_cast<uint32_t>(0x0000FFFF)) == 0xFFFF0000u);
        VX_CHECK(vx::bit::bit_reverse(static_cast<uint32_t>(0x12345678)) == 0x1E6A2C48u);
    };

    VX_SECTION("bit_reverse uint64_t");
    {
        VX_CHECK(vx::bit::bit_reverse(static_cast<uint64_t>(0x0000000000000000ull)) == 0x0000000000000000ull);
        VX_CHECK(vx::bit::bit_reverse(static_cast<uint64_t>(0xFFFFFFFFFFFFFFFFull)) == 0xFFFFFFFFFFFFFFFFull);
        VX_CHECK(vx::bit::bit_reverse(static_cast<uint64_t>(0x0000000000000001ull)) == 0x8000000000000000ull);
        VX_CHECK(vx::bit::bit_reverse(static_cast<uint64_t>(0x00000000FFFFFFFFull)) == 0xFFFFFFFF00000000ull);
        VX_CHECK(vx::bit::bit_reverse(static_cast<uint64_t>(0x0123456789ABCDEFull)) == 0xF7B3D591E6A2C480ull);
    };
}

//=============================================================================
// popcount
//=============================================================================

VX_TEST_CASE(popcount)
{
    VX_SECTION("popcount uint8_t");
    {
        VX_CHECK(vx::bit::popcount(static_cast<uint8_t>(0x00)) == 0);
        VX_CHECK(vx::bit::popcount(static_cast<uint8_t>(0xFF)) == 8);
        VX_CHECK(vx::bit::popcount(static_cast<uint8_t>(0x01)) == 1);
        VX_CHECK(vx::bit::popcount(static_cast<uint8_t>(0x80)) == 1);
        VX_CHECK(vx::bit::popcount(static_cast<uint8_t>(0x55)) == 4);
        VX_CHECK(vx::bit::popcount(static_cast<uint8_t>(0xB4)) == 4);
    };

    VX_SECTION("popcount uint16_t");
    {
        VX_CHECK(vx::bit::popcount(static_cast<uint16_t>(0x0000)) == 0);
        VX_CHECK(vx::bit::popcount(static_cast<uint16_t>(0xFFFF)) == 16);
        VX_CHECK(vx::bit::popcount(static_cast<uint16_t>(0x0001)) == 1);
        VX_CHECK(vx::bit::popcount(static_cast<uint16_t>(0x8000)) == 1);
        VX_CHECK(vx::bit::popcount(static_cast<uint16_t>(0x5555)) == 8);
        VX_CHECK(vx::bit::popcount(static_cast<uint16_t>(0x1234)) == 5);
    };

    VX_SECTION("popcount uint32_t");
    {
        VX_CHECK(vx::bit::popcount(static_cast<uint32_t>(0x00000000)) == 0);
        VX_CHECK(vx::bit::popcount(static_cast<uint32_t>(0xFFFFFFFF)) == 32);
        VX_CHECK(vx::bit::popcount(static_cast<uint32_t>(0x00000001)) == 1);
        VX_CHECK(vx::bit::popcount(static_cast<uint32_t>(0x80000000)) == 1);
        VX_CHECK(vx::bit::popcount(static_cast<uint32_t>(0x55555555)) == 16);
        VX_CHECK(vx::bit::popcount(static_cast<uint32_t>(0x12345678)) == 13);
    };

    VX_SECTION("popcount uint64_t");
    {
        VX_CHECK(vx::bit::popcount(static_cast<uint64_t>(0x0000000000000000ull)) == 0);
        VX_CHECK(vx::bit::popcount(static_cast<uint64_t>(0xFFFFFFFFFFFFFFFFull)) == 64);
        VX_CHECK(vx::bit::popcount(static_cast<uint64_t>(0x0000000000000001ull)) == 1);
        VX_CHECK(vx::bit::popcount(static_cast<uint64_t>(0x8000000000000000ull)) == 1);
        VX_CHECK(vx::bit::popcount(static_cast<uint64_t>(0x5555555555555555ull)) == 32);
    };
}

//=============================================================================
// parity
//=============================================================================

VX_TEST_CASE(parity)
{
    VX_SECTION("parity uint8_t");
    {
        VX_CHECK(!vx::bit::parity(static_cast<uint8_t>(0x00)));
        VX_CHECK(vx::bit::parity(static_cast<uint8_t>(0x01)));
        VX_CHECK(!vx::bit::parity(static_cast<uint8_t>(0x03)));
        VX_CHECK(vx::bit::parity(static_cast<uint8_t>(0x07)));
        VX_CHECK(!vx::bit::parity(static_cast<uint8_t>(0xFF)));
    };

    VX_SECTION("parity uint16_t");
    {
        VX_CHECK(!vx::bit::parity(static_cast<uint16_t>(0x0000)));
        VX_CHECK(vx::bit::parity(static_cast<uint16_t>(0x0001)));
        VX_CHECK(!vx::bit::parity(static_cast<uint16_t>(0x8001)));
        VX_CHECK(vx::bit::parity(static_cast<uint16_t>(0x7FFF)));
        VX_CHECK(!vx::bit::parity(static_cast<uint16_t>(0xFFFF)));
    };

    VX_SECTION("parity uint32_t");
    {
        VX_CHECK(!vx::bit::parity(static_cast<uint32_t>(0x00000000)));
        VX_CHECK(vx::bit::parity(static_cast<uint32_t>(0x80000000)));
        VX_CHECK(!vx::bit::parity(static_cast<uint32_t>(0x80000001)));
        VX_CHECK(vx::bit::parity(static_cast<uint32_t>(0x7FFFFFFF)));
        VX_CHECK(!vx::bit::parity(static_cast<uint32_t>(0xFFFFFFFF)));
    };

    VX_SECTION("parity uint64_t");
    {
        VX_CHECK(!vx::bit::parity(static_cast<uint64_t>(0x0000000000000000ull)));
        VX_CHECK(vx::bit::parity(static_cast<uint64_t>(0x0000000100000000ull)));
        VX_CHECK(!vx::bit::parity(static_cast<uint64_t>(0x8000000000000001ull)));
        VX_CHECK(vx::bit::parity(static_cast<uint64_t>(0x7FFFFFFFFFFFFFFFull)));
        VX_CHECK(!vx::bit::parity(static_cast<uint64_t>(0xFFFFFFFFFFFFFFFFull)));
    };
}

//=============================================================================
// has_single_bit / is_pow2
//=============================================================================

VX_TEST_CASE(has_single_bit)
{
    VX_SECTION("has_single_bit uint8_t");
    {
        VX_CHECK(!vx::bit::has_single_bit(static_cast<uint8_t>(0x00)));
        VX_CHECK(!vx::bit::has_single_bit(static_cast<uint8_t>(0xFF)));
        VX_CHECK(!vx::bit::has_single_bit(static_cast<uint8_t>(0x03)));
        VX_CHECK(!vx::bit::has_single_bit(static_cast<uint8_t>(0x81)));
        VX_CHECK(vx::bit::has_single_bit(static_cast<uint8_t>(0x01)));
        VX_CHECK(vx::bit::has_single_bit(static_cast<uint8_t>(0x10)));
        VX_CHECK(vx::bit::has_single_bit(static_cast<uint8_t>(0x80)));
    };

    VX_SECTION("has_single_bit uint16_t");
    {
        VX_CHECK(!vx::bit::has_single_bit(static_cast<uint16_t>(0x0000)));
        VX_CHECK(!vx::bit::has_single_bit(static_cast<uint16_t>(0xFFFF)));
        VX_CHECK(!vx::bit::has_single_bit(static_cast<uint16_t>(0x0300)));
        VX_CHECK(!vx::bit::has_single_bit(static_cast<uint16_t>(0x8001)));
        VX_CHECK(vx::bit::has_single_bit(static_cast<uint16_t>(0x0001)));
        VX_CHECK(vx::bit::has_single_bit(static_cast<uint16_t>(0x0100)));
        VX_CHECK(vx::bit::has_single_bit(static_cast<uint16_t>(0x8000)));
    };

    VX_SECTION("has_single_bit uint32_t");
    {
        VX_CHECK(!vx::bit::has_single_bit(static_cast<uint32_t>(0x00000000)));
        VX_CHECK(!vx::bit::has_single_bit(static_cast<uint32_t>(0xFFFFFFFF)));
        VX_CHECK(!vx::bit::has_single_bit(static_cast<uint32_t>(0x00030000)));
        VX_CHECK(!vx::bit::has_single_bit(static_cast<uint32_t>(0x80000001)));
        VX_CHECK(vx::bit::has_single_bit(static_cast<uint32_t>(0x00000001)));
        VX_CHECK(vx::bit::has_single_bit(static_cast<uint32_t>(0x00010000)));
        VX_CHECK(vx::bit::has_single_bit(static_cast<uint32_t>(0x80000000)));
    };

    VX_SECTION("has_single_bit uint64_t");
    {
        VX_CHECK(!vx::bit::has_single_bit(static_cast<uint64_t>(0x0000000000000000ull)));
        VX_CHECK(!vx::bit::has_single_bit(static_cast<uint64_t>(0xFFFFFFFFFFFFFFFFull)));
        VX_CHECK(!vx::bit::has_single_bit(static_cast<uint64_t>(0x0000000300000000ull)));
        VX_CHECK(!vx::bit::has_single_bit(static_cast<uint64_t>(0x8000000000000001ull)));
        VX_CHECK(vx::bit::has_single_bit(static_cast<uint64_t>(0x0000000000000001ull)));
        VX_CHECK(vx::bit::has_single_bit(static_cast<uint64_t>(0x0000000100000000ull)));
        VX_CHECK(vx::bit::has_single_bit(static_cast<uint64_t>(0x8000000000000000ull)));
    };
}

VX_TEST_CASE(is_pow2)
{
    VX_SECTION("is_pow2 uint8_t");
    {
        VX_CHECK(!vx::bit::is_pow2(static_cast<uint8_t>(0)));
        VX_CHECK(vx::bit::is_pow2(static_cast<uint8_t>(1)));
        VX_CHECK(vx::bit::is_pow2(static_cast<uint8_t>(2)));
        VX_CHECK(!vx::bit::is_pow2(static_cast<uint8_t>(3)));
        VX_CHECK(!vx::bit::is_pow2(static_cast<uint8_t>(6)));
        VX_CHECK(vx::bit::is_pow2(static_cast<uint8_t>(0x80)));
        VX_CHECK(!vx::bit::is_pow2(static_cast<uint8_t>(0xFF)));
    };

    VX_SECTION("is_pow2 uint16_t");
    {
        VX_CHECK(!vx::bit::is_pow2(static_cast<uint16_t>(0)));
        VX_CHECK(vx::bit::is_pow2(static_cast<uint16_t>(1)));
        VX_CHECK(vx::bit::is_pow2(static_cast<uint16_t>(0x0400)));
        VX_CHECK(!vx::bit::is_pow2(static_cast<uint16_t>(0x0401)));
        VX_CHECK(vx::bit::is_pow2(static_cast<uint16_t>(0x8000)));
        VX_CHECK(!vx::bit::is_pow2(static_cast<uint16_t>(0xFFFF)));
    };

    VX_SECTION("is_pow2 uint32_t");
    {
        VX_CHECK(!vx::bit::is_pow2(static_cast<uint32_t>(0)));
        VX_CHECK(vx::bit::is_pow2(static_cast<uint32_t>(1)));
        VX_CHECK(vx::bit::is_pow2(static_cast<uint32_t>(64)));
        VX_CHECK(!vx::bit::is_pow2(static_cast<uint32_t>(96)));
        VX_CHECK(vx::bit::is_pow2(static_cast<uint32_t>(0x80000000)));
        VX_CHECK(!vx::bit::is_pow2(static_cast<uint32_t>(0xFFFFFFFF)));
    };

    VX_SECTION("is_pow2 uint64_t");
    {
        VX_CHECK(!vx::bit::is_pow2(static_cast<uint64_t>(0)));
        VX_CHECK(vx::bit::is_pow2(static_cast<uint64_t>(1)));
        VX_CHECK(vx::bit::is_pow2(static_cast<uint64_t>(0x0000000100000000ull)));
        VX_CHECK(!vx::bit::is_pow2(static_cast<uint64_t>(0x0000000100000001ull)));
        VX_CHECK(vx::bit::is_pow2(static_cast<uint64_t>(0x8000000000000000ull)));
        VX_CHECK(!vx::bit::is_pow2(static_cast<uint64_t>(0xFFFFFFFFFFFFFFFFull)));
    };
}

//=============================================================================
// countl_zero
//=============================================================================

VX_TEST_CASE(countl_zero)
{
    VX_SECTION("countl_zero uint8_t");
    {
        VX_CHECK(vx::bit::countl_zero(static_cast<uint8_t>(0x00)) == 8);
        VX_CHECK(vx::bit::countl_zero(static_cast<uint8_t>(0xFF)) == 0);
        VX_CHECK(vx::bit::countl_zero(static_cast<uint8_t>(0x01)) == 7);
        VX_CHECK(vx::bit::countl_zero(static_cast<uint8_t>(0x80)) == 0);
        VX_CHECK(vx::bit::countl_zero(static_cast<uint8_t>(0x10)) == 3);
    };

    VX_SECTION("countl_zero uint16_t");
    {
        VX_CHECK(vx::bit::countl_zero(static_cast<uint16_t>(0x0000)) == 16);
        VX_CHECK(vx::bit::countl_zero(static_cast<uint16_t>(0xFFFF)) == 0);
        VX_CHECK(vx::bit::countl_zero(static_cast<uint16_t>(0x0001)) == 15);
        VX_CHECK(vx::bit::countl_zero(static_cast<uint16_t>(0x8000)) == 0);
        VX_CHECK(vx::bit::countl_zero(static_cast<uint16_t>(0x0100)) == 7);
    };

    VX_SECTION("countl_zero uint32_t");
    {
        VX_CHECK(vx::bit::countl_zero(static_cast<uint32_t>(0x00000000)) == 32);
        VX_CHECK(vx::bit::countl_zero(static_cast<uint32_t>(0xFFFFFFFF)) == 0);
        VX_CHECK(vx::bit::countl_zero(static_cast<uint32_t>(0x00000001)) == 31);
        VX_CHECK(vx::bit::countl_zero(static_cast<uint32_t>(0x80000000)) == 0);
        VX_CHECK(vx::bit::countl_zero(static_cast<uint32_t>(0x00010000)) == 15);
    };

    VX_SECTION("countl_zero uint64_t");
    {
        VX_CHECK(vx::bit::countl_zero(static_cast<uint64_t>(0x0000000000000000ull)) == 64);
        VX_CHECK(vx::bit::countl_zero(static_cast<uint64_t>(0xFFFFFFFFFFFFFFFFull)) == 0);
        VX_CHECK(vx::bit::countl_zero(static_cast<uint64_t>(0x0000000000000001ull)) == 63);
        VX_CHECK(vx::bit::countl_zero(static_cast<uint64_t>(0x8000000000000000ull)) == 0);
        VX_CHECK(vx::bit::countl_zero(static_cast<uint64_t>(0x0000000100000000ull)) == 31);
    };
}

//=============================================================================
// countl_one
//=============================================================================

VX_TEST_CASE(countl_one)
{
    VX_SECTION("countl_one uint8_t");
    {
        VX_CHECK(vx::bit::countl_one(static_cast<uint8_t>(0x00)) == 0);
        VX_CHECK(vx::bit::countl_one(static_cast<uint8_t>(0xFF)) == 8);
        VX_CHECK(vx::bit::countl_one(static_cast<uint8_t>(0x01)) == 0);
        VX_CHECK(vx::bit::countl_one(static_cast<uint8_t>(0x80)) == 1);
        VX_CHECK(vx::bit::countl_one(static_cast<uint8_t>(0xF0)) == 4);
        VX_CHECK(vx::bit::countl_one(static_cast<uint8_t>(0xFE)) == 7);
    };

    VX_SECTION("countl_one uint16_t");
    {
        VX_CHECK(vx::bit::countl_one(static_cast<uint16_t>(0x0000)) == 0);
        VX_CHECK(vx::bit::countl_one(static_cast<uint16_t>(0xFFFF)) == 16);
        VX_CHECK(vx::bit::countl_one(static_cast<uint16_t>(0x0001)) == 0);
        VX_CHECK(vx::bit::countl_one(static_cast<uint16_t>(0x8000)) == 1);
        VX_CHECK(vx::bit::countl_one(static_cast<uint16_t>(0xFF00)) == 8);
    };

    VX_SECTION("countl_one uint32_t");
    {
        VX_CHECK(vx::bit::countl_one(static_cast<uint32_t>(0x00000000)) == 0);
        VX_CHECK(vx::bit::countl_one(static_cast<uint32_t>(0xFFFFFFFF)) == 32);
        VX_CHECK(vx::bit::countl_one(static_cast<uint32_t>(0x00000001)) == 0);
        VX_CHECK(vx::bit::countl_one(static_cast<uint32_t>(0x80000000)) == 1);
        VX_CHECK(vx::bit::countl_one(static_cast<uint32_t>(0xFFFF0000)) == 16);
    };

    VX_SECTION("countl_one uint64_t");
    {
        VX_CHECK(vx::bit::countl_one(static_cast<uint64_t>(0x0000000000000000ull)) == 0);
        VX_CHECK(vx::bit::countl_one(static_cast<uint64_t>(0xFFFFFFFFFFFFFFFFull)) == 64);
        VX_CHECK(vx::bit::countl_one(static_cast<uint64_t>(0x0000000000000001ull)) == 0);
        VX_CHECK(vx::bit::countl_one(static_cast<uint64_t>(0x8000000000000000ull)) == 1);
        VX_CHECK(vx::bit::countl_one(static_cast<uint64_t>(0xFFFFFFFF00000000ull)) == 32);
    };
}

//=============================================================================
// countr_zero
//=============================================================================

VX_TEST_CASE(countr_zero)
{
    VX_SECTION("countr_zero uint8_t");
    {
        VX_CHECK(vx::bit::countr_zero(static_cast<uint8_t>(0x00)) == 8);
        VX_CHECK(vx::bit::countr_zero(static_cast<uint8_t>(0xFF)) == 0);
        VX_CHECK(vx::bit::countr_zero(static_cast<uint8_t>(0x01)) == 0);
        VX_CHECK(vx::bit::countr_zero(static_cast<uint8_t>(0x80)) == 7);
        VX_CHECK(vx::bit::countr_zero(static_cast<uint8_t>(0x10)) == 4);
    };

    VX_SECTION("countr_zero uint16_t");
    {
        VX_CHECK(vx::bit::countr_zero(static_cast<uint16_t>(0x0000)) == 16);
        VX_CHECK(vx::bit::countr_zero(static_cast<uint16_t>(0xFFFF)) == 0);
        VX_CHECK(vx::bit::countr_zero(static_cast<uint16_t>(0x0001)) == 0);
        VX_CHECK(vx::bit::countr_zero(static_cast<uint16_t>(0x8000)) == 15);
        VX_CHECK(vx::bit::countr_zero(static_cast<uint16_t>(0x0100)) == 8);
    };

    VX_SECTION("countr_zero uint32_t");
    {
        VX_CHECK(vx::bit::countr_zero(static_cast<uint32_t>(0x00000000)) == 32);
        VX_CHECK(vx::bit::countr_zero(static_cast<uint32_t>(0xFFFFFFFF)) == 0);
        VX_CHECK(vx::bit::countr_zero(static_cast<uint32_t>(0x00000001)) == 0);
        VX_CHECK(vx::bit::countr_zero(static_cast<uint32_t>(0x80000000)) == 31);
        VX_CHECK(vx::bit::countr_zero(static_cast<uint32_t>(0x00010000)) == 16);
    };

    VX_SECTION("countr_zero uint64_t");
    {
        VX_CHECK(vx::bit::countr_zero(static_cast<uint64_t>(0x0000000000000000ull)) == 64);
        VX_CHECK(vx::bit::countr_zero(static_cast<uint64_t>(0xFFFFFFFFFFFFFFFFull)) == 0);
        VX_CHECK(vx::bit::countr_zero(static_cast<uint64_t>(0x0000000000000001ull)) == 0);
        VX_CHECK(vx::bit::countr_zero(static_cast<uint64_t>(0x8000000000000000ull)) == 63);
        VX_CHECK(vx::bit::countr_zero(static_cast<uint64_t>(0x0000000100000000ull)) == 32);
    };
}

//=============================================================================
// countr_one
//=============================================================================

VX_TEST_CASE(countr_one)
{
    VX_SECTION("countr_one uint8_t");
    {
        VX_CHECK(vx::bit::countr_one(static_cast<uint8_t>(0x00)) == 0);
        VX_CHECK(vx::bit::countr_one(static_cast<uint8_t>(0xFF)) == 8);
        VX_CHECK(vx::bit::countr_one(static_cast<uint8_t>(0x01)) == 1);
        VX_CHECK(vx::bit::countr_one(static_cast<uint8_t>(0x80)) == 0);
        VX_CHECK(vx::bit::countr_one(static_cast<uint8_t>(0x0F)) == 4);
        VX_CHECK(vx::bit::countr_one(static_cast<uint8_t>(0x7F)) == 7);
    };

    VX_SECTION("countr_one uint16_t");
    {
        VX_CHECK(vx::bit::countr_one(static_cast<uint16_t>(0x0000)) == 0);
        VX_CHECK(vx::bit::countr_one(static_cast<uint16_t>(0xFFFF)) == 16);
        VX_CHECK(vx::bit::countr_one(static_cast<uint16_t>(0x0001)) == 1);
        VX_CHECK(vx::bit::countr_one(static_cast<uint16_t>(0x8000)) == 0);
        VX_CHECK(vx::bit::countr_one(static_cast<uint16_t>(0x00FF)) == 8);
    };

    VX_SECTION("countr_one uint32_t");
    {
        VX_CHECK(vx::bit::countr_one(static_cast<uint32_t>(0x00000000)) == 0);
        VX_CHECK(vx::bit::countr_one(static_cast<uint32_t>(0xFFFFFFFF)) == 32);
        VX_CHECK(vx::bit::countr_one(static_cast<uint32_t>(0x00000001)) == 1);
        VX_CHECK(vx::bit::countr_one(static_cast<uint32_t>(0x80000000)) == 0);
        VX_CHECK(vx::bit::countr_one(static_cast<uint32_t>(0x0000FFFF)) == 16);
    };

    VX_SECTION("countr_one uint64_t");
    {
        VX_CHECK(vx::bit::countr_one(static_cast<uint64_t>(0x0000000000000000ull)) == 0);
        VX_CHECK(vx::bit::countr_one(static_cast<uint64_t>(0xFFFFFFFFFFFFFFFFull)) == 64);
        VX_CHECK(vx::bit::countr_one(static_cast<uint64_t>(0x0000000000000001ull)) == 1);
        VX_CHECK(vx::bit::countr_one(static_cast<uint64_t>(0x8000000000000000ull)) == 0);
        VX_CHECK(vx::bit::countr_one(static_cast<uint64_t>(0x00000000FFFFFFFFull)) == 32);
    };
}

//=============================================================================
// bit_width
//=============================================================================

VX_TEST_CASE(bit_width)
{
    VX_SECTION("bit_width uint8_t");
    {
        VX_CHECK(vx::bit::bit_width(static_cast<uint8_t>(0x00)) == 0);
        VX_CHECK(vx::bit::bit_width(static_cast<uint8_t>(0xFF)) == 8);
        VX_CHECK(vx::bit::bit_width(static_cast<uint8_t>(0x01)) == 1);
        VX_CHECK(vx::bit::bit_width(static_cast<uint8_t>(0x80)) == 8);
        VX_CHECK(vx::bit::bit_width(static_cast<uint8_t>(0x0F)) == 4);
        VX_CHECK(vx::bit::bit_width(static_cast<uint8_t>(0x10)) == 5);
    };

    VX_SECTION("bit_width uint16_t");
    {
        VX_CHECK(vx::bit::bit_width(static_cast<uint16_t>(0x0000)) == 0);
        VX_CHECK(vx::bit::bit_width(static_cast<uint16_t>(0xFFFF)) == 16);
        VX_CHECK(vx::bit::bit_width(static_cast<uint16_t>(0x0001)) == 1);
        VX_CHECK(vx::bit::bit_width(static_cast<uint16_t>(0x8000)) == 16);
        VX_CHECK(vx::bit::bit_width(static_cast<uint16_t>(0x0100)) == 9);
    };

    VX_SECTION("bit_width uint32_t");
    {
        VX_CHECK(vx::bit::bit_width(static_cast<uint32_t>(0x00000000)) == 0);
        VX_CHECK(vx::bit::bit_width(static_cast<uint32_t>(0xFFFFFFFF)) == 32);
        VX_CHECK(vx::bit::bit_width(static_cast<uint32_t>(0x00000001)) == 1);
        VX_CHECK(vx::bit::bit_width(static_cast<uint32_t>(0x80000000)) == 32);
        VX_CHECK(vx::bit::bit_width(static_cast<uint32_t>(0x00010000)) == 17);
    };

    VX_SECTION("bit_width uint64_t");
    {
        VX_CHECK(vx::bit::bit_width(static_cast<uint64_t>(0x0000000000000000ull)) == 0);
        VX_CHECK(vx::bit::bit_width(static_cast<uint64_t>(0xFFFFFFFFFFFFFFFFull)) == 64);
        VX_CHECK(vx::bit::bit_width(static_cast<uint64_t>(0x0000000000000001ull)) == 1);
        VX_CHECK(vx::bit::bit_width(static_cast<uint64_t>(0x8000000000000000ull)) == 64);
        VX_CHECK(vx::bit::bit_width(static_cast<uint64_t>(0x0000000100000000ull)) == 33);
    };
}

//=============================================================================
// log2_floor
//=============================================================================

VX_TEST_CASE(log2_floor)
{
    VX_SECTION("log2_floor uint8_t");
    {
        VX_CHECK(vx::bit::log2_floor(static_cast<uint8_t>(0x01)) == 0);
        VX_CHECK(vx::bit::log2_floor(static_cast<uint8_t>(0x02)) == 1);
        VX_CHECK(vx::bit::log2_floor(static_cast<uint8_t>(0x0F)) == 3);
        VX_CHECK(vx::bit::log2_floor(static_cast<uint8_t>(0x10)) == 4);
        VX_CHECK(vx::bit::log2_floor(static_cast<uint8_t>(0x80)) == 7);
        VX_CHECK(vx::bit::log2_floor(static_cast<uint8_t>(0xFF)) == 7);
    };

    VX_SECTION("log2_floor uint16_t");
    {
        VX_CHECK(vx::bit::log2_floor(static_cast<uint16_t>(0x0001)) == 0);
        VX_CHECK(vx::bit::log2_floor(static_cast<uint16_t>(0x00FF)) == 7);
        VX_CHECK(vx::bit::log2_floor(static_cast<uint16_t>(0x0100)) == 8);
        VX_CHECK(vx::bit::log2_floor(static_cast<uint16_t>(0x8000)) == 15);
        VX_CHECK(vx::bit::log2_floor(static_cast<uint16_t>(0xFFFF)) == 15);
    };

    VX_SECTION("log2_floor uint32_t");
    {
        VX_CHECK(vx::bit::log2_floor(static_cast<uint32_t>(1)) == 0);
        VX_CHECK(vx::bit::log2_floor(static_cast<uint32_t>(1000)) == 9);
        VX_CHECK(vx::bit::log2_floor(static_cast<uint32_t>(1024)) == 10);
        VX_CHECK(vx::bit::log2_floor(static_cast<uint32_t>(0x80000000)) == 31);
        VX_CHECK(vx::bit::log2_floor(static_cast<uint32_t>(0xFFFFFFFF)) == 31);
    };

    VX_SECTION("log2_floor uint64_t");
    {
        VX_CHECK(vx::bit::log2_floor(static_cast<uint64_t>(1)) == 0);
        VX_CHECK(vx::bit::log2_floor(static_cast<uint64_t>(0x00000000FFFFFFFFull)) == 31);
        VX_CHECK(vx::bit::log2_floor(static_cast<uint64_t>(0x0000000100000000ull)) == 32);
        VX_CHECK(vx::bit::log2_floor(static_cast<uint64_t>(0x8000000000000000ull)) == 63);
        VX_CHECK(vx::bit::log2_floor(static_cast<uint64_t>(0xFFFFFFFFFFFFFFFFull)) == 63);
    };
}

//=============================================================================
// log2_ceil
//=============================================================================

VX_TEST_CASE(log2_ceil)
{
    VX_SECTION("log2_ceil uint8_t");
    {
        VX_CHECK(vx::bit::log2_ceil(static_cast<uint8_t>(0x01)) == 0);
        VX_CHECK(vx::bit::log2_ceil(static_cast<uint8_t>(0x02)) == 1);
        VX_CHECK(vx::bit::log2_ceil(static_cast<uint8_t>(0x03)) == 2);
        VX_CHECK(vx::bit::log2_ceil(static_cast<uint8_t>(0x10)) == 4);
        VX_CHECK(vx::bit::log2_ceil(static_cast<uint8_t>(0x11)) == 5);
        VX_CHECK(vx::bit::log2_ceil(static_cast<uint8_t>(0x80)) == 7);
        VX_CHECK(vx::bit::log2_ceil(static_cast<uint8_t>(0x81)) == 8);
        VX_CHECK(vx::bit::log2_ceil(static_cast<uint8_t>(0xFF)) == 8);
    };

    VX_SECTION("log2_ceil uint16_t");
    {
        VX_CHECK(vx::bit::log2_ceil(static_cast<uint16_t>(0x0001)) == 0);
        VX_CHECK(vx::bit::log2_ceil(static_cast<uint16_t>(0x0100)) == 8);
        VX_CHECK(vx::bit::log2_ceil(static_cast<uint16_t>(0x0101)) == 9);
        VX_CHECK(vx::bit::log2_ceil(static_cast<uint16_t>(0x8000)) == 15);
        VX_CHECK(vx::bit::log2_ceil(static_cast<uint16_t>(0x8001)) == 16);
        VX_CHECK(vx::bit::log2_ceil(static_cast<uint16_t>(0xFFFF)) == 16);
    };

    VX_SECTION("log2_ceil uint32_t");
    {
        VX_CHECK(vx::bit::log2_ceil(static_cast<uint32_t>(1)) == 0);
        VX_CHECK(vx::bit::log2_ceil(static_cast<uint32_t>(1000)) == 10);
        VX_CHECK(vx::bit::log2_ceil(static_cast<uint32_t>(1024)) == 10);
        VX_CHECK(vx::bit::log2_ceil(static_cast<uint32_t>(1025)) == 11);
        VX_CHECK(vx::bit::log2_ceil(static_cast<uint32_t>(0x80000000)) == 31);
        VX_CHECK(vx::bit::log2_ceil(static_cast<uint32_t>(0xFFFFFFFF)) == 32);
    };

    VX_SECTION("log2_ceil uint64_t");
    {
        VX_CHECK(vx::bit::log2_ceil(static_cast<uint64_t>(1)) == 0);
        VX_CHECK(vx::bit::log2_ceil(static_cast<uint64_t>(0x0000000100000000ull)) == 32);
        VX_CHECK(vx::bit::log2_ceil(static_cast<uint64_t>(0x0000000100000001ull)) == 33);
        VX_CHECK(vx::bit::log2_ceil(static_cast<uint64_t>(0x8000000000000000ull)) == 63);
        VX_CHECK(vx::bit::log2_ceil(static_cast<uint64_t>(0xFFFFFFFFFFFFFFFFull)) == 64);
    };
}

//=============================================================================
// bit_floor
//=============================================================================

VX_TEST_CASE(bit_floor)
{
    VX_SECTION("bit_floor uint8_t");
    {
        VX_CHECK(vx::bit::bit_floor(static_cast<uint8_t>(0x00)) == 0x00);
        VX_CHECK(vx::bit::bit_floor(static_cast<uint8_t>(0x01)) == 0x01);
        VX_CHECK(vx::bit::bit_floor(static_cast<uint8_t>(0x11)) == 0x10);
        VX_CHECK(vx::bit::bit_floor(static_cast<uint8_t>(0x7F)) == 0x40);
        VX_CHECK(vx::bit::bit_floor(static_cast<uint8_t>(0x80)) == 0x80);
        VX_CHECK(vx::bit::bit_floor(static_cast<uint8_t>(0xFF)) == 0x80);
    };

    VX_SECTION("bit_floor uint16_t");
    {
        VX_CHECK(vx::bit::bit_floor(static_cast<uint16_t>(0x0000)) == 0x0000);
        VX_CHECK(vx::bit::bit_floor(static_cast<uint16_t>(0x0001)) == 0x0001);
        VX_CHECK(vx::bit::bit_floor(static_cast<uint16_t>(0x0123)) == 0x0100);
        VX_CHECK(vx::bit::bit_floor(static_cast<uint16_t>(0x8000)) == 0x8000);
        VX_CHECK(vx::bit::bit_floor(static_cast<uint16_t>(0xFFFF)) == 0x8000);
    };

    VX_SECTION("bit_floor uint32_t");
    {
        VX_CHECK(vx::bit::bit_floor(static_cast<uint32_t>(0x00000000)) == 0x00000000u);
        VX_CHECK(vx::bit::bit_floor(static_cast<uint32_t>(0x00000001)) == 0x00000001u);
        VX_CHECK(vx::bit::bit_floor(static_cast<uint32_t>(0x12345678)) == 0x10000000u);
        VX_CHECK(vx::bit::bit_floor(static_cast<uint32_t>(0x80000000)) == 0x80000000u);
        VX_CHECK(vx::bit::bit_floor(static_cast<uint32_t>(0xFFFFFFFF)) == 0x80000000u);
    };

    VX_SECTION("bit_floor uint64_t");
    {
        VX_CHECK(vx::bit::bit_floor(static_cast<uint64_t>(0x0000000000000000ull)) == 0x0000000000000000ull);
        VX_CHECK(vx::bit::bit_floor(static_cast<uint64_t>(0x0000000000000001ull)) == 0x0000000000000001ull);
        VX_CHECK(vx::bit::bit_floor(static_cast<uint64_t>(0x0123456789ABCDEFull)) == 0x0100000000000000ull);
        VX_CHECK(vx::bit::bit_floor(static_cast<uint64_t>(0x8000000000000000ull)) == 0x8000000000000000ull);
        VX_CHECK(vx::bit::bit_floor(static_cast<uint64_t>(0xFFFFFFFFFFFFFFFFull)) == 0x8000000000000000ull);
    };
}

//=============================================================================
// bit_ceil (inputs above the top bit are not tested: result not representable)
//=============================================================================

VX_TEST_CASE(bit_ceil)
{
    VX_SECTION("bit_ceil uint8_t");
    {
        VX_CHECK(vx::bit::bit_ceil(static_cast<uint8_t>(0x00)) == 0x01);
        VX_CHECK(vx::bit::bit_ceil(static_cast<uint8_t>(0x01)) == 0x01);
        VX_CHECK(vx::bit::bit_ceil(static_cast<uint8_t>(0x02)) == 0x02);
        VX_CHECK(vx::bit::bit_ceil(static_cast<uint8_t>(0x03)) == 0x04);
        VX_CHECK(vx::bit::bit_ceil(static_cast<uint8_t>(0x11)) == 0x20);
        VX_CHECK(vx::bit::bit_ceil(static_cast<uint8_t>(0x40)) == 0x40);
        VX_CHECK(vx::bit::bit_ceil(static_cast<uint8_t>(0x41)) == 0x80);
        VX_CHECK(vx::bit::bit_ceil(static_cast<uint8_t>(0x80)) == 0x80);
    };

    VX_SECTION("bit_ceil uint16_t");
    {
        VX_CHECK(vx::bit::bit_ceil(static_cast<uint16_t>(0x0000)) == 0x0001);
        VX_CHECK(vx::bit::bit_ceil(static_cast<uint16_t>(0x0001)) == 0x0001);
        VX_CHECK(vx::bit::bit_ceil(static_cast<uint16_t>(0x0100)) == 0x0100);
        VX_CHECK(vx::bit::bit_ceil(static_cast<uint16_t>(0x0101)) == 0x0200);
        VX_CHECK(vx::bit::bit_ceil(static_cast<uint16_t>(0x4001)) == 0x8000);
        VX_CHECK(vx::bit::bit_ceil(static_cast<uint16_t>(0x8000)) == 0x8000);
    };

    VX_SECTION("bit_ceil uint32_t");
    {
        VX_CHECK(vx::bit::bit_ceil(static_cast<uint32_t>(0x00000000)) == 0x00000001u);
        VX_CHECK(vx::bit::bit_ceil(static_cast<uint32_t>(0x00000001)) == 0x00000001u);
        VX_CHECK(vx::bit::bit_ceil(static_cast<uint32_t>(0x00010000)) == 0x00010000u);
        VX_CHECK(vx::bit::bit_ceil(static_cast<uint32_t>(0x00010001)) == 0x00020000u);
        VX_CHECK(vx::bit::bit_ceil(static_cast<uint32_t>(0x40000001)) == 0x80000000u);
        VX_CHECK(vx::bit::bit_ceil(static_cast<uint32_t>(0x80000000)) == 0x80000000u);
    };

    VX_SECTION("bit_ceil uint64_t");
    {
        VX_CHECK(vx::bit::bit_ceil(static_cast<uint64_t>(0x0000000000000000ull)) == 0x0000000000000001ull);
        VX_CHECK(vx::bit::bit_ceil(static_cast<uint64_t>(0x0000000000000001ull)) == 0x0000000000000001ull);
        VX_CHECK(vx::bit::bit_ceil(static_cast<uint64_t>(0x0000000100000000ull)) == 0x0000000100000000ull);
        VX_CHECK(vx::bit::bit_ceil(static_cast<uint64_t>(0x0000000100000001ull)) == 0x0000000200000000ull);
        VX_CHECK(vx::bit::bit_ceil(static_cast<uint64_t>(0x4000000000000001ull)) == 0x8000000000000000ull);
        VX_CHECK(vx::bit::bit_ceil(static_cast<uint64_t>(0x8000000000000000ull)) == 0x8000000000000000ull);
    };
}

//=============================================================================
// rotl
//=============================================================================

VX_TEST_CASE(rotl)
{
    VX_SECTION("rotl uint8_t");
    {
        VX_CHECK(vx::bit::rotl(static_cast<uint8_t>(0xAA), 3) == 0x55);
        VX_CHECK(vx::bit::rotl(static_cast<uint8_t>(0x01), 1) == 0x02);
        VX_CHECK(vx::bit::rotl(static_cast<uint8_t>(0x01), 7) == 0x80);
        VX_CHECK(vx::bit::rotl(static_cast<uint8_t>(0x81), 1) == 0x03);
        VX_CHECK(vx::bit::rotl(static_cast<uint8_t>(0x12), 4) == 0x21);
        VX_CHECK(vx::bit::rotl(static_cast<uint8_t>(0xFF), 4) == 0xFF);
        // shift of 0 and full width are identity
        VX_CHECK(vx::bit::rotl(static_cast<uint8_t>(0xAA), 0) == 0xAA);
        VX_CHECK(vx::bit::rotl(static_cast<uint8_t>(0xAA), 8) == 0xAA);
        // shifts wrap modulo width
        VX_CHECK(vx::bit::rotl(static_cast<uint8_t>(0x81), 9) == 0x03);
        // negative shift rotates the other way
        VX_CHECK(vx::bit::rotl(static_cast<uint8_t>(0x01), -1) == 0x80);
    };

    VX_SECTION("rotl uint16_t");
    {
        VX_CHECK(vx::bit::rotl(static_cast<uint16_t>(0xAAAA), 5) == 0x5555);
        VX_CHECK(vx::bit::rotl(static_cast<uint16_t>(0x0001), 1) == 0x0002);
        VX_CHECK(vx::bit::rotl(static_cast<uint16_t>(0x0001), 15) == 0x8000);
        VX_CHECK(vx::bit::rotl(static_cast<uint16_t>(0x8001), 1) == 0x0003);
        VX_CHECK(vx::bit::rotl(static_cast<uint16_t>(0x1234), 4) == 0x2341);
        VX_CHECK(vx::bit::rotl(static_cast<uint16_t>(0xFFFF), 8) == 0xFFFF);
        VX_CHECK(vx::bit::rotl(static_cast<uint16_t>(0x1234), 0) == 0x1234);
        VX_CHECK(vx::bit::rotl(static_cast<uint16_t>(0x1234), 16) == 0x1234);
        VX_CHECK(vx::bit::rotl(static_cast<uint16_t>(0x8001), 17) == 0x0003);
        VX_CHECK(vx::bit::rotl(static_cast<uint16_t>(0x0001), -1) == 0x8000);
    };

    VX_SECTION("rotl uint32_t");
    {
        VX_CHECK(vx::bit::rotl(static_cast<uint32_t>(0xAAAAAAAA), 5) == 0x55555555u);
        VX_CHECK(vx::bit::rotl(static_cast<uint32_t>(0x00000001), 1) == 0x00000002u);
        VX_CHECK(vx::bit::rotl(static_cast<uint32_t>(0x00000001), 31) == 0x80000000u);
        VX_CHECK(vx::bit::rotl(static_cast<uint32_t>(0x12345678), 4) == 0x23456781u);
        VX_CHECK(vx::bit::rotl(static_cast<uint32_t>(0x12345678), 8) == 0x34567812u);
        VX_CHECK(vx::bit::rotl(static_cast<uint32_t>(0xFFFFFFFF), 16) == 0xFFFFFFFFu);
        VX_CHECK(vx::bit::rotl(static_cast<uint32_t>(0x12345678), 0) == 0x12345678u);
        VX_CHECK(vx::bit::rotl(static_cast<uint32_t>(0x12345678), 32) == 0x12345678u);
        VX_CHECK(vx::bit::rotl(static_cast<uint32_t>(0x80000001), 33) == 0x00000003u);
        VX_CHECK(vx::bit::rotl(static_cast<uint32_t>(0x12345678), -4) == 0x81234567u);
    };

    VX_SECTION("rotl uint64_t");
    {
        VX_CHECK(vx::bit::rotl(static_cast<uint64_t>(0xAAAAAAAAAAAAAAAAull), 5) == 0x5555555555555555ull);
        VX_CHECK(vx::bit::rotl(static_cast<uint64_t>(0x0000000000000001ull), 1) == 0x0000000000000002ull);
        VX_CHECK(vx::bit::rotl(static_cast<uint64_t>(0x0000000000000001ull), 63) == 0x8000000000000000ull);
        VX_CHECK(vx::bit::rotl(static_cast<uint64_t>(0x0123456789ABCDEFull), 4) == 0x123456789ABCDEF0ull);
        VX_CHECK(vx::bit::rotl(static_cast<uint64_t>(0x0123456789ABCDEFull), 8) == 0x23456789ABCDEF01ull);
        VX_CHECK(vx::bit::rotl(static_cast<uint64_t>(0xFFFFFFFFFFFFFFFFull), 32) == 0xFFFFFFFFFFFFFFFFull);
        VX_CHECK(vx::bit::rotl(static_cast<uint64_t>(0x0123456789ABCDEFull), 0) == 0x0123456789ABCDEFull);
        VX_CHECK(vx::bit::rotl(static_cast<uint64_t>(0x0123456789ABCDEFull), 64) == 0x0123456789ABCDEFull);
        VX_CHECK(vx::bit::rotl(static_cast<uint64_t>(0x8000000000000001ull), 65) == 0x0000000000000003ull);
        VX_CHECK(vx::bit::rotl(static_cast<uint64_t>(0x0123456789ABCDEFull), -4) == 0xF0123456789ABCDEull);
    };
}

//=============================================================================
// rotr
//=============================================================================

VX_TEST_CASE(rotr)
{
    VX_SECTION("rotr uint8_t");
    {
        VX_CHECK(vx::bit::rotr(static_cast<uint8_t>(0xAA), 3) == 0x55);
        VX_CHECK(vx::bit::rotr(static_cast<uint8_t>(0x01), 1) == 0x80);
        VX_CHECK(vx::bit::rotr(static_cast<uint8_t>(0x01), 7) == 0x02);
        VX_CHECK(vx::bit::rotr(static_cast<uint8_t>(0x81), 1) == 0xC0);
        VX_CHECK(vx::bit::rotr(static_cast<uint8_t>(0x12), 4) == 0x21);
        VX_CHECK(vx::bit::rotr(static_cast<uint8_t>(0xFF), 4) == 0xFF);
        VX_CHECK(vx::bit::rotr(static_cast<uint8_t>(0xAA), 0) == 0xAA);
        VX_CHECK(vx::bit::rotr(static_cast<uint8_t>(0xAA), 8) == 0xAA);
        VX_CHECK(vx::bit::rotr(static_cast<uint8_t>(0x81), 9) == 0xC0);
        VX_CHECK(vx::bit::rotr(static_cast<uint8_t>(0x01), -1) == 0x02);
    };

    VX_SECTION("rotr uint16_t");
    {
        VX_CHECK(vx::bit::rotr(static_cast<uint16_t>(0xAAAA), 5) == 0x5555);
        VX_CHECK(vx::bit::rotr(static_cast<uint16_t>(0x0001), 1) == 0x8000);
        VX_CHECK(vx::bit::rotr(static_cast<uint16_t>(0x0001), 15) == 0x0002);
        VX_CHECK(vx::bit::rotr(static_cast<uint16_t>(0x1234), 4) == 0x4123);
        VX_CHECK(vx::bit::rotr(static_cast<uint16_t>(0xFFFF), 8) == 0xFFFF);
        VX_CHECK(vx::bit::rotr(static_cast<uint16_t>(0x1234), 0) == 0x1234);
        VX_CHECK(vx::bit::rotr(static_cast<uint16_t>(0x1234), 16) == 0x1234);
        VX_CHECK(vx::bit::rotr(static_cast<uint16_t>(0x1234), -4) == 0x2341);
    };

    VX_SECTION("rotr uint32_t");
    {
        VX_CHECK(vx::bit::rotr(static_cast<uint32_t>(0xAAAAAAAA), 5) == 0x55555555u);
        VX_CHECK(vx::bit::rotr(static_cast<uint32_t>(0x00000001), 1) == 0x80000000u);
        VX_CHECK(vx::bit::rotr(static_cast<uint32_t>(0x00000001), 31) == 0x00000002u);
        VX_CHECK(vx::bit::rotr(static_cast<uint32_t>(0x12345678), 4) == 0x81234567u);
        VX_CHECK(vx::bit::rotr(static_cast<uint32_t>(0x12345678), 8) == 0x78123456u);
        VX_CHECK(vx::bit::rotr(static_cast<uint32_t>(0xFFFFFFFF), 16) == 0xFFFFFFFFu);
        VX_CHECK(vx::bit::rotr(static_cast<uint32_t>(0x12345678), 0) == 0x12345678u);
        VX_CHECK(vx::bit::rotr(static_cast<uint32_t>(0x12345678), 32) == 0x12345678u);
        VX_CHECK(vx::bit::rotr(static_cast<uint32_t>(0x12345678), -4) == 0x23456781u);
    };

    VX_SECTION("rotr uint64_t");
    {
        VX_CHECK(vx::bit::rotr(static_cast<uint64_t>(0xAAAAAAAAAAAAAAAAull), 5) == 0x5555555555555555ull);
        VX_CHECK(vx::bit::rotr(static_cast<uint64_t>(0x0000000000000001ull), 1) == 0x8000000000000000ull);
        VX_CHECK(vx::bit::rotr(static_cast<uint64_t>(0x0000000000000001ull), 63) == 0x0000000000000002ull);
        VX_CHECK(vx::bit::rotr(static_cast<uint64_t>(0x0123456789ABCDEFull), 4) == 0xF0123456789ABCDEull);
        VX_CHECK(vx::bit::rotr(static_cast<uint64_t>(0x0123456789ABCDEFull), 8) == 0xEF0123456789ABCDull);
        VX_CHECK(vx::bit::rotr(static_cast<uint64_t>(0xFFFFFFFFFFFFFFFFull), 32) == 0xFFFFFFFFFFFFFFFFull);
        VX_CHECK(vx::bit::rotr(static_cast<uint64_t>(0x0123456789ABCDEFull), 0) == 0x0123456789ABCDEFull);
        VX_CHECK(vx::bit::rotr(static_cast<uint64_t>(0x0123456789ABCDEFull), 64) == 0x0123456789ABCDEFull);
        VX_CHECK(vx::bit::rotr(static_cast<uint64_t>(0x0123456789ABCDEFull), -4) == 0x123456789ABCDEF0ull);
    };
}

//=============================================================================
// has_single_bit_nz
//=============================================================================

VX_TEST_CASE(has_single_bit_nz)
{
    VX_SECTION("has_single_bit_nz uint8_t");
    {
        VX_CHECK(vx::bit::has_single_bit_nz(static_cast<uint8_t>(0x01)));
        VX_CHECK(vx::bit::has_single_bit_nz(static_cast<uint8_t>(0x80)));
        VX_CHECK(!vx::bit::has_single_bit_nz(static_cast<uint8_t>(0x03)));
        VX_CHECK(!vx::bit::has_single_bit_nz(static_cast<uint8_t>(0xFF)));
    };

    VX_SECTION("has_single_bit_nz uint16_t");
    {
        VX_CHECK(vx::bit::has_single_bit_nz(static_cast<uint16_t>(0x0001)));
        VX_CHECK(vx::bit::has_single_bit_nz(static_cast<uint16_t>(0x8000)));
        VX_CHECK(!vx::bit::has_single_bit_nz(static_cast<uint16_t>(0x0300)));
        VX_CHECK(!vx::bit::has_single_bit_nz(static_cast<uint16_t>(0xFFFF)));
    };

    VX_SECTION("has_single_bit_nz uint32_t");
    {
        VX_CHECK(vx::bit::has_single_bit_nz(static_cast<uint32_t>(0x00000001)));
        VX_CHECK(vx::bit::has_single_bit_nz(static_cast<uint32_t>(0x80000000)));
        VX_CHECK(!vx::bit::has_single_bit_nz(static_cast<uint32_t>(0x00030000)));
        VX_CHECK(!vx::bit::has_single_bit_nz(static_cast<uint32_t>(0xFFFFFFFF)));
    };

    VX_SECTION("has_single_bit_nz uint64_t");
    {
        VX_CHECK(vx::bit::has_single_bit_nz(static_cast<uint64_t>(0x0000000000000001ull)));
        VX_CHECK(vx::bit::has_single_bit_nz(static_cast<uint64_t>(0x8000000000000000ull)));
        VX_CHECK(!vx::bit::has_single_bit_nz(static_cast<uint64_t>(0x0000000300000000ull)));
        VX_CHECK(!vx::bit::has_single_bit_nz(static_cast<uint64_t>(0xFFFFFFFFFFFFFFFFull)));
    };
}

//=============================================================================
// countl_zero_nz
//=============================================================================

VX_TEST_CASE(countl_zero_nz)
{
    VX_SECTION("countl_zero_nz uint8_t");
    {
        VX_CHECK(vx::bit::countl_zero_nz(static_cast<uint8_t>(0x01)) == 7);
        VX_CHECK(vx::bit::countl_zero_nz(static_cast<uint8_t>(0x10)) == 3);
        VX_CHECK(vx::bit::countl_zero_nz(static_cast<uint8_t>(0x80)) == 0);
        VX_CHECK(vx::bit::countl_zero_nz(static_cast<uint8_t>(0xFF)) == 0);
    };

    VX_SECTION("countl_zero_nz uint16_t");
    {
        VX_CHECK(vx::bit::countl_zero_nz(static_cast<uint16_t>(0x0001)) == 15);
        VX_CHECK(vx::bit::countl_zero_nz(static_cast<uint16_t>(0x0100)) == 7);
        VX_CHECK(vx::bit::countl_zero_nz(static_cast<uint16_t>(0x8000)) == 0);
        VX_CHECK(vx::bit::countl_zero_nz(static_cast<uint16_t>(0xFFFF)) == 0);
    };

    VX_SECTION("countl_zero_nz uint32_t");
    {
        VX_CHECK(vx::bit::countl_zero_nz(static_cast<uint32_t>(0x00000001)) == 31);
        VX_CHECK(vx::bit::countl_zero_nz(static_cast<uint32_t>(0x00010000)) == 15);
        VX_CHECK(vx::bit::countl_zero_nz(static_cast<uint32_t>(0x80000000)) == 0);
        VX_CHECK(vx::bit::countl_zero_nz(static_cast<uint32_t>(0xFFFFFFFF)) == 0);
    };

    VX_SECTION("countl_zero_nz uint64_t");
    {
        VX_CHECK(vx::bit::countl_zero_nz(static_cast<uint64_t>(0x0000000000000001ull)) == 63);
        VX_CHECK(vx::bit::countl_zero_nz(static_cast<uint64_t>(0x0000000100000000ull)) == 31);
        VX_CHECK(vx::bit::countl_zero_nz(static_cast<uint64_t>(0x8000000000000000ull)) == 0);
        VX_CHECK(vx::bit::countl_zero_nz(static_cast<uint64_t>(0xFFFFFFFFFFFFFFFFull)) == 0);
    };
}

//=============================================================================
// countr_zero_nz
//=============================================================================

VX_TEST_CASE(countr_zero_nz)
{
    VX_SECTION("countr_zero_nz uint8_t");
    {
        VX_CHECK(vx::bit::countr_zero_nz(static_cast<uint8_t>(0x01)) == 0);
        VX_CHECK(vx::bit::countr_zero_nz(static_cast<uint8_t>(0x10)) == 4);
        VX_CHECK(vx::bit::countr_zero_nz(static_cast<uint8_t>(0x80)) == 7);
        VX_CHECK(vx::bit::countr_zero_nz(static_cast<uint8_t>(0xFF)) == 0);
    };

    VX_SECTION("countr_zero_nz uint16_t");
    {
        VX_CHECK(vx::bit::countr_zero_nz(static_cast<uint16_t>(0x0001)) == 0);
        VX_CHECK(vx::bit::countr_zero_nz(static_cast<uint16_t>(0x0100)) == 8);
        VX_CHECK(vx::bit::countr_zero_nz(static_cast<uint16_t>(0x8000)) == 15);
        VX_CHECK(vx::bit::countr_zero_nz(static_cast<uint16_t>(0xFFFF)) == 0);
    };

    VX_SECTION("countr_zero_nz uint32_t");
    {
        VX_CHECK(vx::bit::countr_zero_nz(static_cast<uint32_t>(0x00000001)) == 0);
        VX_CHECK(vx::bit::countr_zero_nz(static_cast<uint32_t>(0x00010000)) == 16);
        VX_CHECK(vx::bit::countr_zero_nz(static_cast<uint32_t>(0x80000000)) == 31);
        VX_CHECK(vx::bit::countr_zero_nz(static_cast<uint32_t>(0xFFFFFFFF)) == 0);
    };

    VX_SECTION("countr_zero_nz uint64_t");
    {
        VX_CHECK(vx::bit::countr_zero_nz(static_cast<uint64_t>(0x0000000000000001ull)) == 0);
        VX_CHECK(vx::bit::countr_zero_nz(static_cast<uint64_t>(0x0000000100000000ull)) == 32);
        VX_CHECK(vx::bit::countr_zero_nz(static_cast<uint64_t>(0x8000000000000000ull)) == 63);
        VX_CHECK(vx::bit::countr_zero_nz(static_cast<uint64_t>(0xFFFFFFFFFFFFFFFFull)) == 0);
    };
}


//=============================================================================
// countl_one_nmax
//=============================================================================

VX_TEST_CASE(countl_one_nmax)
{
    VX_SECTION("countl_one_nmax uint8_t");
    {
        VX_CHECK(vx::bit::countl_one_nmax(static_cast<uint8_t>(0x01)) == 0);
        VX_CHECK(vx::bit::countl_one_nmax(static_cast<uint8_t>(0x80)) == 1);
        VX_CHECK(vx::bit::countl_one_nmax(static_cast<uint8_t>(0xF0)) == 4);
        VX_CHECK(vx::bit::countl_one_nmax(static_cast<uint8_t>(0xFE)) == 7);
    };

    VX_SECTION("countl_one_nmax uint16_t");
    {
        VX_CHECK(vx::bit::countl_one_nmax(static_cast<uint16_t>(0x0001)) == 0);
        VX_CHECK(vx::bit::countl_one_nmax(static_cast<uint16_t>(0x8000)) == 1);
        VX_CHECK(vx::bit::countl_one_nmax(static_cast<uint16_t>(0xFF00)) == 8);
        VX_CHECK(vx::bit::countl_one_nmax(static_cast<uint16_t>(0xFFFE)) == 15);
    };

    VX_SECTION("countl_one_nmax uint32_t");
    {
        VX_CHECK(vx::bit::countl_one_nmax(static_cast<uint32_t>(0x00000001)) == 0);
        VX_CHECK(vx::bit::countl_one_nmax(static_cast<uint32_t>(0x80000000)) == 1);
        VX_CHECK(vx::bit::countl_one_nmax(static_cast<uint32_t>(0xFFFF0000)) == 16);
        VX_CHECK(vx::bit::countl_one_nmax(static_cast<uint32_t>(0xFFFFFFFE)) == 31);
    };

    VX_SECTION("countl_one_nmax uint64_t");
    {
        VX_CHECK(vx::bit::countl_one_nmax(static_cast<uint64_t>(0x0000000000000001ull)) == 0);
        VX_CHECK(vx::bit::countl_one_nmax(static_cast<uint64_t>(0x8000000000000000ull)) == 1);
        VX_CHECK(vx::bit::countl_one_nmax(static_cast<uint64_t>(0xFFFFFFFF00000000ull)) == 32);
        VX_CHECK(vx::bit::countl_one_nmax(static_cast<uint64_t>(0xFFFFFFFFFFFFFFFEull)) == 63);
    };
}

//=============================================================================
// countr_one_nmax
//=============================================================================

VX_TEST_CASE(countr_one_nmax)
{
    VX_SECTION("countr_one_nmax uint8_t");
    {
        VX_CHECK(vx::bit::countr_one_nmax(static_cast<uint8_t>(0x01)) == 1);
        VX_CHECK(vx::bit::countr_one_nmax(static_cast<uint8_t>(0x80)) == 0);
        VX_CHECK(vx::bit::countr_one_nmax(static_cast<uint8_t>(0x0F)) == 4);
        VX_CHECK(vx::bit::countr_one_nmax(static_cast<uint8_t>(0x7F)) == 7);
    };

    VX_SECTION("countr_one_nmax uint16_t");
    {
        VX_CHECK(vx::bit::countr_one_nmax(static_cast<uint16_t>(0x0001)) == 1);
        VX_CHECK(vx::bit::countr_one_nmax(static_cast<uint16_t>(0x8000)) == 0);
        VX_CHECK(vx::bit::countr_one_nmax(static_cast<uint16_t>(0x00FF)) == 8);
        VX_CHECK(vx::bit::countr_one_nmax(static_cast<uint16_t>(0x7FFF)) == 15);
    };

    VX_SECTION("countr_one_nmax uint32_t");
    {
        VX_CHECK(vx::bit::countr_one_nmax(static_cast<uint32_t>(0x00000001)) == 1);
        VX_CHECK(vx::bit::countr_one_nmax(static_cast<uint32_t>(0x80000000)) == 0);
        VX_CHECK(vx::bit::countr_one_nmax(static_cast<uint32_t>(0x0000FFFF)) == 16);
        VX_CHECK(vx::bit::countr_one_nmax(static_cast<uint32_t>(0x7FFFFFFF)) == 31);
    };

    VX_SECTION("countr_one_nmax uint64_t");
    {
        VX_CHECK(vx::bit::countr_one_nmax(static_cast<uint64_t>(0x0000000000000001ull)) == 1);
        VX_CHECK(vx::bit::countr_one_nmax(static_cast<uint64_t>(0x8000000000000000ull)) == 0);
        VX_CHECK(vx::bit::countr_one_nmax(static_cast<uint64_t>(0x00000000FFFFFFFFull)) == 32);
        VX_CHECK(vx::bit::countr_one_nmax(static_cast<uint64_t>(0x7FFFFFFFFFFFFFFFull)) == 63);
    };
}

//=============================================================================
// log2_floor_nz
//=============================================================================

VX_TEST_CASE(log2_floor_nz)
{
    VX_SECTION("log2_floor_nz uint8_t");
    {
        VX_CHECK(vx::bit::log2_floor_nz(static_cast<uint8_t>(0x01)) == 0);
        VX_CHECK(vx::bit::log2_floor_nz(static_cast<uint8_t>(0x0F)) == 3);
        VX_CHECK(vx::bit::log2_floor_nz(static_cast<uint8_t>(0x10)) == 4);
        VX_CHECK(vx::bit::log2_floor_nz(static_cast<uint8_t>(0xFF)) == 7);
    };

    VX_SECTION("log2_floor_nz uint16_t");
    {
        VX_CHECK(vx::bit::log2_floor_nz(static_cast<uint16_t>(0x0001)) == 0);
        VX_CHECK(vx::bit::log2_floor_nz(static_cast<uint16_t>(0x00FF)) == 7);
        VX_CHECK(vx::bit::log2_floor_nz(static_cast<uint16_t>(0x0100)) == 8);
        VX_CHECK(vx::bit::log2_floor_nz(static_cast<uint16_t>(0xFFFF)) == 15);
    };

    VX_SECTION("log2_floor_nz uint32_t");
    {
        VX_CHECK(vx::bit::log2_floor_nz(static_cast<uint32_t>(1)) == 0);
        VX_CHECK(vx::bit::log2_floor_nz(static_cast<uint32_t>(1000)) == 9);
        VX_CHECK(vx::bit::log2_floor_nz(static_cast<uint32_t>(1024)) == 10);
        VX_CHECK(vx::bit::log2_floor_nz(static_cast<uint32_t>(0xFFFFFFFF)) == 31);
    };

    VX_SECTION("log2_floor_nz uint64_t");
    {
        VX_CHECK(vx::bit::log2_floor_nz(static_cast<uint64_t>(1)) == 0);
        VX_CHECK(vx::bit::log2_floor_nz(static_cast<uint64_t>(0x00000000FFFFFFFFull)) == 31);
        VX_CHECK(vx::bit::log2_floor_nz(static_cast<uint64_t>(0x0000000100000000ull)) == 32);
        VX_CHECK(vx::bit::log2_floor_nz(static_cast<uint64_t>(0xFFFFFFFFFFFFFFFFull)) == 63);
    };
}

//=============================================================================
// bit_floor_nz
//=============================================================================

VX_TEST_CASE(bit_floor_nz)
{
    VX_SECTION("bit_floor_nz uint8_t");
    {
        VX_CHECK(vx::bit::bit_floor_nz(static_cast<uint8_t>(0x01)) == 0x01);
        VX_CHECK(vx::bit::bit_floor_nz(static_cast<uint8_t>(0x11)) == 0x10);
        VX_CHECK(vx::bit::bit_floor_nz(static_cast<uint8_t>(0x7F)) == 0x40);
        VX_CHECK(vx::bit::bit_floor_nz(static_cast<uint8_t>(0xFF)) == 0x80);
    };

    VX_SECTION("bit_floor_nz uint16_t");
    {
        VX_CHECK(vx::bit::bit_floor_nz(static_cast<uint16_t>(0x0001)) == 0x0001);
        VX_CHECK(vx::bit::bit_floor_nz(static_cast<uint16_t>(0x0123)) == 0x0100);
        VX_CHECK(vx::bit::bit_floor_nz(static_cast<uint16_t>(0x8000)) == 0x8000);
        VX_CHECK(vx::bit::bit_floor_nz(static_cast<uint16_t>(0xFFFF)) == 0x8000);
    };

    VX_SECTION("bit_floor_nz uint32_t");
    {
        VX_CHECK(vx::bit::bit_floor_nz(static_cast<uint32_t>(0x00000001)) == 0x00000001u);
        VX_CHECK(vx::bit::bit_floor_nz(static_cast<uint32_t>(0x12345678)) == 0x10000000u);
        VX_CHECK(vx::bit::bit_floor_nz(static_cast<uint32_t>(0x80000000)) == 0x80000000u);
        VX_CHECK(vx::bit::bit_floor_nz(static_cast<uint32_t>(0xFFFFFFFF)) == 0x80000000u);
    };

    VX_SECTION("bit_floor_nz uint64_t");
    {
        VX_CHECK(vx::bit::bit_floor_nz(static_cast<uint64_t>(0x0000000000000001ull)) == 0x0000000000000001ull);
        VX_CHECK(vx::bit::bit_floor_nz(static_cast<uint64_t>(0x0123456789ABCDEFull)) == 0x0100000000000000ull);
        VX_CHECK(vx::bit::bit_floor_nz(static_cast<uint64_t>(0x8000000000000000ull)) == 0x8000000000000000ull);
        VX_CHECK(vx::bit::bit_floor_nz(static_cast<uint64_t>(0xFFFFFFFFFFFFFFFFull)) == 0x8000000000000000ull);
    };
}

//=============================================================================
// bit_ceil_nz (inputs above the top bit are not tested)
//=============================================================================

VX_TEST_CASE(bit_ceil_nz)
{
    VX_SECTION("bit_ceil_nz uint8_t");
    {
        VX_CHECK(vx::bit::bit_ceil_nz(static_cast<uint8_t>(0x01)) == 0x01);
        VX_CHECK(vx::bit::bit_ceil_nz(static_cast<uint8_t>(0x03)) == 0x04);
        VX_CHECK(vx::bit::bit_ceil_nz(static_cast<uint8_t>(0x11)) == 0x20);
        VX_CHECK(vx::bit::bit_ceil_nz(static_cast<uint8_t>(0x80)) == 0x80);
    };

    VX_SECTION("bit_ceil_nz uint16_t");
    {
        VX_CHECK(vx::bit::bit_ceil_nz(static_cast<uint16_t>(0x0001)) == 0x0001);
        VX_CHECK(vx::bit::bit_ceil_nz(static_cast<uint16_t>(0x0100)) == 0x0100);
        VX_CHECK(vx::bit::bit_ceil_nz(static_cast<uint16_t>(0x0101)) == 0x0200);
        VX_CHECK(vx::bit::bit_ceil_nz(static_cast<uint16_t>(0x8000)) == 0x8000);
    };

    VX_SECTION("bit_ceil_nz uint32_t");
    {
        VX_CHECK(vx::bit::bit_ceil_nz(static_cast<uint32_t>(0x00000001)) == 0x00000001u);
        VX_CHECK(vx::bit::bit_ceil_nz(static_cast<uint32_t>(0x00010000)) == 0x00010000u);
        VX_CHECK(vx::bit::bit_ceil_nz(static_cast<uint32_t>(0x00010001)) == 0x00020000u);
        VX_CHECK(vx::bit::bit_ceil_nz(static_cast<uint32_t>(0x80000000)) == 0x80000000u);
    };

    VX_SECTION("bit_ceil_nz uint64_t");
    {
        VX_CHECK(vx::bit::bit_ceil_nz(static_cast<uint64_t>(0x0000000000000001ull)) == 0x0000000000000001ull);
        VX_CHECK(vx::bit::bit_ceil_nz(static_cast<uint64_t>(0x0000000100000000ull)) == 0x0000000100000000ull);
        VX_CHECK(vx::bit::bit_ceil_nz(static_cast<uint64_t>(0x0000000100000001ull)) == 0x0000000200000000ull);
        VX_CHECK(vx::bit::bit_ceil_nz(static_cast<uint64_t>(0x8000000000000000ull)) == 0x8000000000000000ull);
    };
}

//=============================================================================
// is_aligned
//=============================================================================

VX_TEST_CASE(is_aligned)
{
    VX_SECTION("is_aligned uint8_t");
    {
        VX_CHECK(vx::bit::is_aligned(static_cast<uint8_t>(16), static_cast<uint8_t>(4)));
        VX_CHECK(!vx::bit::is_aligned(static_cast<uint8_t>(17), static_cast<uint8_t>(4)));
        VX_CHECK(vx::bit::is_aligned(static_cast<uint8_t>(0), static_cast<uint8_t>(7)));
        VX_CHECK(vx::bit::is_aligned(static_cast<uint8_t>(21), static_cast<uint8_t>(7)));
        VX_CHECK(!vx::bit::is_aligned(static_cast<uint8_t>(22), static_cast<uint8_t>(7)));
        VX_CHECK(vx::bit::is_aligned(static_cast<uint8_t>(0xFF), static_cast<uint8_t>(0xFF)));
        VX_CHECK(!vx::bit::is_aligned(static_cast<uint8_t>(0xFF), static_cast<uint8_t>(0x80)));
    };

    VX_SECTION("is_aligned uint16_t");
    {
        VX_CHECK(vx::bit::is_aligned(static_cast<uint16_t>(1000), static_cast<uint16_t>(8)));
        VX_CHECK(!vx::bit::is_aligned(static_cast<uint16_t>(1000), static_cast<uint16_t>(16)));
        VX_CHECK(vx::bit::is_aligned(static_cast<uint16_t>(0), static_cast<uint16_t>(1000)));
        VX_CHECK(vx::bit::is_aligned(static_cast<uint16_t>(0xFFFF), static_cast<uint16_t>(5)));
        VX_CHECK(!vx::bit::is_aligned(static_cast<uint16_t>(0xFFFF), static_cast<uint16_t>(2)));
    };

    VX_SECTION("is_aligned uint32_t");
    {
        VX_CHECK(vx::bit::is_aligned(static_cast<uint32_t>(96), static_cast<uint32_t>(12)));
        VX_CHECK(!vx::bit::is_aligned(static_cast<uint32_t>(97), static_cast<uint32_t>(12)));
        VX_CHECK(vx::bit::is_aligned(static_cast<uint32_t>(0x100), static_cast<uint32_t>(0x100)));
        VX_CHECK(!vx::bit::is_aligned(static_cast<uint32_t>(0x101), static_cast<uint32_t>(0x100)));
        VX_CHECK(vx::bit::is_aligned(static_cast<uint32_t>(0xFFFFFFFF), static_cast<uint32_t>(3)));
    };

    VX_SECTION("is_aligned uint64_t");
    {
        VX_CHECK(vx::bit::is_aligned(static_cast<uint64_t>(0x100000000ull), static_cast<uint64_t>(0x100000000ull)));
        VX_CHECK(!vx::bit::is_aligned(static_cast<uint64_t>(0x100000001ull), static_cast<uint64_t>(2)));
        VX_CHECK(vx::bit::is_aligned(static_cast<uint64_t>(0), static_cast<uint64_t>(12345)));
        VX_CHECK(vx::bit::is_aligned(static_cast<uint64_t>(0xFFFFFFFFFFFFFFFFull), static_cast<uint64_t>(5)));
        VX_CHECK(!vx::bit::is_aligned(static_cast<uint64_t>(0xFFFFFFFFFFFFFFFFull), static_cast<uint64_t>(2)));
    };
}

//=============================================================================
// is_aligned_pow2
//=============================================================================

VX_TEST_CASE(is_aligned_pow2)
{
    VX_SECTION("is_aligned_pow2 uint8_t");
    {
        VX_CHECK(vx::bit::is_aligned_pow2(static_cast<uint8_t>(0x40), static_cast<uint8_t>(0x20)));
        VX_CHECK(!vx::bit::is_aligned_pow2(static_cast<uint8_t>(0x41), static_cast<uint8_t>(0x20)));
        VX_CHECK(vx::bit::is_aligned_pow2(static_cast<uint8_t>(0xFF), static_cast<uint8_t>(1)));
        VX_CHECK(vx::bit::is_aligned_pow2(static_cast<uint8_t>(0x80), static_cast<uint8_t>(0x80)));
        VX_CHECK(!vx::bit::is_aligned_pow2(static_cast<uint8_t>(0x7F), static_cast<uint8_t>(0x80)));
        VX_CHECK(vx::bit::is_aligned_pow2(static_cast<uint8_t>(0), static_cast<uint8_t>(0x80)));
    };

    VX_SECTION("is_aligned_pow2 uint16_t");
    {
        VX_CHECK(vx::bit::is_aligned_pow2(static_cast<uint16_t>(0x1000), static_cast<uint16_t>(0x100)));
        VX_CHECK(!vx::bit::is_aligned_pow2(static_cast<uint16_t>(0x1001), static_cast<uint16_t>(0x100)));
        VX_CHECK(vx::bit::is_aligned_pow2(static_cast<uint16_t>(0xFFFF), static_cast<uint16_t>(1)));
        VX_CHECK(!vx::bit::is_aligned_pow2(static_cast<uint16_t>(0xFFFF), static_cast<uint16_t>(0x8000)));
        VX_CHECK(vx::bit::is_aligned_pow2(static_cast<uint16_t>(0x8000), static_cast<uint16_t>(0x8000)));
    };

    VX_SECTION("is_aligned_pow2 uint32_t");
    {
        VX_CHECK(vx::bit::is_aligned_pow2(static_cast<uint32_t>(0x12345678), static_cast<uint32_t>(8)));
        VX_CHECK(!vx::bit::is_aligned_pow2(static_cast<uint32_t>(0x12345678), static_cast<uint32_t>(16)));
        VX_CHECK(vx::bit::is_aligned_pow2(static_cast<uint32_t>(0xFFFFFFFF), static_cast<uint32_t>(1)));
        VX_CHECK(vx::bit::is_aligned_pow2(static_cast<uint32_t>(0x80000000), static_cast<uint32_t>(0x80000000)));
        VX_CHECK(!vx::bit::is_aligned_pow2(static_cast<uint32_t>(0x7FFFFFFF), static_cast<uint32_t>(0x80000000)));
    };

    VX_SECTION("is_aligned_pow2 uint64_t");
    {
        VX_CHECK(vx::bit::is_aligned_pow2(static_cast<uint64_t>(0x123456789ABCDEF0ull), static_cast<uint64_t>(16)));
        VX_CHECK(!vx::bit::is_aligned_pow2(static_cast<uint64_t>(0x123456789ABCDEF0ull), static_cast<uint64_t>(32)));
        VX_CHECK(vx::bit::is_aligned_pow2(static_cast<uint64_t>(0xFFFFFFFFFFFFFFFFull), static_cast<uint64_t>(1)));
        VX_CHECK(vx::bit::is_aligned_pow2(static_cast<uint64_t>(0x8000000000000000ull), static_cast<uint64_t>(0x8000000000000000ull)));
        VX_CHECK(!vx::bit::is_aligned_pow2(static_cast<uint64_t>(0x7FFFFFFFFFFFFFFFull), static_cast<uint64_t>(0x8000000000000000ull)));
    };
}

//=============================================================================
// align_down_pow2
//=============================================================================

VX_TEST_CASE(align_down_pow2)
{
    VX_SECTION("align_down_pow2 uint8_t");
    {
        VX_CHECK(vx::bit::align_down_pow2(static_cast<uint8_t>(0xFF), static_cast<uint8_t>(0x10)) == 0xF0);
        VX_CHECK(vx::bit::align_down_pow2(static_cast<uint8_t>(0x05), static_cast<uint8_t>(1)) == 0x05);
        VX_CHECK(vx::bit::align_down_pow2(static_cast<uint8_t>(0x7F), static_cast<uint8_t>(0x80)) == 0x00);
        VX_CHECK(vx::bit::align_down_pow2(static_cast<uint8_t>(0x80), static_cast<uint8_t>(0x80)) == 0x80);
        VX_CHECK(vx::bit::align_down_pow2(static_cast<uint8_t>(0x00), static_cast<uint8_t>(0x10)) == 0x00);
    };

    VX_SECTION("align_down_pow2 uint16_t");
    {
        VX_CHECK(vx::bit::align_down_pow2(static_cast<uint16_t>(0x1234), static_cast<uint16_t>(0x100)) == 0x1200);
        VX_CHECK(vx::bit::align_down_pow2(static_cast<uint16_t>(0x1234), static_cast<uint16_t>(1)) == 0x1234);
        VX_CHECK(vx::bit::align_down_pow2(static_cast<uint16_t>(0xFFFF), static_cast<uint16_t>(0x8000)) == 0x8000);
        VX_CHECK(vx::bit::align_down_pow2(static_cast<uint16_t>(0x7FFF), static_cast<uint16_t>(0x8000)) == 0x0000);
    };

    VX_SECTION("align_down_pow2 uint32_t");
    {
        VX_CHECK(vx::bit::align_down_pow2(static_cast<uint32_t>(0x12345678), static_cast<uint32_t>(0x1000)) == 0x12345000u);
        VX_CHECK(vx::bit::align_down_pow2(static_cast<uint32_t>(0x12345678), static_cast<uint32_t>(1)) == 0x12345678u);
        VX_CHECK(vx::bit::align_down_pow2(static_cast<uint32_t>(0xFFFFFFFF), static_cast<uint32_t>(0x80000000)) == 0x80000000u);
        VX_CHECK(vx::bit::align_down_pow2(static_cast<uint32_t>(100), static_cast<uint32_t>(16)) == 96u);
    };

    VX_SECTION("align_down_pow2 uint64_t");
    {
        VX_CHECK(vx::bit::align_down_pow2(static_cast<uint64_t>(0x123456789ABCDEF0ull), static_cast<uint64_t>(0x100000000ull)) == 0x1234567800000000ull);
        VX_CHECK(vx::bit::align_down_pow2(static_cast<uint64_t>(0x123456789ABCDEF0ull), static_cast<uint64_t>(1)) == 0x123456789ABCDEF0ull);
        VX_CHECK(vx::bit::align_down_pow2(static_cast<uint64_t>(0xFFFFFFFFFFFFFFFFull), static_cast<uint64_t>(0x8000000000000000ull)) == 0x8000000000000000ull);
        VX_CHECK(vx::bit::align_down_pow2(static_cast<uint64_t>(0x7FFFFFFFFFFFFFFFull), static_cast<uint64_t>(0x8000000000000000ull)) == 0x0000000000000000ull);
    };
}

//=============================================================================
// align_up_pow2 (inputs that would overflow are not tested)
//=============================================================================

VX_TEST_CASE(align_up_pow2)
{
    VX_SECTION("align_up_pow2 uint8_t");
    {
        VX_CHECK(vx::bit::align_up_pow2(static_cast<uint8_t>(0), static_cast<uint8_t>(16)) == 0);
        VX_CHECK(vx::bit::align_up_pow2(static_cast<uint8_t>(1), static_cast<uint8_t>(16)) == 16);
        VX_CHECK(vx::bit::align_up_pow2(static_cast<uint8_t>(16), static_cast<uint8_t>(16)) == 16);
        VX_CHECK(vx::bit::align_up_pow2(static_cast<uint8_t>(17), static_cast<uint8_t>(16)) == 32);
        VX_CHECK(vx::bit::align_up_pow2(static_cast<uint8_t>(0x7F), static_cast<uint8_t>(0x80)) == 0x80);
        VX_CHECK(vx::bit::align_up_pow2(static_cast<uint8_t>(0x80), static_cast<uint8_t>(0x80)) == 0x80);
        VX_CHECK(vx::bit::align_up_pow2(static_cast<uint8_t>(0xFF), static_cast<uint8_t>(1)) == 0xFF);
    };

    VX_SECTION("align_up_pow2 uint16_t");
    {
        VX_CHECK(vx::bit::align_up_pow2(static_cast<uint16_t>(0x0000), static_cast<uint16_t>(0x100)) == 0x0000);
        VX_CHECK(vx::bit::align_up_pow2(static_cast<uint16_t>(0x1200), static_cast<uint16_t>(0x100)) == 0x1200);
        VX_CHECK(vx::bit::align_up_pow2(static_cast<uint16_t>(0x1201), static_cast<uint16_t>(0x100)) == 0x1300);
        VX_CHECK(vx::bit::align_up_pow2(static_cast<uint16_t>(0x4001), static_cast<uint16_t>(0x8000)) == 0x8000);
        VX_CHECK(vx::bit::align_up_pow2(static_cast<uint16_t>(0xFFFF), static_cast<uint16_t>(1)) == 0xFFFF);
    };

    VX_SECTION("align_up_pow2 uint32_t");
    {
        VX_CHECK(vx::bit::align_up_pow2(static_cast<uint32_t>(0), static_cast<uint32_t>(64)) == 0u);
        VX_CHECK(vx::bit::align_up_pow2(static_cast<uint32_t>(96), static_cast<uint32_t>(16)) == 96u);
        VX_CHECK(vx::bit::align_up_pow2(static_cast<uint32_t>(100), static_cast<uint32_t>(16)) == 112u);
        VX_CHECK(vx::bit::align_up_pow2(static_cast<uint32_t>(0x12345001), static_cast<uint32_t>(0x1000)) == 0x12346000u);
        VX_CHECK(vx::bit::align_up_pow2(static_cast<uint32_t>(0x40000001), static_cast<uint32_t>(0x80000000)) == 0x80000000u);
    };

    VX_SECTION("align_up_pow2 uint64_t");
    {
        VX_CHECK(vx::bit::align_up_pow2(static_cast<uint64_t>(0), static_cast<uint64_t>(64)) == 0ull);
        VX_CHECK(vx::bit::align_up_pow2(static_cast<uint64_t>(0x100000000ull), static_cast<uint64_t>(0x100000000ull)) == 0x100000000ull);
        VX_CHECK(vx::bit::align_up_pow2(static_cast<uint64_t>(0x100000001ull), static_cast<uint64_t>(0x100000000ull)) == 0x200000000ull);
        VX_CHECK(vx::bit::align_up_pow2(static_cast<uint64_t>(0x4000000000000001ull), static_cast<uint64_t>(0x8000000000000000ull)) == 0x8000000000000000ull);
        VX_CHECK(vx::bit::align_up_pow2(static_cast<uint64_t>(0xFFFFFFFFFFFFFFFFull), static_cast<uint64_t>(1)) == 0xFFFFFFFFFFFFFFFFull);
    };
}

//=============================================================================
// Backend: every function, against a bit by bit reference and the generic layer
//=============================================================================

// The generic functions call each other through Derived. If the base of bit_ops is
// not built on bit_ops itself, they never reach the backend: the results stay
// correct, so only the speed (see profile_bit.cpp) or this check can tell.
static_assert(std::is_base_of<vx::bit::detail::bit_ops_generic<vx::bit::detail::bit_ops>, vx::bit::detail::bit_ops>::value,
    "the generic layer of bit_ops must dispatch to bit_ops");

namespace {

template <typename T>
struct reference
{
    static constexpr int bits = static_cast<int>(sizeof(T) * 8);

    static bool test(T x, int i)
    {
        return ((x >> i) & 1u) != 0;
    }

    static T bit(int i)
    {
        return static_cast<T>(static_cast<T>(1) << i);
    }

    static int popcount(T x)
    {
        int n = 0;
        for (int i = 0; i < bits; ++i)
        {
            n += test(x, i);
        }
        return n;
    }

    static int countr_zero(T x)
    {
        int n = 0;
        while (n < bits && !test(x, n))
        {
            ++n;
        }
        return n;
    }

    static int countl_zero(T x)
    {
        int n = 0;
        while (n < bits && !test(x, bits - 1 - n))
        {
            ++n;
        }
        return n;
    }

    static T bit_reverse(T x)
    {
        T r = 0;
        for (int i = 0; i < bits; ++i)
        {
            r = static_cast<T>(r | (test(x, i) ? bit(bits - 1 - i) : static_cast<T>(0)));
        }
        return r;
    }

    static T byteswap(T x)
    {
        T r = 0;
        for (int i = 0; i < bits; ++i)
        {
            r = static_cast<T>(r | (test(x, i) ? bit(bits - 8 - (i / 8) * 8 + i % 8) : static_cast<T>(0)));
        }
        return r;
    }

    static T rotl(T x, int s)
    {
        T r = 0;
        for (int i = 0; i < bits; ++i)
        {
            r = static_cast<T>(r | (test(x, i) ? bit((i + s) & (bits - 1)) : static_cast<T>(0)));
        }
        return r;
    }

    // smallest k with 2^k >= x, and 0 for 0
    static int log2_ceil(T x)
    {
        int k = 0;
        while (k < bits && bit(k) < x)
        {
            ++k;
        }
        return k;
    }
};

// returns true if every function is right for x
template <typename T>
bool check_backend(T x)
{
    using ref = reference<T>;
    constexpr int bits = ref::bits;

    const T inv = static_cast<T>(~x);
    const int lz = ref::countl_zero(x);
    const int rz = ref::countr_zero(x);
    const int ceil = ref::log2_ceil(x);

    bool ok = true;

    ok = ok && vx::bit::byteswap(x) == ref::byteswap(x);
    ok = ok && vx::bit::bit_reverse(x) == ref::bit_reverse(x);
    ok = ok && vx::bit::popcount(x) == ref::popcount(x);
    ok = ok && vx::bit::parity(x) == (ref::popcount(x) % 2 != 0);
    ok = ok && vx::bit::has_single_bit(x) == (ref::popcount(x) == 1);
    ok = ok && vx::bit::countl_zero(x) == lz;
    ok = ok && vx::bit::countr_zero(x) == rz;
    ok = ok && vx::bit::countl_one(x) == ref::countl_zero(inv);
    ok = ok && vx::bit::countr_one(x) == ref::countr_zero(inv);
    ok = ok && vx::bit::bit_width(x) == bits - lz;
    ok = ok && vx::bit::log2_floor(x) == (x == 0 ? 0 : bits - 1 - lz);
    ok = ok && vx::bit::log2_ceil(x) == ceil;
    ok = ok && vx::bit::bit_floor(x) == (x == 0 ? static_cast<T>(0) : ref::bit(bits - 1 - lz));
    ok = ok && vx::bit::bit_ceil(x) == (ceil == bits ? static_cast<T>(0) : ref::bit(ceil));

    if (x != 0)
    {
        ok = ok && vx::bit::has_single_bit_nz(x) == (ref::popcount(x) == 1);
        ok = ok && vx::bit::countl_zero_nz(x) == lz;
        ok = ok && vx::bit::countr_zero_nz(x) == rz;
        ok = ok && vx::bit::log2_floor_nz(x) == bits - 1 - lz;
        ok = ok && vx::bit::bit_floor_nz(x) == ref::bit(bits - 1 - lz);
        ok = ok && vx::bit::bit_ceil_nz(x) == (ceil == bits ? static_cast<T>(0) : ref::bit(ceil));
    }

    if (inv != 0)
    {
        ok = ok && vx::bit::countl_one_nmax(x) == ref::countl_zero(inv);
        ok = ok && vx::bit::countr_one_nmax(x) == ref::countr_zero(inv);
    }

    return ok;
}

// counts below 0 and above the width are valid, and wrap
template <typename T>
bool check_rotates(T x)
{
    for (int s = -2 * reference<T>::bits; s <= 2 * reference<T>::bits; ++s)
    {
        if (vx::bit::rotl(x, s) != reference<T>::rotl(x, s) || vx::bit::rotr(x, s) != reference<T>::rotl(x, -s))
        {
            return false;
        }
    }
    return true;
}

template <typename T>
int count_exhaustive_failures()
{
    int failures = 0;
    for (uint32_t i = 0; i <= static_cast<T>(~static_cast<T>(0)); ++i)
    {
        failures += !check_backend(static_cast<T>(i));
        failures += i % 251 == 0 && !check_rotates(static_cast<T>(i));
    }
    return failures;
}

// the values around every power of two, then random ones of every magnitude
template <typename T>
int count_sampled_failures()
{
    constexpr int bits = reference<T>::bits;
    int failures = 0;

    const auto check = [&](T x)
    {
        failures += !check_backend(x);
        failures += !check_rotates(x);
    };

    for (int i = 0; i < bits; ++i)
    {
        const T p = reference<T>::bit(i);
        check(p);
        check(static_cast<T>(p - 1u));
        check(static_cast<T>(p + 1u));
        check(static_cast<T>(~p));
        check(static_cast<T>(0u - p));
    }

    uint64_t state = 0x9E3779B97F4A7C15ull;
    for (int i = 0; i < 20000; ++i)
    {
        state ^= state << 13;
        state ^= state >> 7;
        state ^= state << 17;

        check(static_cast<T>(static_cast<T>(state) >> (i % bits)));
        check(static_cast<T>(static_cast<T>(state) << (i % bits)));
    }

    return failures;
}

} // namespace

VX_TEST_CASE(backend)
{
    VX_SECTION("every uint8_t");
    {
        VX_CHECK(count_exhaustive_failures<uint8_t>() == 0);
    };

    VX_SECTION("every uint16_t");
    {
        VX_CHECK(count_exhaustive_failures<uint16_t>() == 0);
    };

    VX_SECTION("sampled uint32_t");
    {
        VX_CHECK(count_sampled_failures<uint32_t>() == 0);
    };

    VX_SECTION("sampled uint64_t");
    {
        VX_CHECK(count_sampled_failures<uint64_t>() == 0);
    };
}

//=============================================================================

int main()
{
    VX_RUN_TESTS();
    return 0;
}
