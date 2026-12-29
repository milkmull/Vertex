#include "vertex/core/container/bitset.hpp"
#include "vertex_test/test.hpp"
#include <bitset>
#include <random>

using vx::bitset;

//=============================================================================

// every observable property must agree with std::bitset
template <size_t N>
static bool matches(const bitset<N>& v, const std::bitset<N>& s)
{
    bool ok = v.size() == N && v.count() == s.count() && v.any() == s.any()
        && v.none() == s.none() && v.all() == s.all();
    for (size_t i = 0; i < N; ++i)
    {
        ok = ok && v[i] == s[i] && v.test_unchecked(i) == s[i];
    }
    return ok;
}

template <size_t N>
static bool fuzz()
{
    std::mt19937_64 rng(N);
    bitset<N> v;
    std::bitset<N> s;

    for (int step = 0; step < 5000; ++step)
    {
        const size_t pos = rng() % N;
        const size_t shift = rng() % (N + 3);
        const unsigned long long bits = rng();
        const bool flag = (rng() & 1) != 0;

        switch (rng() % 14)
        {
            case 0: v.set(pos, flag); s.set(pos, flag); break;
            case 1: v.reset(pos); s.reset(pos); break;
            case 2: v.flip(pos); s.flip(pos); break;
            case 3: v.set(); s.set(); break;
            case 4: v.reset(); s.reset(); break;
            case 5: v.flip(); s.flip(); break;
            case 6: v <<= shift; s <<= shift; break;
            case 7: v >>= shift; s >>= shift; break;
            case 8: v &= bitset<N>(bits); s &= std::bitset<N>(bits); break;
            case 9: v |= bitset<N>(bits); s |= std::bitset<N>(bits); break;
            case 10: v ^= bitset<N>(bits); s ^= std::bitset<N>(bits); break;
            case 11: v = ~(v << shift); s = ~(s << shift); break;
            case 12: v = (v >> shift) | v; s = (s >> shift) | s; break;
            case 13: v[pos] = flag; s[pos] = flag; break;
        }

        if (!matches(v, s))
        {
            return false;
        }
    }
    return true;
}

VX_TEST_CASE(test_random_operations_against_std)
{
    VX_CHECK(fuzz<1>());
    VX_CHECK(fuzz<7>());
    VX_CHECK(fuzz<31>());
    VX_CHECK(fuzz<32>());
    VX_CHECK(fuzz<33>());
    VX_CHECK(fuzz<63>());
    VX_CHECK(fuzz<64>());
    VX_CHECK(fuzz<65>());
    VX_CHECK(fuzz<128>());
    VX_CHECK(fuzz<129>());
    VX_CHECK(fuzz<200>());
}

VX_TEST_CASE(test_construction)
{
    VX_CHECK(bitset<100>().none());
    VX_CHECK(matches(bitset<4>(0xFF), std::bitset<4>(0xFF)));
    VX_CHECK(matches(bitset<33>(~0ull), std::bitset<33>(~0ull)));
    VX_CHECK(matches(bitset<64>(~0ull), std::bitset<64>(~0ull)));
    VX_CHECK(matches(bitset<130>(~0ull), std::bitset<130>(~0ull)));
}

VX_TEST_CASE(test_checked_operations)
{
    bitset<10> b(0x5);
    VX_CHECK(b.test(0).value() && !b.test(1).value());
    VX_CHECK(!b.test(10).has_value());

    VX_CHECK(b.set(9) && b.reset(0) && b.flip(1));
    VX_CHECK(b == bitset<10>(0x206));

    // failed calls must not modify the bitset
    VX_CHECK(!b.set(10));
    VX_CHECK(!b.reset(10));
    VX_CHECK(!b.flip(static_cast<size_t>(-1)));
    VX_CHECK(b == bitset<10>(0x206));
}

VX_TEST_CASE(test_reference_proxy)
{
    bitset<70> b;
    auto low = b[0];
    auto high = b[69];

    low = true;
    VX_CHECK(low && !high && ~high && !~low);
    high = low;
    VX_CHECK(b.count() == 2);
    high.flip();
    VX_CHECK(!b.test_unchecked(69));

    swap(low, high);
    VX_CHECK(!b.test_unchecked(0) && b.test_unchecked(69));

    bool flag = false;
    swap(high, flag);
    VX_CHECK(flag && b.none());
    swap(flag, low);
    VX_CHECK(!flag && b.test_unchecked(0));
}

VX_TEST_CASE(test_binary_operators)
{
    const bitset<8> a(0xF0);
    const bitset<8> b(0x3C);

    VX_CHECK((a & b) == bitset<8>(0x30));
    VX_CHECK((a | b) == bitset<8>(0xFC));
    VX_CHECK((a ^ b) == bitset<8>(0xCC));
    VX_CHECK(~a == bitset<8>(0x0F));
    VX_CHECK((a << 2) == bitset<8>(0xC0));
    VX_CHECK((a >> 2) == bitset<8>(0x3C));
    VX_CHECK(a == bitset<8>(0xF0) && a != b); // operands unchanged
}

VX_TEST_CASE(test_to_integer)
{
    VX_CHECK(bitset<8>(0xAB).to_integer<uint8_t>().value() == 0xAB);
    VX_CHECK(bitset<64>(~0ull).to_integer<uint64_t>().value() == ~0ull);
    VX_CHECK(bitset<80>(0xFFFF).to_integer<uint16_t>().value() == 0xFFFF);
    VX_CHECK(!bitset<80>(0x10000).to_integer<uint16_t>().has_value());
    VX_CHECK(bitset<80>(0x10001).to_integer_unchecked<uint16_t>() == 1);

    bitset<130> wide(0x1FF);
    wide.set_unchecked(129);
    VX_CHECK(!wide.to_integer<uint64_t>().has_value());
    VX_CHECK(wide.to_integer_unchecked<uint64_t>() == 0x1FF);
    VX_CHECK(wide.to_integer_unchecked<uint8_t>() == 0xFF);
}

VX_TEST_CASE(test_data)
{
    bitset<8> b;
    b.data()[0] = 0x81;
    const bitset<8>& c = b;
    VX_CHECK(c[0] && c[7] && c.count() == 2 && c.data()[0] == 0x81);
}

VX_TEST_CASE(test_zero_bits)
{
    bitset<0> b(123);
    VX_CHECK(b.size() == 0 && b.none() && b.all() && b.count() == 0);
    b.set();
    b.flip();
    b <<= 1;
    b >>= 1;
    VX_CHECK(b.none() && b == bitset<0>());
    VX_CHECK(!b.test(0).has_value() && !b.set(0) && !b.reset(0) && !b.flip(0));
    VX_CHECK(b.to_integer<uint32_t>().value() == 0);
}

static constexpr bool constexpr_bitset()
{
    bitset<70> b(5);
    b.set_unchecked(69);
    b <<= 1;
    b >>= 1;
    b[3] = true;
    b.flip_unchecked(0);
    const bool values = b.count() == 2 && b[2] && b[3] && b.any() && !b.all();
    b.set();
    const bool full = b.all() && b == ~bitset<70>();
    b.reset();
    return values && full && b.none() && b != bitset<70>(1);
}

VX_TEST_CASE(test_constexpr)
{
    VX_STATIC_CHECK(constexpr_bitset());
}

int main()
{
    VX_RUN_TESTS();
    return 0;
}
