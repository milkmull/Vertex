// Is the backend design of vx::bit worth it? Build in Release.
//
// Every operation is timed three ways on the same data:
//
//     generic  detail::generic_ops, portable code with no intrinsics
//     vx       the public vx::bit function, so backend + inheritance
//     flat     a plain free function that uses the intrinsic directly
//
// which answers two separate questions:
//
//     vx / generic  do the overrides pay off?   Below 1.00 means they do.
//     vx / flat     does the inheritance cost?  1.00 means it is free.
//
// Each is measured with two kernels:
//
//     chain  each call waits for the previous result (latency). Never vectorized.
//     loop   independent calls over an array (throughput). The compiler may
//            vectorize it, which is what happens in real code too.
//
// The input has no zeros. A random x == 0 branch is mispredicted more or less often
// depending on where the code happens to land, which is enough to make two identical
// functions look different.
//
// Only chain rows are flagged as slower than flat. In a loop, where the code lands in
// memory can make identical instructions differ by more than 1.5x.
//
// Times include the load and the loop itself, shown as "(overhead)".
//
//     test_core_profile_bit            32 and 64 bit
//     test_core_profile_bit --narrow   8 and 16 bit as well (these have no flat version)

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>

#include "vertex/core/bit.hpp"
#include "vertex_test/profiler.hpp"

namespace {

using generic_ops = vx::bit::detail::generic_ops;

//=============================================================================
// flat: what the code would look like without any inheritance
//
// The same algorithms as the backend, so that only the structure differs.
//=============================================================================

namespace flat {

#if defined(__clang__) || defined(__GNUC__)

inline uint32_t byteswap_32(uint32_t x)
{
    return __builtin_bswap32(x);
}
inline uint64_t byteswap_64(uint64_t x)
{
    return __builtin_bswap64(x);
}

    #if defined(__clang__)

inline uint32_t rotl_32(uint32_t x, unsigned int r)
{
    return __builtin_rotateleft32(x, r);
}
inline uint64_t rotl_64(uint64_t x, unsigned int r)
{
    return __builtin_rotateleft64(x, r);
}
inline uint32_t rotr_32(uint32_t x, unsigned int r)
{
    return __builtin_rotateright32(x, r);
}
inline uint64_t rotr_64(uint64_t x, unsigned int r)
{
    return __builtin_rotateright64(x, r);
}

    #else

inline uint32_t rotl_32(uint32_t x, unsigned int r)
{
    return (x << (r & 31u)) | (x >> ((0u - r) & 31u));
}
inline uint64_t rotl_64(uint64_t x, unsigned int r)
{
    return (x << (r & 63u)) | (x >> ((0u - r) & 63u));
}
inline uint32_t rotr_32(uint32_t x, unsigned int r)
{
    return rotl_32(x, 0u - r);
}
inline uint64_t rotr_64(uint64_t x, unsigned int r)
{
    return rotl_64(x, 0u - r);
}

    #endif

    // the same condition as the backend: without hardware support GCC calls into libgcc
    #if defined(VX_DETAIL_BIT_GCC_HAVE_POPCOUNT)

inline int popcount_32(uint32_t x)
{
    return __builtin_popcount(x);
}
inline int popcount_64(uint64_t x)
{
    return __builtin_popcountll(x);
}

    #else

inline int popcount_32(uint32_t x)
{
    return generic_ops::popcount_32(x);
}
inline int popcount_64(uint64_t x)
{
    return generic_ops::popcount_64(x);
}

    #endif

inline int countl_zero_nz_32(uint32_t x)
{
    return __builtin_clz(x);
}
inline int countl_zero_nz_64(uint64_t x)
{
    return __builtin_clzll(x);
}
inline int countr_zero_nz_32(uint32_t x)
{
    return __builtin_ctz(x);
}
inline int countr_zero_nz_64(uint64_t x)
{
    return __builtin_ctzll(x);
}
inline int log2_floor_nz_32(uint32_t x)
{
    return 31 - __builtin_clz(x);
}
inline int log2_floor_nz_64(uint64_t x)
{
    return 63 - __builtin_clzll(x);
}

#elif defined(_MSC_VER)

inline uint32_t byteswap_32(uint32_t x)
{
    return static_cast<uint32_t>(_byteswap_ulong(x));
}
inline uint64_t byteswap_64(uint64_t x)
{
    return _byteswap_uint64(x);
}

inline uint32_t rotl_32(uint32_t x, unsigned int r)
{
    return _rotl(x, static_cast<int>(r & 31u));
}
inline uint64_t rotl_64(uint64_t x, unsigned int r)
{
    return _rotl64(x, static_cast<int>(r & 63u));
}
inline uint32_t rotr_32(uint32_t x, unsigned int r)
{
    return _rotr(x, static_cast<int>(r & 31u));
}
inline uint64_t rotr_64(uint64_t x, unsigned int r)
{
    return _rotr64(x, static_cast<int>(r & 63u));
}

    #if defined(_M_X64) && !defined(_M_ARM64EC)

        // the same run time check as the backend
        #if defined(__AVX__)
inline bool have_popcnt()
{
    return true;
}
        #else
inline bool have_popcnt()
{
    return __isa_available >= 2;
}
        #endif

inline int popcount_32(uint32_t x)
{
    return have_popcnt() ? static_cast<int>(__popcnt(x)) : generic_ops::popcount_32(x);
}
inline int popcount_64(uint64_t x)
{
    return have_popcnt() ? static_cast<int>(__popcnt64(x)) : generic_ops::popcount_64(x);
}

    #else

// not worth a second copy here, so these say nothing about the inheritance
inline int popcount_32(uint32_t x)
{
    return vx::bit::popcount(x);
}
inline int popcount_64(uint64_t x)
{
    return vx::bit::popcount(x);
}

    #endif

inline int log2_floor_nz_32(uint32_t x)
{
    unsigned long i = 0;
    _BitScanReverse(&i, x);
    return static_cast<int>(i);
}

inline int countr_zero_nz_32(uint32_t x)
{
    unsigned long i = 0;
    _BitScanForward(&i, x);
    return static_cast<int>(i);
}

    #if defined(_M_X64) || defined(_M_ARM64)

inline int log2_floor_nz_64(uint64_t x)
{
    unsigned long i = 0;
    _BitScanReverse64(&i, x);
    return static_cast<int>(i);
}

inline int countr_zero_nz_64(uint64_t x)
{
    unsigned long i = 0;
    _BitScanForward64(&i, x);
    return static_cast<int>(i);
}

    #else

inline int log2_floor_nz_64(uint64_t x)
{
    const uint32_t hi = static_cast<uint32_t>(x >> 32);
    return hi != 0 ? 32 + log2_floor_nz_32(hi) : log2_floor_nz_32(static_cast<uint32_t>(x));
}

inline int countr_zero_nz_64(uint64_t x)
{
    const uint32_t lo = static_cast<uint32_t>(x);
    return lo != 0 ? countr_zero_nz_32(lo) : 32 + countr_zero_nz_32(static_cast<uint32_t>(x >> 32));
}

    #endif

inline int countl_zero_nz_32(uint32_t x)
{
    return 31 - log2_floor_nz_32(x);
}
inline int countl_zero_nz_64(uint64_t x)
{
    return 63 - log2_floor_nz_64(x);
}

#else
    #error "no flat version for this compiler"
#endif

// everything below is portable and built on the functions above

inline int countl_zero_32(uint32_t x)
{
    return x == 0 ? 32 : countl_zero_nz_32(x);
}
inline int countl_zero_64(uint64_t x)
{
    return x == 0 ? 64 : countl_zero_nz_64(x);
}
inline int countr_zero_32(uint32_t x)
{
    return x == 0 ? 32 : countr_zero_nz_32(x);
}
inline int countr_zero_64(uint64_t x)
{
    return x == 0 ? 64 : countr_zero_nz_64(x);
}

inline int bit_width_32(uint32_t x)
{
    return 32 - countl_zero_32(x);
}
inline int bit_width_64(uint64_t x)
{
    return 64 - countl_zero_64(x);
}

inline uint32_t bit_floor_nz_32(uint32_t x)
{
    return 1u << log2_floor_nz_32(x);
}
inline uint64_t bit_floor_nz_64(uint64_t x)
{
    return 1ull << log2_floor_nz_64(x);
}
inline uint32_t bit_floor_32(uint32_t x)
{
    return x == 0 ? 0u : bit_floor_nz_32(x);
}
inline uint64_t bit_floor_64(uint64_t x)
{
    return x == 0 ? 0ull : bit_floor_nz_64(x);
}

inline uint32_t bit_ceil_nz_32(uint32_t x)
{
    const uint32_t m = x - 1u;
    return m == 0u ? 1u : 2u << log2_floor_nz_32(m);
}

inline uint64_t bit_ceil_nz_64(uint64_t x)
{
    const uint64_t m = x - 1ull;
    return m == 0ull ? 1ull : 2ull << log2_floor_nz_64(m);
}

inline uint32_t bit_ceil_32(uint32_t x)
{
    return x == 0 ? 1u : bit_ceil_nz_32(x);
}
inline uint64_t bit_ceil_64(uint64_t x)
{
    return x == 0 ? 1ull : bit_ceil_nz_64(x);
}

inline uint32_t bit_reverse_32(uint32_t x)
{
    x = ((x >> 1) & 0x55555555u) | ((x & 0x55555555u) << 1);
    x = ((x >> 2) & 0x33333333u) | ((x & 0x33333333u) << 2);
    x = ((x >> 4) & 0x0F0F0F0Fu) | ((x & 0x0F0F0F0Fu) << 4);
    return byteswap_32(x);
}

inline uint64_t bit_reverse_64(uint64_t x)
{
    x = ((x >> 1) & 0x5555555555555555ull) | ((x & 0x5555555555555555ull) << 1);
    x = ((x >> 2) & 0x3333333333333333ull) | ((x & 0x3333333333333333ull) << 2);
    x = ((x >> 4) & 0x0F0F0F0F0F0F0F0Full) | ((x & 0x0F0F0F0F0F0F0F0Full) << 4);
    return byteswap_64(x);
}

} // namespace flat

//=============================================================================
// data
//=============================================================================

constexpr size_t VALUES = 2048; // fits in L1 at every width

inline uint64_t next_random(uint64_t& state)
{
    state ^= state << 13;
    state ^= state >> 7;
    state ^= state << 17;
    return state;
}

// random magnitudes, so that the highest bit is anywhere, and never zero
template <typename T>
struct data
{
    T values[VALUES];

    data()
    {
        uint64_t state = 0x9E3779B97F4A7C15ull;
        for (T& x : values)
        {
            const uint64_t bits = next_random(state);
            const unsigned int shift = static_cast<unsigned int>(next_random(state) % (sizeof(T) * 8));
            x = static_cast<T>(static_cast<T>(bits) >> shift);
            x = x == 0 ? static_cast<T>(1) : x;
        }
    }
};

//=============================================================================
// kernels
//=============================================================================

// always 0, but the compiler can't know that. Masking the previous result with
// it makes each call depend on the last without changing its input.
volatile uint64_t opaque_zero = 0;

template <typename T, typename Fn>
uint64_t chain(const T* values, Fn fn)
{
    const uint64_t zero = opaque_zero;
    uint64_t r = 0;
    for (size_t i = 0; i < VALUES; ++i)
    {
        r = static_cast<uint64_t>(fn(static_cast<T>(values[i] ^ static_cast<T>(r & zero)), static_cast<unsigned int>(i)));
    }
    return r;
}

template <typename T, typename Fn>
uint64_t loop(const T* values, Fn fn)
{
    uint64_t sum = 0;
    for (size_t i = 0; i < VALUES; ++i)
    {
        sum += static_cast<uint64_t>(fn(values[i], static_cast<unsigned int>(i)));
    }
    return sum;
}

//=============================================================================
// report
//=============================================================================

class report
{
public:

    explicit report(vx::test::profiler& prof)
        : m_prof(prof)
    {
        m_out << std::fixed << '\n'
              << std::left << std::setw(26) << "case" << std::right
              << std::setw(10) << "generic" << std::setw(10) << "vx" << std::setw(10) << "flat"
              << std::setw(13) << "vx/generic" << std::setw(10) << "vx/flat" << '\n';
    }

    template <typename Fn>
    void overhead(const std::string& name, Fn fn)
    {
        m_prof.run(name, PASSES, fn, SAMPLES);
        m_out << std::left << std::setw(26) << name << std::right << std::setprecision(2)
              << std::setw(10) << best(name) << '\n';
    }

    template <typename Generic, typename Vx, typename Flat>
    void add(const std::string& name, Generic generic, Vx vx, Flat flat)
    {
        // take turns, so that drift hits all of them about equally
        for (size_t s = 0; s < SAMPLES; ++s)
        {
            m_prof.run(name + " [generic]", PASSES, generic, 1);
            m_prof.run(name + " [vx]", PASSES, vx, 1);
            m_prof.run(name + " [flat]", PASSES, flat, 1);
        }

        const double g = best(name + " [generic]");
        const double v = best(name + " [vx]");
        const double f = best(name + " [flat]");

        row(name, g, v);
        m_out << std::setw(10) << f << std::setw(13) << v / g << std::setw(10) << v / f
              << (is_chain(name) && v / f > 1.15 ? "  <- slower than flat" : "")
              << (v / g > 1.15 ? "  <- slower than generic" : "") << '\n';
    }

    template <typename Generic, typename Vx>
    void add(const std::string& name, Generic generic, Vx vx)
    {
        m_prof.compare(name, PASSES, "generic", generic, "vx", vx, SAMPLES);

        const double g = best(name + " [generic]");
        const double v = best(name + " [vx]");

        row(name, g, v);
        m_out << std::setw(10) << '-' << std::setw(13) << v / g << std::setw(10) << '-'
              << (v / g > 1.15 ? "  <- slower than generic" : "") << '\n';
    }

    void print(std::ostream& out) const
    {
        out << m_out.str() << "Best of " << SAMPLES << " samples, in ns per call, loop included.\n"
            << std::flush;
    }

private:

    static constexpr size_t PASSES = 100;
    static constexpr size_t SAMPLES = 15;

    static bool is_chain(const std::string& name)
    {
        return name.find(" chain") != std::string::npos;
    }

    void row(const std::string& name, double g, double v)
    {
        m_out << std::left << std::setw(26) << name << std::right << std::setprecision(2)
              << std::setw(10) << g << std::setw(10) << v;
    }

    double best(const std::string& name) const
    {
        return m_prof.best(name) / static_cast<double>(VALUES);
    }

    vx::test::profiler& m_prof;
    std::ostringstream m_out;
};

//=============================================================================
// cases
//=============================================================================

// ARGS is (x) or (x, r). VX_ARGS is the same for the public function, which takes
// its rotate count as an int.
#define PROFILE_LAMBDA(BITS, CALL) \
    [](uint##BITS##_t x, unsigned int r) \
    { \
        (void)r; \
        return CALL; \
    }

#define PROFILE(NAME, BITS, DATA, ARGS, VX_ARGS) \
    do \
    { \
        const uint##BITS##_t* const values = (DATA).values; \
        const auto g = PROFILE_LAMBDA(BITS, generic_ops::NAME##_##BITS ARGS); \
        const auto v = PROFILE_LAMBDA(BITS, vx::bit::NAME VX_ARGS); \
        const auto f = PROFILE_LAMBDA(BITS, flat::NAME##_##BITS ARGS); \
        out.add(#NAME " " #BITS " chain", [=](size_t) { return chain(values, g); }, [=](size_t) { return chain(values, v); }, [=](size_t) { return chain(values, f); }); \
        out.add(#NAME " " #BITS " loop", [=](size_t) { return loop(values, g); }, [=](size_t) { return loop(values, v); }, [=](size_t) { return loop(values, f); }); \
    } while (false)

#define PROFILE_NARROW(NAME, BITS, DATA, ARGS, VX_ARGS) \
    do \
    { \
        const uint##BITS##_t* const values = (DATA).values; \
        const auto g = PROFILE_LAMBDA(BITS, generic_ops::NAME##_##BITS ARGS); \
        const auto v = PROFILE_LAMBDA(BITS, vx::bit::NAME VX_ARGS); \
        out.add(#NAME " " #BITS " chain", [=](size_t) { return chain(values, g); }, [=](size_t) { return chain(values, v); }); \
        out.add(#NAME " " #BITS " loop", [=](size_t) { return loop(values, g); }, [=](size_t) { return loop(values, v); }); \
    } while (false)

#define PROFILE_ALL(CASE, BITS, DATA) \
    do \
    { \
        /* overridden directly */ \
        CASE(byteswap, BITS, DATA, (x), (x)); \
        CASE(rotl, BITS, DATA, (x, r), (x, static_cast<int>(r))); \
        CASE(rotr, BITS, DATA, (x, r), (x, static_cast<int>(r))); \
        CASE(popcount, BITS, DATA, (x), (x)); \
        CASE(countl_zero_nz, BITS, DATA, (x), (x)); \
        CASE(countr_zero_nz, BITS, DATA, (x), (x)); \
        CASE(log2_floor_nz, BITS, DATA, (x), (x)); \
        CASE(bit_floor_nz, BITS, DATA, (x), (x)); \
\
        /* generic functions that should pick up an override */ \
        CASE(bit_reverse, BITS, DATA, (x), (x)); \
        CASE(countl_zero, BITS, DATA, (x), (x)); \
        CASE(countr_zero, BITS, DATA, (x), (x)); \
        CASE(bit_width, BITS, DATA, (x), (x)); \
        CASE(bit_floor, BITS, DATA, (x), (x)); \
        CASE(bit_ceil, BITS, DATA, (x), (x)); \
    } while (false)

} // namespace

int main(int argc, char** argv)
{
    const bool narrow = argc > 1 && std::strcmp(argv[1], "--narrow") == 0;

    vx::test::profiler prof;
    if (!prof.start("profile_bit.csv"))
    {
        std::cerr << "could not open profile_bit.csv\n";
        return 1;
    }

    static const data<uint8_t> d8;
    static const data<uint16_t> d16;
    static const data<uint32_t> d32;
    static const data<uint64_t> d64;

    report out(prof);

    out.overhead("(overhead) chain", [](size_t)
        { return chain(d64.values, [](uint64_t x, unsigned int)
              { return x; }); });
    out.overhead("(overhead) loop", [](size_t)
        { return loop(d64.values, [](uint64_t x, unsigned int)
              { return x; }); });

    PROFILE_ALL(PROFILE, 32, d32);
    PROFILE_ALL(PROFILE, 64, d64);

    if (narrow)
    {
        PROFILE_ALL(PROFILE_NARROW, 8, d8);
        PROFILE_ALL(PROFILE_NARROW, 16, d16);
    }

    out.print(std::cout);
    return 0;
}
