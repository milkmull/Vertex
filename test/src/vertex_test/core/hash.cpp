#include <cstddef>
#include <cstdint>
#include <limits>
#include <set>
#include <type_traits>

#include "vertex/core/functional/hash.hpp"
#include "vertex_test/test.hpp"

using namespace vx::hashing;
using detail::folder;
using detail::mixer;

// Both widths are tested directly, so one platform covers both.

namespace {

int count_bits(std::uint64_t v)
{
    int n = 0;
    for (; v; v &= v - 1)
    {
        ++n;
    }
    return n;
}

// Flipping any single input bit should flip about half of the output bits.
template <typename U>
bool has_avalanche()
{
    constexpr int bits = static_cast<int>(sizeof(U) * 8);
    constexpr int samples = 1000;

    for (int bit = 0; bit < bits; ++bit)
    {
        std::uint64_t flipped = 0;
        for (int i = 1; i <= samples; ++i)
        {
            const U x = static_cast<U>(static_cast<std::uint64_t>(i) * static_cast<std::uint64_t>(0x9e3779b97f4a7c15ull));
            const U y = static_cast<U>(x ^ (U(1) << bit));
            flipped += static_cast<std::uint64_t>(count_bits(mixer<sizeof(U)>::mix(x) ^ mixer<sizeof(U)>::mix(y)));
        }

        const double ratio = static_cast<double>(flipped) / (samples * bits);
        if (ratio < 0.45 || ratio > 0.55)
        {
            return false;
        }
    }
    return true;
}

} // namespace

VX_TEST_CASE(hashing_mixer32_known_values)
{
    VX_CHECK(mixer<4>::mix(0x00000000u) == 0x00000000u);
    VX_CHECK(mixer<4>::mix(0x00000001u) == 0x514e28b7u);
    VX_CHECK(mixer<4>::mix(0x00000002u) == 0x30f4c306u);
    VX_CHECK(mixer<4>::mix(0xdeadbeefu) == 0x0de5c6a9u);
    VX_CHECK(mixer<4>::mix(0xffffffffu) == 0x81f16f39u);
}

VX_TEST_CASE(hashing_mixer64_known_values)
{
    VX_CHECK(mixer<8>::mix(0x0000000000000000ull) == 0x0000000000000000ull);
    VX_CHECK(mixer<8>::mix(0x0000000000000001ull) == 0xb456bcfc34c2cb2cull);
    VX_CHECK(mixer<8>::mix(0x0000000000000002ull) == 0x3abf2a20650683e7ull);
    VX_CHECK(mixer<8>::mix(0x0123456789abcdefull) == 0x87cbfbfe89022ceaull);
    VX_CHECK(mixer<8>::mix(0xffffffffffffffffull) == 0x64b5720b4b825f21ull);
}

VX_TEST_CASE(hashing_mixer_no_collisions)
{
    // the finalizers are bijective, so distinct inputs never collide
    std::set<std::uint32_t> seen32;
    std::set<std::uint64_t> seen64;
    constexpr std::uint32_t count = 10000;

    for (std::uint32_t i = 0; i < count; ++i)
    {
        seen32.insert(mixer<4>::mix(i));
        seen64.insert(mixer<8>::mix(i));
    }

    VX_CHECK(seen32.size() == count);
    VX_CHECK(seen64.size() == count);
}

VX_TEST_CASE(hashing_mixer_avalanche)
{
    VX_CHECK(has_avalanche<std::uint32_t>());
    VX_CHECK(has_avalanche<std::uint64_t>());
}

VX_TEST_CASE(hashing_folder)
{
    VX_CHECK(folder<4>::fold(0) == 0);
    VX_CHECK(folder<4>::fold(0x00000000deadbeefull) == 0xdeadbeefu);
    VX_CHECK(folder<4>::fold(0xdeadbeef00000000ull) == 0xdeadbeefu);
    VX_CHECK(folder<4>::fold(0x0123456789abcdefull) == 0x88888888u);
    VX_CHECK(folder<8>::fold(0x0123456789abcdefull) == 0x0123456789abcdefull);
}

VX_TEST_CASE(hashing_public_functions)
{
    VX_CHECK(mix_bits(0) == 0);

    // dispatch to the implementation matching the width of hash_t
    const hash_t x = static_cast<hash_t>(0x0123456789abcdefull);
    VX_CHECK(mix_bits(x) == mixer<sizeof(hash_t)>::mix(x));

    const std::uint64_t u = 0x0123456789abcdefull;
    VX_CHECK(fold(u) == folder<sizeof(hash_t)>::fold(u));
}

//=========================================================================
// hash
//=========================================================================

namespace {

enum class color : std::uint8_t
{
    red = 1,
    blue = 2
};

struct unhashable
{};

struct point
{
    int x;
    int y;
};

template <typename K, typename = void>
struct can_hash : std::false_type
{};

template <typename K>
struct can_hash<K, std::void_t<decltype(vx::hash<K>()(std::declval<const K&>()))>> : std::true_type
{};

} // namespace

template <>
struct vx::hash<point>
{
    hash_t operator()(const point& p) const noexcept
    {
        return static_cast<hash_t>(p.x * 31 + p.y);
    }
};

static_assert(can_hash<int>::value);
static_assert(can_hash<bool>::value);
static_assert(can_hash<char16_t>::value);
static_assert(can_hash<color>::value);
static_assert(can_hash<float>::value);
static_assert(can_hash<double>::value);
static_assert(can_hash<const int*>::value);
static_assert(can_hash<std::nullptr_t>::value);
static_assert(can_hash<const int>::value);
static_assert(can_hash<int* const>::value);
static_assert(can_hash<point>::value);
static_assert(!can_hash<unhashable>::value);
static_assert(!can_hash<long double>::value);

static_assert(is_avalanching<vx::hash<int>>::value);
static_assert(is_avalanching<vx::seeded_hash<point>>::value);
static_assert(!is_avalanching<vx::hash<point>>::value);

VX_TEST_CASE(hash_integers)
{
    VX_CHECK(vx::hash<int>()(1) == mix_bits(1));
    VX_CHECK(vx::hash<color>()(color::red) == mix_bits(1));
    VX_CHECK(vx::hash<const int>()(1) == mix_bits(1));
    VX_CHECK(vx::hash<std::uint64_t>()(0x0123456789abcdefull) == mix_bits(fold(0x0123456789abcdefull)));

    // small negative and positive numbers stay apart, also if hash_t has 32 bits
    std::set<hash_t> seen;
    for (int i = -500; i < 500; ++i)
    {
        seen.insert(vx::hash<int>()(i));
    }
    VX_CHECK(seen.size() == 1000);
}

VX_TEST_CASE(hash_floats)
{
    VX_CHECK(vx::hash<float>()(0.0f) == vx::hash<float>()(-0.0f));
    VX_CHECK(vx::hash<double>()(0.0) == vx::hash<double>()(-0.0));
    VX_CHECK(vx::hash<double>()(1.0) != vx::hash<double>()(-1.0));
    VX_CHECK(vx::hash<float>()(1.0f) == mix_bits(0x3f800000u));
    VX_CHECK(vx::hash<double>()(1.0) == mix_bits(fold(0x3ff0000000000000ull)));
    VX_CHECK(vx::hash<float>()(std::numeric_limits<float>::denorm_min()) != vx::hash<float>()(0.0f));
}

VX_TEST_CASE(hash_pointers)
{
    int values[2] = {};
    VX_CHECK(vx::hash<int*>()(values) != vx::hash<int*>()(values + 1));
    VX_CHECK(vx::hash<int*>()(values) == vx::hash<const int*>()(values));
    VX_CHECK(vx::hash<int*>()(nullptr) == vx::hash<std::nullptr_t>()(nullptr));
}

VX_TEST_CASE(hash_seeded)
{
    const vx::seeded_hash<int> a(1);
    const vx::seeded_hash<int> b(2);
    VX_CHECK(a(5) == vx::seeded_hash<int>(1)(5));
    VX_CHECK(a(5) != b(5));
    VX_CHECK(vx::seeded_hash<point>(1)({ 1, 2 }) != vx::seeded_hash<point>(1)({ 2, 1 }));
}

int main(int argc, char** argv)
{
    return VX_RUN_TESTS(argc, argv);
}
