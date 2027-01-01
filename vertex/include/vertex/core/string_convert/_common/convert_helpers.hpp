#pragma once

#include "vertex/config/attributes.hpp"
#include "vertex/core/bit.hpp"
#include "vertex/core/types.hpp"

// Internals shared by to_string.hpp and from_string.hpp.

namespace vx {
namespace strconv {

enum class float_format : char
{
    general = 'g',
    fixed = 'f',
    scientific = 'e',
    hex = 'a',
};

namespace detail {

// `lower` is a lowercase letter
template <typename C>
constexpr C cased(char lower, bool uppercase) noexcept
{
    return static_cast<C>(uppercase ? lower - ('a' - 'A') : lower);
}

// digit for a value below 36. A table, so that it takes no branches.
template <typename C>
constexpr C digit_char(uint32_t d, bool uppercase) noexcept
{
    const char c = "0123456789abcdefghijklmnopqrstuvwxyz"[d];
    return static_cast<C>(c - static_cast<char>((uppercase && d >= 10) ? 'a' - 'A' : 0));
}

// bits needed for a non-zero value
constexpr int width_nz(uint64_t v) noexcept
{
    return 64 - bit::countl_zero_nz(v);
}

// IEEE 754 layout, as a value so one routine can serve float and double
struct float_layout
{
    int mantissa_bits; // stored bits
    int exponent_bits;

    constexpr int bias() const noexcept { return (1 << (exponent_bits - 1)) - 1; }
    constexpr uint64_t implicit_bit() const noexcept { return uint64_t{ 1 } << mantissa_bits; }
    constexpr uint64_t quiet_bit() const noexcept { return implicit_bit() >> 1; }
    constexpr uint64_t sign_bit() const noexcept { return uint64_t{ 1 } << (mantissa_bits + exponent_bits); }
    constexpr uint64_t infinity() const noexcept { return ((uint64_t{ 1 } << exponent_bits) - 1) << mantissa_bits; }
};

template <typename F>
struct float_layout_of;

template <>
struct float_layout_of<float>
{
    static constexpr float_layout value{ 23, 8 };
};

template <>
struct float_layout_of<double>
{
    static constexpr float_layout value{ 52, 11 };
};

//==============================================================================
// 128 bit multiply
//==============================================================================

// NOTE: only string conversion uses this. If something else needs a 64x64 -> 128
// multiply, move it into core and give every compiler its fast version. MSVC
// currently takes the portable path below; it has _umul128 (x64) and __umulh
// (x64, ARM64), which aren't usable in constant evaluation.

struct uint128_parts
{
    uint64_t hi;
    uint64_t lo;
};

constexpr uint128_parts multiply_128(uint64_t a, uint64_t b) noexcept
{
#if defined(__SIZEOF_INT128__)

    __extension__ using wide = unsigned __int128;
    const wide p = static_cast<wide>(a) * b;
    return { static_cast<uint64_t>(p >> 64), static_cast<uint64_t>(p) };

#else

    const uint64_t a_lo = static_cast<uint32_t>(a);
    const uint64_t a_hi = a >> 32;
    const uint64_t b_lo = static_cast<uint32_t>(b);
    const uint64_t b_hi = b >> 32;

    const uint64_t low = a_lo * b_lo;
    const uint64_t mid1 = a_hi * b_lo + (low >> 32);
    const uint64_t mid2 = a_lo * b_hi + static_cast<uint32_t>(mid1);

    return { a_hi * b_hi + (mid1 >> 32) + (mid2 >> 32), (mid2 << 32) | static_cast<uint32_t>(low) };

#endif
}

//==============================================================================
// powers of 5
//==============================================================================

// 5^(27 * i) for i in [-13, 13], as the top 128 bits rounded down
inline constexpr uint64_t pow5_coarse[27][2] = { // { low, high }
    { 0x205b896d777d6278u, 0x8049a4ac0c5811aeu },
    { 0x52064cac828675b9u, 0xcf42894a5dce35eau },
    { 0xaf2af2b80af6f24eu, 0xa76c582338ed2621u },
    { 0x5a7744a6e804a291u, 0x873e4f75e2224e68u },
    { 0xaf39a475506a899eu, 0xda7f5bf590966848u },
    { 0xbd8d794d96aacfb3u, 0xb080392cc4349decu },
    { 0x547eb47b7282ee9cu, 0x8e938662882af53eu },
    { 0x0cb4a5a3112a5112u, 0xe65829b3046b0afau },
    { 0x92f34d62616ce413u, 0xba121a4650e4ddebu },
    { 0x3a6a07f8d510f86fu, 0x964e858c91ba2655u },
    { 0xfae27299423fb9c3u, 0xf2d56790ab41c2a2u },
    { 0xaa97e14c3c26b886u, 0xc428d05aa4751e4cu },
    { 0x775ea264cf55347du, 0x9e74d1b791e07e48u },
    { 0x0000000000000000u, 0x8000000000000000u },
    { 0x0000000000000000u, 0xcecb8f27f4200f3au },
    { 0x999090b65f67d924u, 0xa70c3c40a64e6c51u },
    { 0x69a028bb3ded71a3u, 0x86f0ac99b4e8dafdu },
    { 0xe80e6f4820cc9495u, 0xda01ee641a708de9u },
    { 0x5ec05dcff72e7f8fu, 0xb01ae745b101e9e4u },
    { 0x14588f13be847307u, 0x8e41ade9fbebc27du },
    { 0x8f1668c8a86da5fau, 0xe5d3ef282a242e81u },
    { 0x6d953e2bd7173692u, 0xb9a74a0637ce2ee1u },
    { 0x4abdaf101564f98eu, 0x95f83d0a1fb69cd9u },
    { 0xbc633b39673c8cecu, 0xf24a01a73cf2dccfu },
    { 0x0a862f80ec4700c8u, 0xc3b8358109e84f07u },
    { 0x6c07a2c26a8346d1u, 0x9e19db92b4e31ba9u },
    { 0x9798278aea58efffu, 0xff6d0b3492801150u },
};

inline constexpr uint64_t pow5_fine[27] = {
    1u, 5u, 25u, 125u, 625u,
    3125u, 15625u, 78125u, 390625u, 1953125u,
    9765625u, 48828125u, 244140625u, 1220703125u, 6103515625u,
    30517578125u, 152587890625u, 762939453125u, 3814697265625u, 19073486328125u,
    95367431640625u, 476837158203125u, 2384185791015625u, 11920928955078125u, 59604644775390625u,
    298023223876953125u, 1490116119384765625u
};

// 5^q is approximately (hi:lo) * 2^(exponent - 127), with the top bit of hi set.
// The true value is at least (hi:lo) and less than (hi:lo) + 4.
struct pow5_approx
{
    uint64_t hi;
    uint64_t lo;
    int exponent;
};

// q in [-351, 377]
constexpr pow5_approx pow5_128(int q) noexcept
{
    const int a = (q + 351) / 27;
    const int b = (q + 351) % 27;

    const int shift = bit::countl_zero_nz(pow5_fine[b]);
    const uint64_t fine = pow5_fine[b] << shift;

    const uint128_parts low = multiply_128(pow5_coarse[a][0], fine);
    const uint128_parts high = multiply_128(pow5_coarse[a][1], fine);

    uint64_t lo = high.lo + low.hi;
    uint64_t hi = high.hi + (lo < low.hi);

    if (!(hi >> 63))
    {
        hi = (hi << 1) | (lo >> 63);
        lo = (lo << 1) | (low.lo >> 63);
    }

    return { hi, lo, (q * 1217359) >> 19 }; // floor(q * log2(5))
}

// top 128 bits of m * p
constexpr uint128_parts multiply_high(uint64_t m, const pow5_approx& p) noexcept
{
    const uint128_parts low = multiply_128(m, p.lo);
    const uint128_parts high = multiply_128(m, p.hi);

    const uint64_t lo = high.lo + low.hi;
    return { high.hi + (lo < low.hi), lo };
}

//==============================================================================
// decimal digits
//==============================================================================

inline constexpr uint64_t pow10_table[20] = {
    1u, 10u, 100u, 1000u, 10000u,
    100000u, 1000000u, 10000000u, 100000000u, 1000000000u,
    10000000000u, 100000000000u, 1000000000000u, 10000000000000u, 100000000000000u,
    1000000000000000u, 10000000000000000u, 100000000000000000u, 1000000000000000000u, 10000000000000000000u
};

// number of decimal digits, 1 for zero
constexpr size_t digit_count10(uint64_t v) noexcept
{
    v |= 1;
    const size_t t = static_cast<size_t>(width_nz(v) * 1233) >> 12;
    return t + (v >= pow10_table[t]);
}

// writes the digits of v so that they end at p, returns the first one
template <typename C>
constexpr C* write_decimal_backward(C* p, uint64_t v) noexcept
{
    while (v >= 100)
    {
        const uint64_t q = v / 100;
        const uint32_t r = static_cast<uint32_t>(v - q * 100);
        const uint32_t tens = (r * 103) >> 10; // r / 10 for r < 100

        *--p = static_cast<C>('0' + (r - tens * 10));
        *--p = static_cast<C>('0' + tens);
        v = q;
    }

    uint32_t r = static_cast<uint32_t>(v);
    if (r >= 10)
    {
        *--p = static_cast<C>('0' + r % 10);
        r /= 10;
    }
    *--p = static_cast<C>('0' + r);

    return p;
}

//==============================================================================
// big integer
//==============================================================================

// Only used when 128 bits are not enough to decide the result, so it is written
// for size. Large enough for any float or double conversion.
struct big_int
{
    static constexpr uint32_t capacity = 128;

    uint32_t used = 0;
    uint32_t limbs[capacity] = {};

    constexpr void trim() noexcept
    {
        while (used && !limbs[used - 1])
        {
            --used;
        }
    }

    // this = this * m + a
    constexpr void multiply_add(uint32_t m, uint32_t a) noexcept
    {
        uint64_t carry = a;
        for (uint32_t i = 0; i < used; ++i)
        {
            carry += static_cast<uint64_t>(limbs[i]) * m;
            limbs[i] = static_cast<uint32_t>(carry);
            carry >>= 32;
        }

        if (carry && used < capacity)
        {
            limbs[used++] = static_cast<uint32_t>(carry);
        }
    }

    constexpr void multiply_pow5(int n) noexcept
    {
        for (; n >= 13; n -= 13)
        {
            multiply_add(1220703125u, 0);
        }
        multiply_add(static_cast<uint32_t>(pow5_fine[n]), 0);
    }

    constexpr void shift_left(int bits) noexcept
    {
        if (!used)
        {
            return;
        }

        const uint32_t words = static_cast<uint32_t>(bits) / 32;
        const uint32_t rest = static_cast<uint32_t>(bits) % 32;
        const uint32_t top = used + words;

        for (uint32_t i = top + 1; i-- > words;)
        {
            const uint32_t src = i - words;
            const uint64_t pair =
                (static_cast<uint64_t>(src < used ? limbs[src] : 0) << 32) | (src ? limbs[src - 1] : 0);
            if (i < capacity)
            {
                limbs[i] = static_cast<uint32_t>(pair >> (32 - rest));
            }
        }

        for (uint32_t i = 0; i < words; ++i)
        {
            limbs[i] = 0;
        }

        used = top < capacity ? top + 1 : capacity;
        trim();
    }

    // returns the remainder
    constexpr uint32_t divide(uint32_t d) noexcept
    {
        uint64_t r = 0;
        for (uint32_t i = used; i-- > 0;)
        {
            r = (r << 32) | limbs[i];
            limbs[i] = static_cast<uint32_t>(r / d);
            r %= d;
        }

        trim();
        return static_cast<uint32_t>(r);
    }

    // removes and returns everything from bit `position` up, which must fit in 32 bits
    constexpr uint32_t take_above(uint32_t position) noexcept
    {
        const uint32_t word = position / 32;
        const uint32_t rest = position % 32;

        const uint64_t pair = (static_cast<uint64_t>(limbs[word + 1]) << 32) | limbs[word];
        const uint32_t result = static_cast<uint32_t>(pair >> rest);

        limbs[word] &= (uint32_t{ 1 } << rest) - 1;
        limbs[word + 1] = 0;
        used = used < word + 1 ? used : word + 1;
        trim();

        return result;
    }

    constexpr int compare(const big_int& other) const noexcept
    {
        if (used != other.used)
        {
            return used < other.used ? -1 : 1;
        }

        for (uint32_t i = used; i-- > 0;)
        {
            if (limbs[i] != other.limbs[i])
            {
                return limbs[i] < other.limbs[i] ? -1 : 1;
            }
        }

        return 0;
    }
};

} // namespace detail
} // namespace strconv
} // namespace vx
