// vx::hash for everything that has one. hash.cpp tests the functions it is built from.

#include <cstdint>
#include <limits>
#include <random>
#include <set>
#include <string>
#include <type_traits>
#include <vector>

#include "vertex/core/container/array.hpp"
#include "vertex/core/container/bitset.hpp"
#include "vertex/core/container/hash_map.hpp"
#include "vertex/core/container/hash_set.hpp"
#include "vertex/core/flags.hpp"
#include "vertex/core/memory/aligned_allocator.hpp"
#include "vertex/core/scoped_enum.hpp"
#include "vertex/core/string/cstring_view.hpp"
#include "vertex/core/string/static_string.hpp"
#include "vertex/core/string/string.hpp"
#include "vertex/core/string/string_view.hpp"
#include "vertex/core/time/datetime.hpp"
#include "vertex/core/time/duration.hpp"
#include "vertex/core/time/time_point.hpp"
#include "vertex/core/traits/hash_traits.hpp"
#include "vertex_test/test.hpp"

// not in the unnamed namespace: clang warns about each operator that is not used
VX_FLAGS(file_flags, none = 0, can_read = 1, can_write = 2, both = 3)
VX_SCOPED_ENUM_UT(shade, vx::uint8_t, dark = 1, light = 2)
VX_SCOPED_ENUM(season, summer, winter)

namespace {

using namespace vx;

struct no_hash
{};

template <typename T>
hash_t hash_of(const T& v)
{
    return vx::hash<T>()(v);
}

static_assert(hashing::is_hashable<string>::value);
static_assert(hashing::is_hashable<wstring>::value);
static_assert(hashing::is_hashable<u32string>::value);
static_assert(hashing::is_hashable<string_view>::value);
static_assert(hashing::is_hashable<cstring_view>::value);
static_assert(hashing::is_hashable<static_string<8>>::value);
static_assert(hashing::is_hashable<bitset<5>>::value);
static_assert(hashing::is_hashable<array<int, 3>>::value);
static_assert(hashing::is_hashable<array<string, 2>>::value);
static_assert(hashing::is_hashable<time::duration>::value);
static_assert(hashing::is_hashable<time::time_point>::value);
static_assert(hashing::is_hashable<time::datetime>::value);
static_assert(hashing::is_hashable<time::month>::value);
static_assert(hashing::is_hashable<file_flags>::value);
static_assert(hashing::is_hashable<file_flags::enum_type>::value);
static_assert(hashing::is_hashable<shade>::value);
static_assert(hashing::is_hashable<error>::value);
static_assert(hashing::is_hashable<success>::value);
static_assert(hashing::is_hashable<byte>::value);
static_assert(!hashing::is_hashable<no_hash>::value);
static_assert(!hashing::is_hashable<array<no_hash, 2>>::value);

} // namespace

//=========================================================================
// every type
//=========================================================================

// a and b are different values. Checks the hash by itself, and as a key of both backends.
template <typename T>
bool check_hash(const T& a, const T& b)
{
    static_assert(hashing::is_hashable<T>::value);
    static_assert(std::is_same<decltype(vx::hash<T>()(a)), hash_t>::value);
    static_assert(hashing::is_avalanching<vx::hash<T>>::value);
    static_assert(noexcept(vx::hash<T>()(a)));

    const T a2(a);
    flat_set<T> flat;
    node_set<T> node;
    flat.insert(a);
    node.insert(a);
    return a == a2 && hash_of(a) == hash_of(a2) && hash_of(a) != hash_of(b) //
        && flat.contains(a2) && !flat.contains(b)                           //
        && node.contains(a2) && !node.contains(b);
}

template <typename T>
bool check_number()
{
    using limits = std::numeric_limits<T>;
    return check_hash<T>(T(0), T(1)) && check_hash<T>(T(1), T(2)) && check_hash<T>(limits::lowest(), limits::max());
}

enum plain_enum
{
    plain_a,
    plain_b
};

enum class wide_enum : uint64_t
{
    a = 1,
    b = 1ull << 32
};

VX_TEST_CASE(hash_every_scalar)
{
    VX_CHECK(check_hash(false, true));
    VX_CHECK(check_number<char>());
    VX_CHECK(check_number<signed char>());
    VX_CHECK(check_number<unsigned char>());
    VX_CHECK(check_number<wchar_t>());
    VX_CHECK(check_number<char16_t>());
    VX_CHECK(check_number<char32_t>());
#if defined(__cpp_char8_t)
    VX_CHECK(check_number<char8_t>());
#endif
    VX_CHECK(check_number<short>());
    VX_CHECK(check_number<unsigned short>());
    VX_CHECK(check_number<int>());
    VX_CHECK(check_number<unsigned int>());
    VX_CHECK(check_number<long>());
    VX_CHECK(check_number<unsigned long>());
    VX_CHECK(check_number<long long>());
    VX_CHECK(check_number<unsigned long long>());
    VX_CHECK(check_number<float>());
    VX_CHECK(check_number<double>());
    VX_CHECK(check_hash(byte{ 1 }, byte{ 2 }));

    int values[2] = {};
    VX_CHECK(check_hash<int*>(values, values + 1));
    VX_CHECK(check_hash<const void*>(values, nullptr));
    VX_CHECK(hash_of(nullptr) == hash_of(static_cast<int*>(nullptr)));
}

VX_TEST_CASE(hash_every_enum)
{
    VX_CHECK(check_hash(plain_a, plain_b));
    VX_CHECK(check_hash(wide_enum::a, wide_enum::b));
    VX_CHECK(check_hash(season(season::summer), season(season::winter)));
    VX_CHECK(check_hash(shade(shade::dark), shade(shade::light)));
    VX_CHECK(check_hash(shade::dark, shade::light));
    VX_CHECK(check_hash(file_flags(file_flags::can_read), file_flags(file_flags::both)));
    VX_CHECK(check_hash(file_flags::can_read, file_flags::both));
    VX_CHECK(check_hash(time::month::january, time::month::december));
    VX_CHECK(check_hash(time::weekday::sunday, time::weekday::monday));
    VX_CHECK(check_hash(err::out_of_memory, err::out_of_range));
    VX_CHECK(check_hash(error(err::out_of_memory), error(err::out_of_range)));
    VX_CHECK(check_hash(success(), success(err::out_of_range)));
}

template <typename C>
void test_every_string()
{
    using str::basic_cstring_view;
    using str::basic_static_string;
    using str::basic_string;
    using str::basic_string_view;

    // shorter and longer than a word, and equal up to the last character
    for (const size_t size : { size_t(1), size_t(2), size_t(3), size_t(5), size_t(30) })
    {
        std::basic_string<C> a(size, C('x'));
        std::basic_string<C> b(a);
        b.back() = C('y');
        const C* const pa = a.c_str();
        const C* const pb = b.c_str();

        VX_CHECK(check_hash(basic_string_view<C>(pa), basic_string_view<C>(pb)));
        VX_CHECK(check_hash(basic_cstring_view<C>(pa), basic_cstring_view<C>(pb)));
        VX_CHECK(check_hash(basic_string<C>(pa), basic_string<C>(pb)));
        VX_CHECK(check_hash(basic_static_string<C, 32>(pa), basic_static_string<C, 32>(pb)));

        // another allocator, and another capacity
        using aligned = basic_string<C, mem::aligned_allocator<C, 64>>;
        VX_CHECK(check_hash(aligned(pa), aligned(pb)));

        const hash_t h = hash_of(basic_string_view<C>(pa));
        VX_CHECK(h == hash_of(basic_cstring_view<C>(pa)));
        VX_CHECK(h == hash_of(basic_string<C>(pa)));
        VX_CHECK(h == hash_of(aligned(pa)));
        VX_CHECK(h == hash_of(basic_static_string<C, 32>(pa)));
        VX_CHECK(h == hash_of(basic_static_string<C, 40>(pa)));
    }

    VX_CHECK(hash_of(basic_string<C>()) == hash_of(basic_string_view<C>()));
    VX_CHECK(hash_of(basic_string<C>()) == hash_of(basic_static_string<C, 4>()));
}

VX_TEST_CASE(hash_every_string)
{
    test_every_string<char>();
    test_every_string<wchar_t>();
    test_every_string<char16_t>();
    test_every_string<char32_t>();
#if defined(__cpp_char8_t)
    test_every_string<char8_t>();
#endif
}

VX_TEST_CASE(hash_every_class)
{
    using namespace vx::time;

    bitset<40> bits;
    bits[39] = true;
    VX_CHECK(check_hash(bits, bitset<40>()));
    VX_CHECK(check_hash(array<int, 2>{ 1, 2 }, array<int, 2>{ 2, 1 }));
    VX_CHECK(check_hash(array<string, 2>{ "a", "b" }, array<string, 2>{ "b", "a" }));
    VX_CHECK(check_hash(array<array<char, 1>, 2>{
                            { { 'a' }, { 'b' } }
    },
        array<array<char, 1>, 2>{ { { 'b' }, { 'a' } } }));

    VX_CHECK(check_hash(seconds(1), nanoseconds(1)));
    VX_CHECK(check_hash(nanoseconds(std::numeric_limits<int64_t>::min()), nanoseconds(std::numeric_limits<int64_t>::max())));
    VX_CHECK(check_hash(time_point(seconds(1)), time_point(seconds(2))));
    VX_CHECK(check_hash(datetime(2027, 1, 1), datetime(2027, 1, 2)));
}

//=========================================================================
// bytes
//=========================================================================

VX_TEST_CASE(hash_bytes_reads_only_the_block)
{
    // every length at every alignment: what is around it must not matter, every byte must
    std::vector<unsigned char> a(64, 0x11);
    std::vector<unsigned char> b(64, 0xee);
    for (size_t offset = 1; offset < 9; ++offset)
    {
        for (size_t size = 0; size < 40; ++size)
        {
            for (size_t i = 0; i < size; ++i)
            {
                a[offset + i] = b[offset + i] = static_cast<unsigned char>(i * 7 + 1);
            }

            const hash_t h = hashing::hash_bytes(a.data() + offset, size);
            VX_CHECK(h == hashing::hash_bytes(b.data() + offset, size));

            for (size_t i = 0; i < size; ++i)
            {
                a[offset + i] ^= 1;
                VX_CHECK(h != hashing::hash_bytes(a.data() + offset, size));
                a[offset + i] ^= 1;
            }
            a.assign(64, 0x11);
            b.assign(64, 0xee);
        }
    }

    // the length counts
    const unsigned char zeros[40] = {};
    std::set<hash_t> seen;
    for (size_t size = 0; size <= 40; ++size)
    {
        seen.insert(hashing::hash_bytes(zeros, size));
    }
    VX_CHECK(seen.size() == 41);
    VX_CHECK(hashing::hash_bytes(nullptr, 0) == hashing::hash_bytes(zeros, 0));
}

VX_TEST_CASE(hash_bytes_avalanche)
{
    std::minstd_rand rng(1);
    for (const unsigned int size : { 1u, 3u, 4u, 7u, 8u, 9u, 16u, 31u })
    {
        for (unsigned int bit = 0; bit < size * 8; ++bit)
        {
            size_t flipped = 0;
            constexpr size_t samples = 500;
            for (size_t s = 0; s < samples; ++s)
            {
                unsigned char data[32];
                for (unsigned char& c : data)
                {
                    c = static_cast<unsigned char>(rng() >> 8);
                }
                const hash_t before = hashing::hash_bytes(data, size);
                data[bit / 8] = static_cast<unsigned char>(data[bit / 8] ^ (1u << (bit % 8)));
                for (hash_t d = before ^ hashing::hash_bytes(data, size); d; d &= d - 1)
                {
                    ++flipped;
                }
            }
            const double ratio = static_cast<double>(flipped) / static_cast<double>(samples * sizeof(hash_t) * 8);
            VX_CHECK(ratio > 0.45 && ratio < 0.55);
        }
    }
}

VX_TEST_CASE(hash_bytes_few_collisions)
{
    // similar texts, and blocks with a single bit set
    std::set<hash_t> seen;
    size_t count = 0;
    for (int i = 0; i < 20000; ++i)
    {
        for (const char* prefix : { "", "key_", "some/long/common/prefix/" })
        {
            const std::string s = prefix + std::to_string(i);
            seen.insert(hashing::hash_bytes(s.data(), s.size()));
            ++count;
        }
    }
    for (size_t bit = 0; bit < 64 * 8; ++bit)
    {
        unsigned char data[64] = {};
        data[bit / 8] = static_cast<unsigned char>(1u << (bit % 8));
        seen.insert(hashing::hash_bytes(data, sizeof(data)));
        ++count;
    }
    // 60512 random 32 bit values have less than one collision on average
    VX_CHECK(seen.size() >= count - 4);
}

VX_TEST_CASE(hash_bytes_sparse_blocks)
{
    // all blocks of 24 bytes with up to two bits set, and a few with three: changes in
    // different words must not cancel out
    std::vector<hash_t> hashes;
    unsigned char data[24] = {};
    const auto flip = [&](size_t bit)
    {
        data[bit / 8] = static_cast<unsigned char>(data[bit / 8] ^ (1u << (bit % 8)));
    };
    const auto add = [&]
    {
        hashes.push_back(hashing::hash_bytes(data, sizeof(data)));
    };

    add();
    for (size_t a = 0; a < 192; ++a)
    {
        flip(a);
        add();
        for (size_t b = a + 1; b < 192; ++b)
        {
            flip(b);
            add();
            for (size_t c = b + 32; c < 192; c += 32)
            {
                flip(c);
                add();
                flip(c);
            }
            flip(b);
        }
        flip(a);
    }

    const std::set<hash_t> seen(hashes.begin(), hashes.end());
    const double n = static_cast<double>(hashes.size());
    const double expected = sizeof(hash_t) == 8 ? 0 : n * n / 2 / 4294967296.0; // of random values
    VX_CHECK(static_cast<double>(hashes.size() - seen.size()) <= expected * 3);
}

//=========================================================================
// strings
//=========================================================================

VX_TEST_CASE(hash_strings_agree)
{
    for (const char* text : { "", "a", "abc", "abcdefgh", "a longer text that needs an allocation" })
    {
        const hash_t h = hash_of(string_view(text));
        VX_CHECK(hash_of(string(text)) == h);
        VX_CHECK(hash_of(cstring_view(text)) == h);
        VX_CHECK(hash_of(static_string<64>(text)) == h);
        VX_CHECK(vx::hash<string>()(text) == h);
    }

    VX_CHECK(hash_of(string("abc")) != hash_of(string("abd")));
    VX_CHECK(hash_of(string_view("a\0b", 3)) != hash_of(string_view("a\0c", 3)));
    VX_CHECK(hash_of(u16string(u"abc")) == hash_of(u16string_view(u"abc")));
    VX_CHECK(hash_of(u32string(U"abc")) != hash_of(u32string(U"abd")));
}

// the value of a key, or -1000
template <typename Map, typename Key>
int value_of(const Map& m, const Key& key)
{
    const int* p = m.get(key);
    return p ? *p : -1000;
}

template <typename Map>
void test_string_map()
{
    Map m;
    for (int i = 0; i < 500; ++i)
    {
        m.try_emplace(string(std::to_string(i).c_str()), i);
    }
    m["literal"] = -1;

    // no string is made for any of these
    VX_CHECK(value_of(m, "42") == 42);
    VX_CHECK(value_of(m, string_view("42")) == 42);
    VX_CHECK(value_of(m, cstring_view("42")) == 42);
    VX_CHECK(value_of(m, static_string<8>("42")) == 42);
    VX_CHECK(value_of(m, string("42")) == 42);
    VX_CHECK(value_of(m, string_view("429", 2)) == 42);
    VX_CHECK(m.find("literal")->value == -1);
    VX_CHECK(m.get_assume_present("42") == 42);
    VX_CHECK(!m.contains("420x"));

    char buffer[32] = "42"; // up to the null character, not the whole array
    VX_CHECK(m.contains(buffer));

    VX_CHECK(m.erase("42"));
    VX_CHECK(!m.erase(string_view("42")));
    VX_CHECK(m.erase(m.find("43")) == m.end() || !m.contains("43"));
    VX_CHECK(m.size() == 499);

    const Map copy(m);
    VX_CHECK(copy == m);
    VX_CHECK(copy.contains("44"));
}

VX_TEST_CASE(hash_string_map_flat)
{
    test_string_map<flat_map<string, int>>();
}

VX_TEST_CASE(hash_string_map_node)
{
    test_string_map<node_map<string, int>>();
}

VX_TEST_CASE(hash_string_sets)
{
    flat_set<string_view> views{ "a", "b" };
    VX_CHECK(views.contains(string("a")) && !views.contains("c"));

    node_set<static_string<8>> statics{ static_string<8>("a") };
    VX_CHECK(statics.contains("a") && !statics.contains("b"));

    flat_set<wstring> wide{ wstring(L"a") };
    VX_CHECK(wide.contains(L"a"));

    // the seed needs the hash of the key type, so these are ordinary lookups
    flat_set<string, seeded_hash<string>> seeded;
    seeded.insert(string("a"));
    VX_CHECK(seeded.contains(string("a")));
}

//=========================================================================
// other types
//=========================================================================

template <size_t N>
bool bitset_hash_is_good()
{
    std::set<hash_t> seen;
    for (size_t i = 0; i < N; ++i)
    {
        bitset<N> b;
        b[i] = true;
        seen.insert(hash_of(b));

        // the padding has no influence
        bitset<N> c = ~b;
        if (hash_of(~c) != hash_of(b))
        {
            return false;
        }
    }
    return seen.size() == N;
}

VX_TEST_CASE(hash_bitset)
{
    VX_CHECK(bitset_hash_is_good<1>());
    VX_CHECK(bitset_hash_is_good<31>());
    VX_CHECK(bitset_hash_is_good<64>());
    VX_CHECK(bitset_hash_is_good<65>());
    VX_CHECK(bitset_hash_is_good<200>());
    VX_CHECK(hash_of(bitset<0>()) == hash_of(bitset<0>()));
}

VX_TEST_CASE(hash_array)
{
    VX_CHECK(hash_of(array<int, 3>{ 1, 2, 3 }) == hash_of(array<int, 3>{ 1, 2, 3 }));
    VX_CHECK(hash_of(array<int, 3>{ 1, 2, 3 }) != hash_of(array<int, 3>{ 3, 2, 1 }));
    VX_CHECK(hash_of(array<float, 2>{ 0.0f, 1.0f }) == hash_of(array<float, 2>{ -0.0f, 1.0f }));
    VX_CHECK(hash_of(array<int, 0>()) == hash_of(array<int, 0>()));

    // a grid: neighbours must not collide
    flat_set<array<int, 3>> cells;
    std::set<hash_t> seen;
    for (int x = -10; x < 10; ++x)
    {
        for (int y = -10; y < 10; ++y)
        {
            for (int z = -10; z < 10; ++z)
            {
                cells.insert({ x, y, z });
                seen.insert(hash_of(array<int, 3>{ x, y, z }));
            }
        }
    }
    VX_CHECK(cells.size() == 8000);
    VX_CHECK(seen.size() >= 7998);
}

VX_TEST_CASE(hash_time)
{
    using namespace vx::time;
    VX_CHECK(hash_of(seconds(1)) == hash_of(milliseconds(1000)));
    VX_CHECK(hash_of(seconds(1)) != hash_of(seconds(-1)));
    VX_CHECK(hash_of(time_point(seconds(5))) == hash_of(time_point(seconds(5))));

    // equal, because it is the same instant
    const datetime utc(2027, 1, 1, 12, 0, 0, 5, 0);
    const datetime berlin(2027, 1, 1, 13, 0, 0, 5, 3600);
    VX_CHECK(utc == berlin && hash_of(utc) == hash_of(berlin));
    VX_CHECK(hash_of(utc) != hash_of(datetime(2027, 1, 1, 12, 0, 0, 6, 0)));
    VX_CHECK(hash_of(utc) != hash_of(datetime(2027, 1, 1, 12, 0, 1, 5, 0)));

    // outside of what a time_point can hold
    VX_CHECK(hash_of(datetime(1, 1, 1)) != hash_of(datetime(9999, 1, 1)));
}

VX_TEST_CASE(hash_enums_and_errors)
{
    VX_CHECK(hash_of(file_flags(file_flags::can_read)) == hash_of(1));
    VX_CHECK(hash_of(file_flags(file_flags::can_read)) != hash_of(file_flags(file_flags::both)));
    VX_CHECK(hash_of(shade(shade::dark)) != hash_of(shade(shade::light)));

    flat_map<file_flags, int> flags;
    flags[file_flags::both] = 3;
    VX_CHECK(flags.at(file_flags::can_read | file_flags::can_write).value() == 3);

    node_map<error, int> errors;
    ++errors[err::out_of_memory];
    ++errors[err::out_of_memory];
    VX_CHECK(errors.at(err::out_of_memory).value() == 2);
    VX_CHECK(hash_of(success()) == hash_of(error()));
}

VX_TEST_CASE(hash_values_helper)
{
    VX_CHECK(hashing::hash_values(1, 2) == hashing::hash_values(1, 2));
    VX_CHECK(hashing::hash_values(1, 2) != hashing::hash_values(2, 1));
    VX_CHECK(hashing::hash_values(1) != hashing::hash_values(1, 0));
    VX_CHECK(hashing::hash_values(string("a"), 1) == hashing::hash_values(string_view("a"), 1));
}

//=========================================================================
// traits
//=========================================================================

static_assert(traits::is_hash_map<flat_map<int, int>>::value);
static_assert(traits::is_hash_map<node_map<string, int>>::value);
static_assert(traits::is_hash_map<const hash_map<int, int>&>::value);
static_assert(!traits::is_hash_map<flat_set<int>>::value);
static_assert(!traits::is_hash_map<array<int, 2>>::value);
static_assert(!traits::is_hash_map<int>::value);

static_assert(traits::is_hash_set<flat_set<int>>::value);
static_assert(traits::is_hash_set<node_set<int>&&>::value);
static_assert(traits::is_hash_set<hash_set<int, seeded_hash<int>>>::value);
static_assert(!traits::is_hash_set<flat_map<int, int>>::value);

static_assert(traits::is_hash_container<flat_map<int, int>>::value);
static_assert(traits::is_hash_container<node_set<int>>::value);
static_assert(!traits::is_hash_container<string>::value);

static_assert(traits::is_node_hash_container<node_map<int, int>>::value);
static_assert(traits::is_node_hash_container<const node_set<int>>::value);
static_assert(!traits::is_node_hash_container<flat_map<int, int>>::value);
static_assert(!traits::is_node_hash_container<flat_set<int>>::value);
static_assert(!traits::is_node_hash_container<int>::value);

// one function for every container
template <typename Table>
int sum(const Table& table)
{
    static_assert(traits::is_hash_container<Table>::value);
    int total = 0;
    for (const auto& element : table)
    {
        if constexpr (traits::is_hash_map<Table>::value)
        {
            total += static_cast<int>(element.key) + static_cast<int>(element.value);
        }
        else
        {
            total += static_cast<int>(element);
        }
    }
    return total;
}

VX_TEST_CASE(hash_traits_generic_function)
{
    flat_map<int, int> map;
    map.try_emplace(1, 10);
    map.try_emplace(2, 20);
    VX_CHECK(sum(map) == 33);

    node_set<int> set{ 1, 2, 3 };
    VX_CHECK(sum(set) == 6);
}

int main(int argc, char** argv)
{
    return VX_RUN_TESTS(argc, argv);
}
