#include "vertex/core/container/bitset.hpp"
#include "vertex_test/test.hpp"
#include <random>

using vx::bitset;

//=============================================================================

// Reference model: one bool per bit, with each operation written the obvious way
template <size_t N>
struct model
{
    bool bit[N]{};

    void assign(const unsigned long long value)
    {
        for (size_t i = 0; i < N; ++i)
        {
            bit[i] = i < 64 && ((value >> i) & 1) != 0;
        }
    }

    void fill(const bool value)
    {
        for (bool& x : bit) { x = value; }
    }

    void flip()
    {
        for (bool& x : bit) { x = !x; }
    }

    void shift_left(const size_t n)
    {
        for (size_t i = N; i-- > 0;)
        {
            bit[i] = i >= n && bit[i - n];
        }
    }

    void shift_right(const size_t n)
    {
        for (size_t i = 0; i < N; ++i)
        {
            bit[i] = i + n < N && bit[i + n];
        }
    }

    size_t count() const
    {
        size_t total = 0;
        for (const bool x : bit) { total += x ? 1 : 0; }
        return total;
    }
};

// every observable property must agree with the model
template <size_t N>
static bool matches(const bitset<N>& v, const model<N>& m)
{
    const size_t set_bits = m.count();
    bool ok = v.size() == N && v.count() == set_bits && v.any() == (set_bits != 0)
        && v.none() == (set_bits == 0) && v.all() == (set_bits == N);
    for (size_t i = 0; i < N; ++i)
    {
        ok = ok && v[i] == m.bit[i] && v.test_unchecked(i) == m.bit[i];
    }
    return ok;
}

template <size_t N>
static bool fuzz()
{
    std::mt19937_64 rng(N); // fixed seed, so failures reproduce
    bitset<N> v;
    model<N> m;

    for (int step = 0; step < 5000; ++step)
    {
        const size_t pos = rng() % N;
        const size_t shift = rng() % (N + 3);
        const unsigned long long bits = rng();
        const bool flag = (rng() & 1) != 0;
        model<N> other;
        other.assign(bits);

        switch (rng() % 14)
        {
            case 0: v.set(pos, flag); m.bit[pos] = flag; break;
            case 1: v.reset(pos); m.bit[pos] = false; break;
            case 2: v.flip(pos); m.bit[pos] = !m.bit[pos]; break;
            case 3: v.set(); m.fill(true); break;
            case 4: v.reset(); m.fill(false); break;
            case 5: v.flip(); m.flip(); break;
            case 6: v <<= shift; m.shift_left(shift); break;
            case 7: v >>= shift; m.shift_right(shift); break;
            case 8:
                v &= bitset<N>(bits);
                for (size_t i = 0; i < N; ++i) { m.bit[i] = m.bit[i] && other.bit[i]; }
                break;
            case 9:
                v |= bitset<N>(bits);
                for (size_t i = 0; i < N; ++i) { m.bit[i] = m.bit[i] || other.bit[i]; }
                break;
            case 10:
                v ^= bitset<N>(bits);
                for (size_t i = 0; i < N; ++i) { m.bit[i] = m.bit[i] != other.bit[i]; }
                break;
            case 11:
                v = ~(v << shift);
                m.shift_left(shift);
                m.flip();
                break;
            case 12:
            {
                v = (v >> shift) | v;
                model<N> shifted = m;
                shifted.shift_right(shift);
                for (size_t i = 0; i < N; ++i) { m.bit[i] = m.bit[i] || shifted.bit[i]; }
                break;
            }
            case 13: v[pos] = flag; m.bit[pos] = flag; break;
        }

        if (!matches(v, m))
        {
            return false;
        }
    }
    return true;
}

VX_TEST_CASE(test_random_operations)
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

// the low `ones` bits are set and all others are clear
template <size_t N>
static bool has_low_bits(const bitset<N>& v, const size_t ones)
{
    bool ok = v.count() == ones;
    for (size_t i = 0; i < N; ++i)
    {
        ok = ok && v[i] == (i < ones);
    }
    return ok;
}

VX_TEST_CASE(test_construction)
{
    VX_CHECK(has_low_bits(bitset<100>(), 0));
    VX_CHECK(has_low_bits(bitset<4>(0xFF), 4));
    VX_CHECK(has_low_bits(bitset<33>(~0ull), 33));
    VX_CHECK(has_low_bits(bitset<64>(~0ull), 64));
    VX_CHECK(has_low_bits(bitset<130>(~0ull), 64));

    const bitset<8> pattern(0xA5);
    VX_CHECK(pattern[0] && !pattern[1] && pattern[2] && !pattern[3]);
    VX_CHECK(!pattern[4] && pattern[5] && !pattern[6] && pattern[7]);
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

VX_TEST_CASE(test_shift_edges)
{
    // whole words, the full size, and far past it
    const bitset<130> one(1);
    VX_CHECK((one << 64).test_unchecked(64) && (one << 64).count() == 1);
    VX_CHECK((one << 129).test_unchecked(129) && (one << 129).count() == 1);
    VX_CHECK(((one << 129) >> 129) == one);
    VX_CHECK(((one << 128) >> 64) == (one << 64));
    VX_CHECK((one << 130).none() && (one >> 1).none());
    VX_CHECK((one << static_cast<size_t>(-1)).none());
    VX_CHECK((one >> static_cast<size_t>(-1)).none());
    VX_CHECK((one << 0) == one && (one >> 0) == one);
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
