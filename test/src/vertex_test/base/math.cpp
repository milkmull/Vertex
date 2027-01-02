#include <climits>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <type_traits>
#include <vector>

#include "vertex/base/bit.hpp"
#include "vertex/base/float.hpp"
#include "vertex/base/math.hpp"
#include "vertex_test/test.hpp"

// Knobs (command line):
//   VX_TEST_MATH_ULPS=N        allowed ulp difference vs std:: in the edge-point comparisons (default 0)
//   VX_TEST_MATH_CONSTEXPR     also evaluate every scenario at compile time, and compare
//                              constexpr results against the runtime path
//   VX_TEST_MATH_CX_ULPS=N     allowed constexpr-vs-runtime difference (default 1)
#ifndef VX_TEST_MATH_ULPS
    #define VX_TEST_MATH_ULPS 0
#endif
#ifndef VX_TEST_MATH_CX_ULPS
    #define VX_TEST_MATH_CX_ULPS 1
#endif

#if defined(_MSC_VER)
    #pragma warning(disable : 4056) // overflow in floating-point constant arithmetic: the overflow tests are deliberate
#endif

namespace {

using namespace vx;
typedef unsigned long long ull;

//=========================================================================
// plumbing (constexpr-friendly: no <cmath>, no bit tricks except float_bits)
//=========================================================================

template <typename T>
const char* tn()
{
    return sizeof(T) == 4 ? "float" : "double";
}

// float value for T == float, double value for T == double
template <typename T>
constexpr T pick(const double f, const double d)
{
    return static_cast<T>(sizeof(T) == 4 ? f : d);
}

template <typename T>
constexpr T abs_(const T x) // not for zero
{
    return x < 0 ? -x : x;
}

// Position on the number line: consecutive floats differ by 1, +0 and -0 are both 0.
template <typename T>
constexpr long long ordered(const T x)
{
    const float_bits<T> b(x);
    const ull mag = static_cast<ull>(b.bits & ~float_traits<T>::sign_bit_mask);
    return b.sign() ? -static_cast<long long>(mag) : static_cast<long long>(mag);
}

// nan matches nan; zeros must have the same sign; infinities must match exactly;
// otherwise the distance in representable values must be <= ulps.
template <typename T>
constexpr bool ulp_close(const T got, const T want, const unsigned ulps)
{
    typedef std::numeric_limits<T> L;
    if (got != got || want != want)
    {
        return got != got && want != want;
    }
    if (got == want)
    {
        return got != 0 || float_bits<T>(got).bits == float_bits<T>(want).bits;
    }
    if (got == L::infinity() || got == -L::infinity() || want == L::infinity() || want == -L::infinity())
    {
        return false;
    }
    const long long a = ordered(got);
    const long long b = ordered(want);
    const ull d = a >= b ? static_cast<ull>(a) - static_cast<ull>(b) : static_cast<ull>(b) - static_cast<ull>(a);
    return d <= ulps;
}

template <typename T>
constexpr T next_up(const T x)
{
    typedef std::numeric_limits<T> L;
    if (x != x || x == L::infinity())
    {
        return x;
    }
    if (x == 0)
    {
        return L::denorm_min();
    }
    float_bits<T> b(x);
    b.bits = x > 0 ? b.bits + 1 : b.bits - 1;
    return bit::bit_cast<T>(b.bits);
}

template <typename T>
constexpr T next_down(const T x)
{
    return -next_up(-x);
}

//=========================================================================
// check macros: a failing scenario returns the line number of the failing check.
// Under constant evaluation the report call is not constexpr, so a failure shows
// up as a compile error pointing at that line.
//=========================================================================

template <typename T>
void report(const char* expr, const int line, const T got, const T want)
{
    VX_MESSAGE("  line %d: %s -> got %.17g (%a), want %.17g (%a)", line, expr, static_cast<double>(got),
        static_cast<double>(got), static_cast<double>(want), static_cast<double>(want));
}

inline void report_cond(const char* expr, const int line)
{
    VX_MESSAGE("  line %d: %s is false", line, expr);
}

#define T_NEAR(got, want, ulps) \
    do \
    { \
        const T g_ = (got); \
        const T w_ = static_cast<T>(want); \
        if (!ulp_close<T>(g_, w_, (ulps))) \
        { \
            report<T>(#got, __LINE__, g_, w_); \
            return __LINE__; \
        } \
    } while (0)

#define T_NAN(expr) \
    do \
    { \
        const T g_ = (expr); \
        if (g_ == g_) \
        { \
            report<T>(#expr " (expected nan)", __LINE__, g_, nan); \
            return __LINE__; \
        } \
    } while (0)

#define T_TRUE(...) \
    do \
    { \
        if (!(__VA_ARGS__)) \
        { \
            report_cond(#__VA_ARGS__, __LINE__); \
            return __LINE__; \
        } \
    } while (0)

#define T_CONSTS \
    typedef std::numeric_limits<T> L; \
    const T inf = L::infinity(); \
    const T nan = L::quiet_NaN(); \
    const T zero = T(0); \
    const T nzero = -T(0); \
    const T one = T(1); \
    const T two = T(2); \
    const T tmax = L::max(); \
    const T tmin = L::min(); \
    const T dmin = L::denorm_min(); \
    const T eps = L::epsilon(); \
    const T pi = static_cast<T>(3.14159265358979323846264338327950288); \
    const T hp = pi / 2; \
    const T sqrt2 = static_cast<T>(1.4142135623730951); \
    const T ln2 = static_cast<T>(0.6931471805599453); \
    (void)inf; \
    (void)nan; \
    (void)zero; \
    (void)nzero; \
    (void)one; \
    (void)two; \
    (void)tmax; \
    (void)tmin; \
    (void)dmin; \
    (void)eps; \
    (void)pi; \
    (void)hp; \
    (void)sqrt2; \
    (void)ln2

template <typename T>
void run(const char* name, int (*fn)())
{
    const int r = fn();
    if (r != 0)
    {
        VX_MESSAGE("  %s<%s> failed at line %d", name, tn<T>(), r);
    }
    VX_CHECK(r == 0);
}

#define T_RUN(fn) \
    do \
    { \
        run<float>(#fn, fn<float>); \
        run<double>(#fn, fn<double>); \
    } while (0)

#if defined(VX_TEST_MATH_CONSTEXPR)
    #define T_CX(fn) \
        VX_STATIC_CHECK(fn<float>() == 0); \
        VX_STATIC_CHECK(fn<double>() == 0)
#else
    #define T_CX(fn) static_assert(true, "")
#endif

//=========================================================================
// TIER 1: sin / cos / tan
//=========================================================================

template <typename T>
constexpr int trig_special()
{
    T_CONSTS;
    const T tiny = pick<T>(1e-4, 1e-9); // below this, sin/tan are the identity and cos is 1

    T_NEAR(math::sin(zero), zero, 0);
    T_NEAR(math::sin(nzero), nzero, 0);
    T_NEAR(math::tan(zero), zero, 0);
    T_NEAR(math::tan(nzero), nzero, 0);
    T_NEAR(math::cos(zero), one, 0);
    T_NEAR(math::cos(nzero), one, 0);

    T_NAN(math::sin(inf));
    T_NAN(math::sin(-inf));
    T_NAN(math::sin(nan));
    T_NAN(math::cos(inf));
    T_NAN(math::cos(-inf));
    T_NAN(math::cos(nan));
    T_NAN(math::tan(inf));
    T_NAN(math::tan(-inf));
    T_NAN(math::tan(nan));

    // denormals and the smallest normal
    T_NEAR(math::sin(dmin), dmin, 0);
    T_NEAR(math::sin(-dmin), -dmin, 0);
    T_NEAR(math::sin(tmin), tmin, 0);
    T_NEAR(math::sin(-tmin), -tmin, 0);
    T_NEAR(math::tan(dmin), dmin, 0);
    T_NEAR(math::tan(-dmin), -dmin, 0);
    T_NEAR(math::tan(tmin), tmin, 0);
    T_NEAR(math::cos(dmin), one, 0);
    T_NEAR(math::cos(-dmin), one, 0);
    T_NEAR(math::cos(tmin), one, 0);

    // small-angle region
    T_NEAR(math::sin(tiny), tiny, 0);
    T_NEAR(math::sin(-tiny), -tiny, 0);
    T_NEAR(math::tan(tiny), tiny, 0);
    T_NEAR(math::tan(-tiny), -tiny, 0);
    T_NEAR(math::cos(tiny), one, 0);
    T_NEAR(math::cos(-tiny), one, 0);

    // just above it the cubic / quadratic terms are visible
    const T bigger = pick<T>(1e-3, 1e-7);
    T_TRUE(math::sin(bigger) < bigger);
    T_TRUE(math::tan(bigger) > bigger);
    T_TRUE(math::cos(bigger) < one);
    return 0;
}

template <typename T>
constexpr int trig_landmarks()
{
    T_CONSTS;

    // multiples of the *rounded* pi: the exact results are the rounding error of pi
    const T sin_pi = pick<T>(-8.74227765734758e-8, 1.2246467991473532e-16);
    T_NEAR(math::sin(pi), sin_pi, 1);
    T_NEAR(math::sin(-pi), -sin_pi, 1);
    T_NEAR(math::cos(pi), -one, 0);
    T_NEAR(math::sin(hp), one, 0);
    T_NEAR(math::cos(hp), pick<T>(-4.37113882867379e-8, 6.123233995736766e-17), 1);
    T_NEAR(math::sin(2 * pi), pick<T>(1.748455531469516e-7, -2.4492935982947064e-16), 1);
    T_NEAR(math::cos(2 * pi), one, 0);
    T_NEAR(math::tan(pi), pick<T>(8.74227765734758e-8, -1.2246467991473532e-16), 1);
    T_NEAR(math::tan(hp), pick<T>(-22877332.0, 1.633123935319537e16), 1);

    if (sizeof(T) == 8)
    {
        T_NEAR(math::sin(pi / 6), 0.49999999999999994, 1);
        T_NEAR(math::cos(pi / 3), 0.5000000000000001, 1);
        T_NEAR(math::sin(pi / 4), 0.7071067811865475, 1);
        T_NEAR(math::cos(pi / 4), 0.7071067811865476, 1);
        T_NEAR(math::tan(pi / 4), 0.9999999999999999, 1);

        // far beyond any fast reduction: 1e22 needs ~70 bits of pi
        T_NEAR(math::sin(static_cast<T>(1e22)), -0.8522008497671888, 1);
        T_NEAR(math::cos(static_cast<T>(1e22)), 0.5232147853951389, 1);

        // Kahan's worst case: cos is ~1e-19 because x is almost an odd multiple of pi/2
        T k = static_cast<T>(6381956970095103.0);
        for (int i = 0; i < 797; ++i)
        {
            k *= 2;
        }
        // Kahan's worst case: libm reduction accuracy varies (glibc is off by a few ulps here)
        T_NEAR(math::cos(k), -4.687165924254627e-19, 8);
    }
    return 0;
}

template <typename T>
constexpr int trig_orderings()
{
    T_CONSTS;

    // the sign of sin changes at pi, and cos at pi/2: adjacent floats must order correctly
    T_TRUE(math::sin(next_down(pi)) > math::sin(pi));
    T_TRUE(math::sin(pi) > math::sin(next_up(pi)));
    T_TRUE(math::cos(next_down(hp)) > math::cos(hp));
    T_TRUE(math::cos(hp) > math::cos(next_up(hp)));

    // tan's pole: huge, finite, opposite signs on both sides
    const T big = pick<T>(1e6, 1e15);
    const T below = math::tan(next_down(hp));
    const T above = math::tan(next_up(hp));
    T_TRUE(below > big && below < inf);
    T_TRUE(above < -big && above > -inf);

    // odd / even symmetry, bit for bit
    const T xs[] = { T(0.1), T(0.5), one, T(3), T(100), T(12345.678), T(1e10), tmax };
    for (int i = 0; i < 8; ++i)
    {
        const T x = xs[i];
        T_NEAR(math::sin(-x), -math::sin(x), 0);
        T_NEAR(math::tan(-x), -math::tan(x), 0);
        T_NEAR(math::cos(-x), math::cos(x), 0);
    }
    return 0;
}

// Every power of two (the classic argument-reduction stress): bounded, symmetric, sin^2+cos^2 == 1.
template <typename T>
constexpr int trig_large()
{
    T_CONSTS;
    T x = one;
    for (int k = 0; k < L::max_exponent; ++k)
    {
        const T s = math::sin(x), c = math::cos(x), t = math::tan(x);
        T_TRUE(s <= one && s >= -one);
        T_TRUE(c <= one && c >= -one);
        T_TRUE(t == t && t < inf && t > -inf);
        T_TRUE(abs_(s * s + c * c - one) <= 8 * eps);
        T_NEAR(math::sin(-x), -s, 0);
        T_NEAR(math::cos(-x), c, 0);
        if (c != 0)
        {
            T_TRUE(abs_(t - s / c) <= 8 * eps * abs_(t) + dmin);
        }
        if (k + 1 < L::max_exponent)
        {
            x *= 2;
        }
    }
    return 0;
}

//=========================================================================
// TIER 1: asin / acos / atan / atan2
//=========================================================================

template <typename T>
constexpr int asin_acos_edges()
{
    T_CONSTS;
    const T tiny = pick<T>(1e-4, 1e-9);
    const T just_below_one = next_down(one);
    const T just_above_one = next_up(one);

    T_NEAR(math::asin(zero), zero, 0);
    T_NEAR(math::asin(nzero), nzero, 0);
    T_NEAR(math::asin(one), hp, 0);
    T_NEAR(math::asin(-one), -hp, 0);
    T_NAN(math::asin(just_above_one));
    T_NAN(math::asin(-just_above_one));
    T_NAN(math::asin(two));
    T_NAN(math::asin(inf));
    T_NAN(math::asin(-inf));
    T_NAN(math::asin(nan));
    T_NEAR(math::asin(dmin), dmin, 0);
    T_NEAR(math::asin(-tmin), -tmin, 0);
    T_NEAR(math::asin(tiny), tiny, 0);
    T_NEAR(math::asin(T(0.5)), 0.5235987755982988, 1);
    T_NEAR(math::asin(T(-0.5)), -0.5235987755982988, 1);
    T_TRUE(math::asin(just_below_one) < hp);

    T_NEAR(math::acos(one), zero, 0); // +0
    T_NEAR(math::acos(-one), pi, 0);
    T_NEAR(math::acos(zero), hp, 0);
    T_NEAR(math::acos(nzero), hp, 0);
    T_NAN(math::acos(just_above_one));
    T_NAN(math::acos(-just_above_one));
    T_NAN(math::acos(inf));
    T_NAN(math::acos(nan));
    T_NEAR(math::acos(dmin), hp, 0);
    T_NEAR(math::acos(T(0.5)), 1.0471975511965976, 1);
    T_NEAR(math::acos(T(-0.5)), 2.0943951023931953, 1);

    // accuracy next to 1: acos(1 - d) ~ sqrt(2d). A naive pi/2 - asin(x) loses everything here.
    T_NEAR(math::acos(just_below_one), pick<T>(3.452669830012e-4, 1.4901161193847656e-8), 1);

    // acos(-x) + acos(x) == pi
    const T xs[] = { T(0.1), T(0.5), T(0.9), T(0.999), just_below_one, tiny };
    for (int i = 0; i < 6; ++i)
    {
        T_TRUE(abs_(math::acos(-xs[i]) + math::acos(xs[i]) - pi) <= 8 * eps);
        T_NEAR(math::asin(-xs[i]), -math::asin(xs[i]), 0);
    }
    return 0;
}

template <typename T>
constexpr int atan_edges()
{
    T_CONSTS;
    const T tiny = pick<T>(1e-4, 1e-9);

    T_NEAR(math::atan(zero), zero, 0);
    T_NEAR(math::atan(nzero), nzero, 0);
    T_NEAR(math::atan(inf), hp, 0);
    T_NEAR(math::atan(-inf), -hp, 0);
    T_NAN(math::atan(nan));
    T_NEAR(math::atan(tmax), hp, 0);
    T_NEAR(math::atan(-tmax), -hp, 0);
    T_NEAR(math::atan(dmin), dmin, 0);
    T_NEAR(math::atan(-tmin), -tmin, 0);
    T_NEAR(math::atan(tiny), tiny, 0);
    T_NEAR(math::atan(one), hp / 2, 0);
    T_NEAR(math::atan(-one), -hp / 2, 0);

    // atan(x) + atan(1/x) == pi/2
    const T xs[] = { two, T(3), T(10), T(100) };
    for (int i = 0; i < 4; ++i)
    {
        T_TRUE(abs_(math::atan(xs[i]) + math::atan(one / xs[i]) - hp) <= 4 * eps);
    }
    return 0;
}

template <typename T>
constexpr int atan2_edges()
{
    T_CONSTS;
    const T q = hp / 2;                                         // pi/4
    const T tq = pick<T>(2.356194490192345, 2.356194490192345); // 3pi/4

    // C99 Annex F, signed zeros
    T_NEAR(math::atan2(zero, zero), zero, 0);
    T_NEAR(math::atan2(nzero, zero), nzero, 0);
    T_NEAR(math::atan2(zero, nzero), pi, 0);
    T_NEAR(math::atan2(nzero, nzero), -pi, 0);
    T_NEAR(math::atan2(one, zero), hp, 0);
    T_NEAR(math::atan2(-one, zero), -hp, 0);
    T_NEAR(math::atan2(one, nzero), hp, 0);
    T_NEAR(math::atan2(-one, nzero), -hp, 0);
    T_NEAR(math::atan2(zero, one), zero, 0);
    T_NEAR(math::atan2(nzero, one), nzero, 0);
    T_NEAR(math::atan2(zero, -one), pi, 0);
    T_NEAR(math::atan2(nzero, -one), -pi, 0);

    // infinities
    T_NEAR(math::atan2(one, inf), zero, 0);
    T_NEAR(math::atan2(-one, inf), nzero, 0);
    T_NEAR(math::atan2(one, -inf), pi, 0);
    T_NEAR(math::atan2(-one, -inf), -pi, 0);
    T_NEAR(math::atan2(inf, one), hp, 0);
    T_NEAR(math::atan2(-inf, one), -hp, 0);
    T_NEAR(math::atan2(inf, -one), hp, 0);
    T_NEAR(math::atan2(inf, inf), q, 0);
    T_NEAR(math::atan2(-inf, inf), -q, 0);
    T_NEAR(math::atan2(inf, -inf), tq, 1);
    T_NEAR(math::atan2(-inf, -inf), -tq, 1);

    // nan
    T_NAN(math::atan2(nan, one));
    T_NAN(math::atan2(one, nan));
    T_NAN(math::atan2(nan, nan));
    T_NAN(math::atan2(nan, zero));
    T_NAN(math::atan2(zero, nan));

    // extreme ratios
    T_NEAR(math::atan2(dmin, tmax), zero, 0); // underflow
    T_NEAR(math::atan2(-dmin, tmax), nzero, 0);
    T_NEAR(math::atan2(tmax, dmin), hp, 0);
    T_NEAR(math::atan2(dmin, one), dmin, 0);
    T_NEAR(math::atan2(one, dmin), hp, 0);
    T_NEAR(math::atan2(tmax, tmax), q, 0);
    T_NEAR(math::atan2(-tmax, tmax), -q, 0);
    T_NEAR(math::atan2(tmax, -tmax), tq, 1);
    T_NEAR(math::atan2(dmin, -tmax), pi, 0);
    T_NEAR(math::atan2(-dmin, -tmax), -pi, 0);
    T_NEAR(math::atan2(tmin, tmin), q, 0);

    // reflections
    const T ys[] = { T(0.001), T(0.5), one, T(3), T(1000) };
    for (int i = 0; i < 5; ++i)
    {
        for (int j = 0; j < 5; ++j)
        {
            const T y = ys[i], x = ys[j];
            const T a = math::atan2(y, x);
            T_NEAR(math::atan2(-y, x), -a, 0);
            T_TRUE(abs_(math::atan2(y, -x) - (pi - a)) <= 4 * eps);
            T_TRUE(a > 0 && a < hp);
        }
    }
    return 0;
}

//=========================================================================
// TIER 1: exp / exp2 / expm1 / log / log2 / log10 / log1p
//=========================================================================

template <typename T>
constexpr int exp_edges()
{
    T_CONSTS;
    const T tiny2 = pick<T>(1e-8, 1e-17);

    T_NEAR(math::exp(zero), one, 0);
    T_NEAR(math::exp(nzero), one, 0);
    T_NEAR(math::exp(-inf), zero, 0);
    T_NEAR(math::exp(inf), inf, 0);
    T_NAN(math::exp(nan));
    T_NEAR(math::exp(one), 2.718281828459045, 1);
    T_NEAR(math::exp(-one), 0.36787944117144233, 1);
    T_NEAR(math::exp(T(10)), 22026.465794806718, 1);
    T_NEAR(math::exp(dmin), one, 0);
    T_NEAR(math::exp(-dmin), one, 0);
    T_NEAR(math::exp(tmin), one, 0);
    T_NEAR(math::exp(eps), one + eps, 0);
    T_NEAR(math::exp(-eps / 2), one - eps / 2, 0);

    // overflow threshold: finite just below ln(max), inf just above
    const T near_max = math::exp(pick<T>(88.7, 709.7));
    T_TRUE(near_max > pick<T>(3e38, 1.6e308) && near_max < inf);
    T_NEAR(math::exp(pick<T>(88.8, 709.8)), inf, 0);
    T_NEAR(math::exp(tmax), inf, 0);

    // gradual underflow: normal, then denormal, then dmin, then 0
    T_TRUE(math::exp(pick<T>(-87.0, -708.0)) >= tmin);
    const T denorm = math::exp(pick<T>(-88.0, -709.0));
    T_TRUE(denorm > zero && denorm < tmin);
    T_NEAR(math::exp(pick<T>(-103.0, -745.0)), dmin, 0);
    T_NEAR(math::exp(pick<T>(-104.0, -746.0)), zero, 0);
    T_NEAR(math::exp(-tmax), zero, 0);

    // exp2: exact on integers, all the way into the denormals
    T_NEAR(math::exp2(zero), one, 0);
    T_NEAR(math::exp2(nzero), one, 0);
    T_NEAR(math::exp2(-inf), zero, 0);
    T_NEAR(math::exp2(inf), inf, 0);
    T_NAN(math::exp2(nan));
    T_NEAR(math::exp2(dmin), one, 0);
    T_NEAR(math::exp2(T(0.5)), 1.4142135623730951, 1);
    T_NEAR(math::exp2(T(-0.5)), 0.7071067811865476, 1);
    T_NEAR(math::exp2(static_cast<T>(L::max_exponent)), inf, 0);
    T_TRUE(math::exp2(static_cast<T>(L::max_exponent) - T(0.5)) < inf);
    T_NEAR(math::exp2(static_cast<T>(L::min_exponent - L::digits - 2)), zero, 0); // a quarter of dmin
    T_NEAR(math::exp2(tmax), inf, 0);
    T_NEAR(math::exp2(-tmax), zero, 0);

    T up = one;
    for (int k = 0; k < L::max_exponent; ++k)
    {
        T_NEAR(math::exp2(static_cast<T>(k)), up, 0);
        if (k + 1 < L::max_exponent)
        {
            up *= 2;
        }
    }
    T down = one;
    for (int k = 0; k >= L::min_exponent - L::digits; --k)
    {
        T_NEAR(math::exp2(static_cast<T>(k)), down, 0);
        if (k > L::min_exponent - L::digits)
        {
            down *= T(0.5);
        }
    }

    // expm1
    T_NEAR(math::expm1(zero), zero, 0);
    T_NEAR(math::expm1(nzero), nzero, 0);
    T_NEAR(math::expm1(-inf), -one, 0);
    T_NEAR(math::expm1(inf), inf, 0);
    T_NAN(math::expm1(nan));
    T_NEAR(math::expm1(dmin), dmin, 0);
    T_NEAR(math::expm1(-dmin), -dmin, 0);
    T_NEAR(math::expm1(tmin), tmin, 0);
    T_NEAR(math::expm1(tiny2), tiny2, 0);
    T_NEAR(math::expm1(-tiny2), -tiny2, 0);
    T_NEAR(math::expm1(one), 1.718281828459045, 1);
    T_NEAR(math::expm1(pick<T>(-30.0, -60.0)), -one, 0);
    T_NEAR(math::expm1(-tmax), -one, 0);
    T_NEAR(math::expm1(tmax), inf, 0);
    T_NEAR(math::expm1(pick<T>(88.8, 709.8)), inf, 0);

    // cancellation: exp(x) - 1 would lose every digit here
    const T x = static_cast<T>(1e-5);
    T_NEAR(math::expm1(x), x + x * x / 2 + x * x * x / 6 + x * x * x * x / 24, 2);
    return 0;
}

template <typename T>
constexpr int log_edges()
{
    T_CONSTS;
    const T tiny2 = pick<T>(1e-8, 1e-17);

    // log
    T_NEAR(math::log(one), zero, 0); // +0
    T_NEAR(math::log(zero), -inf, 0);
    T_NEAR(math::log(nzero), -inf, 0);
    T_NEAR(math::log(inf), inf, 0);
    T_NAN(math::log(-one));
    T_NAN(math::log(-dmin));
    T_NAN(math::log(-inf));
    T_NAN(math::log(nan));
    T_NEAR(math::log(two), 0.6931471805599453, 1);
    T_NEAR(math::log(T(10)), 2.302585092994046, 1);
    T_NEAR(math::log(dmin), pick<T>(-103.27892990343185, -744.4400719213812), 1);
    T_NEAR(math::log(tmin), pick<T>(-87.33654475055311, -708.3964185322641), 1);
    T_NEAR(math::log(tmax), pick<T>(88.72283905206835, 709.782712893384), 1);
    T_NEAR(math::log(next_down(one)), -eps / 2, 1); // -d: tests accuracy near 1
    T_NEAR(math::log(next_up(one)), eps, 1);
    T_TRUE(math::log(next_down(one)) < zero);
    T_TRUE(math::log(next_up(one)) > zero);
    if (sizeof(T) == 8)
    {
        T_NEAR(math::log(static_cast<T>(2.718281828459045)), one, 0);
    }

    // log2: exact for every power of two, denormals included
    T_NEAR(math::log2(one), zero, 0);
    T_NEAR(math::log2(zero), -inf, 0);
    T_NEAR(math::log2(nzero), -inf, 0);
    T_NEAR(math::log2(inf), inf, 0);
    T_NAN(math::log2(-one));
    T_NAN(math::log2(-inf));
    T_NAN(math::log2(nan));
    T_NEAR(math::log2(T(3)), 1.584962500721156, 1);
    T_NEAR(math::log2(tmax), pick<T>(128.0, 1024.0), 0);
    T_NEAR(math::log2(tmin), static_cast<T>(L::min_exponent - 1), 0);
    T_TRUE(math::log2(next_down(one)) < zero);

    T up = one;
    for (int k = 0; k < L::max_exponent; ++k)
    {
        T_NEAR(math::log2(up), static_cast<T>(k), 0);
        if (k + 1 < L::max_exponent)
        {
            up *= 2;
        }
    }
    T down = one;
    for (int k = 0; k >= L::min_exponent - L::digits; --k)
    {
        T_NEAR(math::log2(down), static_cast<T>(k), 0);
        if (k > L::min_exponent - L::digits)
        {
            down *= T(0.5);
        }
    }

    // log10: exact for powers of ten
    T_NEAR(math::log10(one), zero, 0);
    T_NEAR(math::log10(zero), -inf, 0);
    T_NEAR(math::log10(nzero), -inf, 0);
    T_NEAR(math::log10(inf), inf, 0);
    T_NAN(math::log10(-one));
    T_NAN(math::log10(nan));
    T_NEAR(math::log10(two), 0.3010299956639812, 1);
    T_NEAR(math::log10(T(0.1)), -one, 1);
    T_NEAR(math::log10(tmax), pick<T>(38.53183944498959, 308.2547155599167), 1);
    T_TRUE(math::log10(dmin) < math::log10(tmin));
    T p10 = one;
    for (int k = 0; k <= pick<int>(10, 22); ++k)
    {
        T_NEAR(math::log10(p10), static_cast<T>(k), 0);
        p10 *= 10;
    }

    // log1p
    T_NEAR(math::log1p(zero), zero, 0);
    T_NEAR(math::log1p(nzero), nzero, 0);
    T_NEAR(math::log1p(-one), -inf, 0);
    T_NEAR(math::log1p(inf), inf, 0);
    T_NAN(math::log1p(-two));
    T_NAN(math::log1p(next_down(-one)));
    T_NAN(math::log1p(-inf));
    T_NAN(math::log1p(nan));
    T_NEAR(math::log1p(dmin), dmin, 0);
    T_NEAR(math::log1p(-dmin), -dmin, 0);
    T_NEAR(math::log1p(tiny2), tiny2, 0);
    T_NEAR(math::log1p(-tiny2), -tiny2, 0);
    T_NEAR(math::log1p(eps), eps, 1);
    T_NEAR(math::log1p(one), 0.6931471805599453, 1);
    T_NEAR(math::log1p(T(-0.5)), -0.6931471805599453, 1);
    T_NEAR(math::log1p(next_up(-one)), pick<T>(-16.63553233343869, -36.7368005696771), 1); // 1 + x == 2^-24 / 2^-53
    T_NEAR(math::log1p(tmax), pick<T>(88.72283905206835, 709.782712893384), 1);
    T_NEAR(math::log1p(T(1e-5)), static_cast<T>(1e-5) - static_cast<T>(1e-5) * static_cast<T>(1e-5) / 2 + static_cast<T>(1e-5) * static_cast<T>(1e-5) * static_cast<T>(1e-5) / 3, 2);
    return 0;
}

//=========================================================================
// TIER 1: pow
//=========================================================================

template <typename T>
constexpr int pow_special()
{
    T_CONSTS;
    const T bigodd = pick<T>(16777215.0, 9007199254740991.0); // largest odd integer
    const T bigeven = pick<T>(16777216.0, 9007199254740992.0);
    const T huge = pick<T>(1e30, 1e300); // an even integer

    // anything to the +-0 power, and 1 to anything, is 1
    const T bases[] = { zero, nzero, one, two, -two, inf, -inf, nan, dmin, tmax };
    for (int i = 0; i < 10; ++i)
    {
        T_NEAR(math::pow(bases[i], zero), one, 0);
        T_NEAR(math::pow(bases[i], nzero), one, 0);
    }
    const T exps[] = { zero, nzero, T(0.5), T(-3), two, inf, -inf, nan, tmax, -tmax, dmin };
    for (int i = 0; i < 11; ++i)
    {
        T_NEAR(math::pow(one, exps[i]), one, 0);
    }
    T_NEAR(math::pow(-one, inf), one, 0);
    T_NEAR(math::pow(-one, -inf), one, 0);

    // zero base
    T_NEAR(math::pow(zero, T(-1)), inf, 0);
    T_NEAR(math::pow(nzero, T(-1)), -inf, 0);
    T_NEAR(math::pow(zero, T(-2)), inf, 0);
    T_NEAR(math::pow(nzero, T(-2)), inf, 0);
    T_NEAR(math::pow(nzero, T(-0.5)), inf, 0);
    T_NEAR(math::pow(nzero, -bigodd), -inf, 0);
    T_NEAR(math::pow(nzero, -huge), inf, 0);
    T_NEAR(math::pow(zero, T(3)), zero, 0);
    T_NEAR(math::pow(nzero, T(3)), nzero, 0);
    T_NEAR(math::pow(nzero, two), zero, 0);
    T_NEAR(math::pow(nzero, T(0.5)), zero, 0);
    T_NEAR(math::pow(nzero, bigodd), nzero, 0);
    T_NEAR(math::pow(nzero, huge), zero, 0);
    T_NEAR(math::pow(zero, -inf), inf, 0);
    T_NEAR(math::pow(nzero, -inf), inf, 0);
    T_NEAR(math::pow(zero, inf), zero, 0);
    T_NEAR(math::pow(nzero, inf), zero, 0);

    // negative base
    T_NAN(math::pow(T(-8), T(1) / 3));
    T_NAN(math::pow(-two, T(0.5)));
    T_NAN(math::pow(-dmin, T(0.5)));
    T_NEAR(math::pow(-two, T(3)), T(-8), 0);
    T_NEAR(math::pow(-two, two), T(4), 0);
    T_NEAR(math::pow(-two, T(-3)), T(-0.125), 0);
    T_NEAR(math::pow(-one, bigodd), -one, 0);
    T_NEAR(math::pow(-one, bigeven), one, 0);
    T_NEAR(math::pow(-one, huge), one, 0);
    T_NEAR(math::pow(-one, tmax), one, 0);
    T_NEAR(math::pow(-two, huge), inf, 0);
    T_NEAR(math::pow(T(-0.5), huge), zero, 0);
    T_NEAR(math::pow(-two, -huge), zero, 0);

    // infinite base
    T_NEAR(math::pow(inf, T(-1)), zero, 0);
    T_NEAR(math::pow(inf, dmin), inf, 0);
    T_NEAR(math::pow(inf, one), inf, 0);
    T_NEAR(math::pow(-inf, T(3)), -inf, 0);
    T_NEAR(math::pow(-inf, two), inf, 0);
    T_NEAR(math::pow(-inf, T(0.5)), inf, 0);
    T_NEAR(math::pow(-inf, T(-3)), nzero, 0);
    T_NEAR(math::pow(-inf, T(-2)), zero, 0);
    T_NEAR(math::pow(-inf, T(-0.5)), zero, 0);

    // infinite exponent
    T_NEAR(math::pow(two, inf), inf, 0);
    T_NEAR(math::pow(T(0.5), inf), zero, 0);
    T_NEAR(math::pow(two, -inf), zero, 0);
    T_NEAR(math::pow(T(0.5), -inf), inf, 0);
    T_NEAR(math::pow(-two, inf), inf, 0);
    T_NEAR(math::pow(T(-0.5), inf), zero, 0);

    // nan
    T_NAN(math::pow(two, nan));
    T_NAN(math::pow(nan, two));
    T_NAN(math::pow(nan, nan));

    // overflow / underflow
    T_NEAR(math::pow(T(10), pick<T>(39.0, 309.0)), inf, 0);
    T_NEAR(math::pow(T(10), pick<T>(-46.0, -324.0)), zero, 0);
    // 10^-45 (float) is 0.71 * denorm_min and 10^-323 (double) is 2 * denorm_min.
    // UCRT's float pow returns 0 for the first, which is within 1 ulp, so only require "tiny and non-negative".
    const T d = math::pow(T(10), pick<T>(-45.0, -323.0));
    T_TRUE(d >= zero && d <= 2 * dmin);
    T_NEAR(math::pow(tmax, one), tmax, 0);
    T_NEAR(math::pow(tmax, two), inf, 0);
    T_NEAR(math::pow(dmin, one), dmin, 0);
    T_NEAR(math::pow(dmin, T(-1)), inf, 0);
    T_NEAR(math::pow(tmin, T(-1)) * tmin, one, 0);
    T_NEAR(math::pow(T(4), T(0.5)), two, 0);
    T_NEAR(math::pow(two, T(-1)), T(0.5), 0);
    return 0;
}

// pow must be exact whenever the result is representable
template <typename T>
constexpr int pow_exact()
{
    T_CONSTS;
    T p2 = one;
    for (int k = 0; k < L::max_exponent; ++k)
    {
        T_NEAR(math::pow(two, static_cast<T>(k)), p2, 0);
        if (k + 1 < L::max_exponent)
        {
            p2 *= 2;
        }
    }
    p2 = one;
    for (int k = 0; k >= L::min_exponent - L::digits; --k)
    {
        T_NEAR(math::pow(two, static_cast<T>(k)), p2, 0);
        if (k > L::min_exponent - L::digits)
        {
            p2 *= T(0.5);
        }
    }

    T p10 = one;
    for (int k = 0; k <= pick<int>(10, 22); ++k)
    {
        T_NEAR(math::pow(T(10), static_cast<T>(k)), p10, 0);
        p10 *= 10;
    }
    T p3 = one;
    for (int k = 0; k <= pick<int>(15, 33); ++k)
    {
        T_NEAR(math::pow(T(3), static_cast<T>(k)), p3, 0);
        p3 *= 3;
    }

    // alternating signs for a negative base
    T neg = one;
    for (int k = 0; k <= 20; ++k)
    {
        T_NEAR(math::pow(T(-2), static_cast<T>(k)), neg, 0);
        neg *= -2;
    }

    // square, sqrt and reciprocal on edge values
    const T xs[] = { T(0.5), one, T(1.5), T(3), T(12), tmin, next_up(one), next_down(one) };
    for (int i = 0; i < 8; ++i)
    {
        T_NEAR(math::pow(xs[i], one), xs[i], 0);
        T_NEAR(math::pow(xs[i], zero), one, 0);
    }
    T_NEAR(math::pow(T(1.5), two), T(2.25), 0);
    T_NEAR(math::pow(T(1.5), T(-1)), one / T(1.5), 0);
    return 0;
}

//=========================================================================
// TIER 1: hyperbolic
//=========================================================================

template <typename T>
constexpr int hyperbolic_edges()
{
    T_CONSTS;
    const T tiny = pick<T>(1e-4, 1e-9);

    // sinh / cosh / tanh
    T_NEAR(math::sinh(zero), zero, 0);
    T_NEAR(math::sinh(nzero), nzero, 0);
    T_NEAR(math::sinh(inf), inf, 0);
    T_NEAR(math::sinh(-inf), -inf, 0);
    T_NAN(math::sinh(nan));
    T_NEAR(math::cosh(zero), one, 0);
    T_NEAR(math::cosh(nzero), one, 0);
    T_NEAR(math::cosh(inf), inf, 0);
    T_NEAR(math::cosh(-inf), inf, 0);
    T_NAN(math::cosh(nan));
    T_NEAR(math::tanh(zero), zero, 0);
    T_NEAR(math::tanh(nzero), nzero, 0);
    T_NEAR(math::tanh(inf), one, 0);
    T_NEAR(math::tanh(-inf), -one, 0);
    T_NAN(math::tanh(nan));

    T_NEAR(math::sinh(dmin), dmin, 0);
    T_NEAR(math::sinh(-tmin), -tmin, 0);
    T_NEAR(math::tanh(dmin), dmin, 0);
    T_NEAR(math::tanh(-tmin), -tmin, 0);
    T_NEAR(math::cosh(dmin), one, 0);
    T_NEAR(math::sinh(tiny), tiny, 0);
    T_NEAR(math::tanh(tiny), tiny, 1);
    T_NEAR(math::cosh(tiny), one, 0);

    T_NEAR(math::tanh(T(0.5)), 0.46211715726000974, 1);
    T_NEAR(math::tanh(one), 0.7615941559557649, 1);
    T_NEAR(math::tanh(pick<T>(10.0, 20.0)), one, 0);
    T_NEAR(math::tanh(-pick<T>(10.0, 20.0)), -one, 0);
    T_NEAR(math::tanh(tmax), one, 0);
    T_NEAR(math::sinh(T(0.5)), 0.5210953054937474, 1);
    T_NEAR(math::cosh(T(0.5)), 1.1276259652063807, 1);

    // sinh/cosh stay finite past ln(max) (naive (e^x - e^-x)/2 overflows there), until ln(2*max)
    const T fin = pick<T>(89.41, 710.47);
    T_TRUE(math::sinh(fin) > pick<T>(3e38, 1.7e308) && math::sinh(fin) < inf);
    T_TRUE(math::cosh(fin) > pick<T>(3e38, 1.7e308) && math::cosh(fin) < inf);
    T_TRUE(math::sinh(-fin) < -pick<T>(3e38, 1.7e308) && math::sinh(-fin) > -inf);
    T_NEAR(math::sinh(pick<T>(89.42, 710.48)), inf, 0);
    T_NEAR(math::cosh(pick<T>(89.42, 710.48)), inf, 0);
    T_NEAR(math::sinh(-pick<T>(89.42, 710.48)), -inf, 0);
    T_NEAR(math::sinh(tmax), inf, 0);
    T_NEAR(math::cosh(-tmax), inf, 0);

    // asinh
    T_NEAR(math::asinh(zero), zero, 0);
    T_NEAR(math::asinh(nzero), nzero, 0);
    T_NEAR(math::asinh(inf), inf, 0);
    T_NEAR(math::asinh(-inf), -inf, 0);
    T_NAN(math::asinh(nan));
    T_NEAR(math::asinh(dmin), dmin, 0);
    T_NEAR(math::asinh(-tmin), -tmin, 0);
    T_NEAR(math::asinh(tiny), tiny, 0);
    T_NEAR(math::asinh(T(0.5)), 0.48121182505960347, 1);
    // x*x would overflow for these: the large-argument branch must not square
    const T big = pick<T>(89.4159862326283, 710.4758600739439);
    T_NEAR(math::asinh(tmax), big, 1);
    T_NEAR(math::asinh(-tmax), -big, 1);
    T_NEAR(math::acosh(tmax), big, 1);

    // acosh
    T_NEAR(math::acosh(one), zero, 0); // +0
    T_NEAR(math::acosh(inf), inf, 0);
    T_NAN(math::acosh(next_down(one)));
    T_NAN(math::acosh(zero));
    T_NAN(math::acosh(-one));
    T_NAN(math::acosh(-inf));
    T_NAN(math::acosh(nan));
    T_NEAR(math::acosh(two), 1.3169578969248166, 1);
    T_NEAR(math::acosh(next_up(one)), pick<T>(4.8828123e-4, 2.1073424255447017e-8), 2); // sqrt(2 * eps)

    // atanh
    T_NEAR(math::atanh(zero), zero, 0);
    T_NEAR(math::atanh(nzero), nzero, 0);
    T_NEAR(math::atanh(one), inf, 0);
    T_NEAR(math::atanh(-one), -inf, 0);
    T_NAN(math::atanh(next_up(one)));
    T_NAN(math::atanh(-next_up(one)));
    T_NAN(math::atanh(two));
    T_NAN(math::atanh(inf));
    T_NAN(math::atanh(nan));
    T_NEAR(math::atanh(dmin), dmin, 0);
    T_NEAR(math::atanh(-tmin), -tmin, 0);
    T_NEAR(math::atanh(tiny), tiny, 1);
    T_NEAR(math::atanh(T(0.5)), 0.5493061443340548, 1);
    T_NEAR(math::atanh(next_down(one)), pick<T>(8.664339756999316, 18.714973875118524), 2);
    T_NEAR(math::atanh(-next_down(one)), -pick<T>(8.664339756999316, 18.714973875118524), 2);
    return 0;
}

//=========================================================================
// TIER 2: sqrt / cbrt / hypot
//=========================================================================

template <typename T>
constexpr int root_edges()
{
    T_CONSTS;
    // sqrt: correctly rounded, so exact expectations are fair
    T_NEAR(math::sqrt(zero), zero, 0);
    T_NEAR(math::sqrt(nzero), nzero, 0);
    T_NEAR(math::sqrt(inf), inf, 0);
    T_NAN(math::sqrt(-dmin));
    T_NAN(math::sqrt(-one));
    T_NAN(math::sqrt(-inf));
    T_NAN(math::sqrt(nan));
    T_NEAR(math::sqrt(T(4)), two, 0);
    T_NEAR(math::sqrt(two), static_cast<T>(1.4142135623730951), 0);
    T_NEAR(math::sqrt(next_up(one)), one, 0);              // 1 + eps/2 - tiny: rounds down
    T_NEAR(math::sqrt(next_down(one)), next_down(one), 0); // 1 - eps/4 - tiny: rounds to next_down(1)
    T_NEAR(math::sqrt(tmin) * math::sqrt(tmin), tmin, 0);  // 2^-63 / 2^-511, exact
    T_NEAR(math::sqrt(tmax), 2 * math::sqrt(tmax / 4), 0); // scaling by 4 is exact
    T_TRUE(math::sqrt(dmin) > zero);
    if (sizeof(T) == 8)
    {
        const T s = math::sqrt(dmin);
        T_NEAR(s * s, dmin, 0); // 2^-537 squared
    }
    for (int k = 1; k <= 2000; ++k)
    {
        T_NEAR(math::sqrt(static_cast<T>(k) * static_cast<T>(k)), static_cast<T>(k), 0);
    }

    // cbrt
    T_NEAR(math::cbrt(zero), zero, 0);
    T_NEAR(math::cbrt(nzero), nzero, 0);
    T_NEAR(math::cbrt(inf), inf, 0);
    T_NEAR(math::cbrt(-inf), -inf, 0);
    T_NAN(math::cbrt(nan));
    T_NEAR(math::cbrt(T(8)), two, 1);
    T_NEAR(math::cbrt(T(-8)), -two, 1);
    T_NEAR(math::cbrt(T(27)), T(3), 1);
    T_NEAR(math::cbrt(T(1000)), T(10), 1);
    T_TRUE(math::cbrt(dmin) > zero && math::cbrt(-dmin) < zero);
    T_TRUE(math::cbrt(tmax) > zero && math::cbrt(tmax) < inf);
    // scaling by 8 is exact, so cbrt(8x) == 2 cbrt(x), also across the denormal boundary
    const T xs[] = { dmin, tmin, T(0.001), T(1.2345), T(1e10), tmax / 8 };
    for (int i = 0; i < 6; ++i)
    {
        T_NEAR(math::cbrt(8 * xs[i]), 2 * math::cbrt(xs[i]), 2);
        T_NEAR(math::cbrt(-xs[i]), -math::cbrt(xs[i]), 1);
    }

    // hypot: no spurious overflow or underflow
    T_NEAR(math::hypot(T(3), T(4)), T(5), 0);
    T_NEAR(math::hypot(T(-3), T(-4)), T(5), 0);
    T_NEAR(math::hypot(zero, zero), zero, 0);
    T_NEAR(math::hypot(nzero, nzero), zero, 0);
    T_NEAR(math::hypot(-dmin, zero), dmin, 0);
    T_NEAR(math::hypot(inf, nan), inf, 0);
    T_NEAR(math::hypot(nan, -inf), inf, 0);
    T_NAN(math::hypot(nan, one));
    T_NAN(math::hypot(one, nan));
    T_NEAR(math::hypot(-inf, two), inf, 0);
    T_NEAR(math::hypot(tmax, one), tmax, 0);
    T_NEAR(math::hypot(tmax, tmax), inf, 0);
    T_NEAR(math::hypot(dmin, dmin), dmin, 0);
    const T half = tmax / 2; // half*half overflows, the result does not
    T_NEAR(math::hypot(half, half), half * sqrt2, 2);
    const T small = pick<T>(1e-30, 1e-170); // small*small underflows to 0, the result does not
    T_NEAR(math::hypot(small, small), small * sqrt2, 2);
    T_NEAR(math::hypot(small, zero), small, 0);
    return 0;
}

//=========================================================================
// TIER 2: rounding
//=========================================================================

template <typename T>
constexpr int rounding_edges()
{
    T_CONSTS;
    const T half = T(0.5);
    const T below_half = next_down(half);
    const T m = pick<T>(8388608.0, 4503599627370496.0); // 2^(digits-1): below it, halves exist
    const T h = m - half;

    // +-0, +-inf, nan
    T_NEAR(math::floor(zero), zero, 0);
    T_NEAR(math::floor(nzero), nzero, 0);
    T_NEAR(math::ceil(zero), zero, 0);
    T_NEAR(math::ceil(nzero), nzero, 0);
    T_NEAR(math::trunc(nzero), nzero, 0);
    T_NEAR(math::round(nzero), nzero, 0);
    T_NEAR(math::floor(inf), inf, 0);
    T_NEAR(math::ceil(-inf), -inf, 0);
    T_NEAR(math::trunc(inf), inf, 0);
    T_NEAR(math::round(-inf), -inf, 0);
    T_NAN(math::floor(nan));
    T_NAN(math::ceil(nan));
    T_NAN(math::trunc(nan));
    T_NAN(math::round(nan));

    // denormals
    T_NEAR(math::ceil(dmin), one, 0);
    T_NEAR(math::ceil(-dmin), nzero, 0);
    T_NEAR(math::floor(dmin), zero, 0);
    T_NEAR(math::floor(-dmin), -one, 0);
    T_NEAR(math::trunc(dmin), zero, 0);
    T_NEAR(math::trunc(-dmin), nzero, 0);
    T_NEAR(math::round(dmin), zero, 0);
    T_NEAR(math::round(-dmin), nzero, 0);
    T_NEAR(math::ceil(tmin), one, 0);
    T_NEAR(math::floor(-tmin), -one, 0);

    // halves: round goes away from zero, 0.5 - ulp goes to zero (the classic trap)
    T_NEAR(math::round(below_half), zero, 0);
    T_NEAR(math::round(-below_half), nzero, 0);
    T_NEAR(math::round(half), one, 0);
    T_NEAR(math::round(-half), -one, 0);
    T_NEAR(math::round(next_up(half)), one, 0);
    T_NEAR(math::round(T(1.5)), two, 0);
    T_NEAR(math::round(T(2.5)), T(3), 0);
    T_NEAR(math::round(T(-1.5)), -two, 0);
    T_NEAR(math::round(T(-2.5)), T(-3), 0);
    T_NEAR(math::round(T(-0.4)), nzero, 0);

    // neighbours of 1
    T_NEAR(math::floor(next_down(one)), zero, 0);
    T_NEAR(math::ceil(next_down(one)), one, 0);
    T_NEAR(math::trunc(next_down(one)), zero, 0);
    T_NEAR(math::round(next_down(one)), one, 0);
    T_NEAR(math::floor(next_up(one)), one, 0);
    T_NEAR(math::ceil(next_up(one)), two, 0);
    T_NEAR(math::trunc(next_up(one)), one, 0);
    T_NEAR(math::round(next_up(one)), one, 0);
    T_NEAR(math::ceil(-next_down(one)), nzero, 0);
    T_NEAR(math::trunc(-next_down(one)), nzero, 0);
    T_NEAR(math::floor(-next_down(one)), -one, 0);
    T_NEAR(math::ceil(T(-0.5)), nzero, 0);
    T_NEAR(math::trunc(T(-0.5)), nzero, 0);
    T_NEAR(math::floor(T(-0.5)), -one, 0);

    // negative non-integers
    T_NEAR(math::floor(T(-2.5)), T(-3), 0);
    T_NEAR(math::ceil(T(-2.5)), T(-2), 0);
    T_NEAR(math::trunc(T(-2.5)), T(-2), 0);
    T_NEAR(math::trunc(T(-1.9)), -one, 0);

    // the last binade with halves: 2^(digits-1) - 0.5
    T_NEAR(math::round(h), m, 0);
    T_NEAR(math::floor(h), m - one, 0);
    T_NEAR(math::ceil(h), m, 0);
    T_NEAR(math::trunc(h), m - one, 0);
    T_NEAR(math::round(-h), -m, 0);
    T_NEAR(math::floor(-h), -m, 0);
    T_NEAR(math::ceil(-h), -(m - one), 0);
    T_NEAR(math::trunc(-h), -(m - one), 0);

    // from there on every float is an integer
    const T ints[] = { m, m + one, 2 * m, 4 * m + 2, tmax };
    for (int i = 0; i < 5; ++i)
    {
        T_NEAR(math::floor(ints[i]), ints[i], 0);
        T_NEAR(math::ceil(ints[i]), ints[i], 0);
        T_NEAR(math::trunc(ints[i]), ints[i], 0);
        T_NEAR(math::round(ints[i]), ints[i], 0);
        T_NEAR(math::floor(-ints[i]), -ints[i], 0);
        T_NEAR(math::round(-ints[i]), -ints[i], 0);
    }
    return 0;
}

//=========================================================================
// TIER 2: fmod / remainder / fma
//=========================================================================

template <typename T>
constexpr int modular_edges()
{
    T_CONSTS;

    // fmod: result has the sign of x
    T_NEAR(math::fmod(T(5.5), two), T(1.5), 0);
    T_NEAR(math::fmod(T(-5.5), two), T(-1.5), 0);
    T_NEAR(math::fmod(T(5.5), -two), T(1.5), 0);
    T_NEAR(math::fmod(T(-5.5), -two), T(-1.5), 0);
    T_NEAR(math::fmod(zero, two), zero, 0);
    T_NEAR(math::fmod(nzero, two), nzero, 0);
    T_NEAR(math::fmod(T(3), T(3)), zero, 0);
    T_NEAR(math::fmod(T(-3), T(3)), nzero, 0);
    T_NEAR(math::fmod(T(3), T(-3)), zero, 0);
    T_NEAR(math::fmod(T(-3), T(-3)), nzero, 0);
    T_NEAR(math::fmod(T(-4), two), nzero, 0);
    T_NAN(math::fmod(inf, one));
    T_NAN(math::fmod(-inf, one));
    T_NAN(math::fmod(one, zero));
    T_NAN(math::fmod(one, nzero));
    T_NAN(math::fmod(zero, zero));
    T_NAN(math::fmod(nan, one));
    T_NAN(math::fmod(one, nan));
    T_NEAR(math::fmod(T(5.5), inf), T(5.5), 0);
    T_NEAR(math::fmod(T(-5.5), -inf), T(-5.5), 0);
    T_NEAR(math::fmod(dmin, inf), dmin, 0);

    // exact, whatever the magnitudes
    T_NEAR(math::fmod(one, dmin), zero, 0);
    T_NEAR(math::fmod(tmax, dmin), zero, 0);
    T_NEAR(math::fmod(tmax, tmin), zero, 0);
    T_NEAR(math::fmod(tmax, one), zero, 0);
    T_NEAR(math::fmod(one, tmax), one, 0);
    T_NEAR(math::fmod(3 * dmin, 2 * dmin), dmin, 0);
    T_NEAR(math::fmod(next_down(one), one), next_down(one), 0);
    T_NEAR(math::fmod(one, next_down(one)), eps / 2, 0);
    T_NEAR(math::fmod(two, T(0.5)), zero, 0);
    T_NEAR(math::fmod(tmax, T(3)), math::fmod(tmax, T(3)), 0);

    // remainder: quotient rounded to nearest, ties to even
    T_NEAR(math::remainder(T(0.5), one), T(0.5), 0);  // n = 0
    T_NEAR(math::remainder(T(1.5), one), T(-0.5), 0); // n = 2
    T_NEAR(math::remainder(T(2.5), one), T(0.5), 0);  // n = 2
    T_NEAR(math::remainder(T(3.5), one), T(-0.5), 0); // n = 4
    T_NEAR(math::remainder(T(-0.5), one), T(-0.5), 0);
    T_NEAR(math::remainder(T(-1.5), one), T(0.5), 0);
    T_NEAR(math::remainder(T(-2.5), one), T(-0.5), 0);
    T_NEAR(math::remainder(T(5.5), two), T(-0.5), 0); // 2.75 -> 3
    T_NEAR(math::remainder(T(5), two), one, 0);       // 2.5 -> 2
    T_NEAR(math::remainder(T(7), two), -one, 0);      // 3.5 -> 4
    T_NEAR(math::remainder(T(3), T(3)), zero, 0);
    T_NEAR(math::remainder(T(-3), T(3)), nzero, 0);
    T_NEAR(math::remainder(zero, one), zero, 0);
    T_NEAR(math::remainder(nzero, one), nzero, 0);
    T_NAN(math::remainder(inf, one));
    T_NAN(math::remainder(one, zero));
    T_NAN(math::remainder(nan, one));
    T_NAN(math::remainder(one, nan));
    T_NEAR(math::remainder(T(1.5), inf), T(1.5), 0);
    T_NEAR(math::remainder(T(-1.5), -inf), T(-1.5), 0);
    T_NEAR(math::remainder(one, tmax), one, 0);
    T_NEAR(math::remainder(tmax, one), zero, 0);
    T_NEAR(math::remainder(dmin, one), dmin, 0);
    T_NEAR(math::remainder(one, dmin), zero, 0);
    return 0;
}

template <typename T>
constexpr int fma_edges()
{
    T_CONSTS;
    const T a = one + pick<T>(1.220703125e-4, 9.313225746154785e-10); // 1 + 2^-13 / 1 + 2^-30

    T_NEAR(math::fma(T(2), T(3), T(4)), T(10), 0);
    T_NEAR(math::fma(tmax, two, -tmax), tmax, 0);       // the product alone overflows
    T_NEAR(math::fma(dmin, T(0.5), dmin), 2 * dmin, 0); // 1.5 dmin: ties to even; separate mul+add gives dmin
    T_NEAR(math::fma(dmin, one, dmin), 2 * dmin, 0);
    T_NEAR(math::fma(one, one, -one), zero, 0); // +0
    T_NEAR(math::fma(-one, one, one), zero, 0);
    T_NEAR(math::fma(nzero, one, nzero), nzero, 0);
    T_NEAR(math::fma(nzero, one, zero), zero, 0);
    T_NEAR(math::fma(zero, one, nzero), zero, 0);
    T_NAN(math::fma(inf, zero, one));
    T_NAN(math::fma(zero, inf, one));
    T_NAN(math::fma(zero, inf, nan));
    T_NAN(math::fma(inf, one, -inf));
    T_NAN(math::fma(one, one, nan));
    T_NEAR(math::fma(inf, one, inf), inf, 0);
    T_NEAR(math::fma(one, one, inf), inf, 0);

    // the exact rounding error of a*a: a*a = 1 + 2^-12 + 2^-26, the last term is dropped by the multiply
    const T p = a * a;
    T_NEAR(math::fma(a, a, -p), pick<T>(1.4901161193847656e-8, 8.673617379884035e-19), 0);
    return 0;
}

//=========================================================================
// TIER 2: frexp / ldexp / modf
//=========================================================================

template <typename T>
constexpr int manip_edges()
{
    T_CONSTS;
    int e = 12345;

    // frexp: mantissa in [0.5, 1)
    T_NEAR(math::frexp(one, &e), T(0.5), 0);
    T_TRUE(e == 1);
    T_NEAR(math::frexp(T(-2), &e), T(-0.5), 0);
    T_TRUE(e == 2);
    T_NEAR(math::frexp(T(0.75), &e), T(0.75), 0);
    T_TRUE(e == 0);
    T_NEAR(math::frexp(next_down(one), &e), next_down(one), 0);
    T_TRUE(e == 0);
    T_NEAR(math::frexp(zero, &e), zero, 0);
    T_TRUE(e == 0);
    e = 12345;
    T_NEAR(math::frexp(nzero, &e), nzero, 0);
    T_TRUE(e == 0);
    T_NEAR(math::frexp(dmin, &e), T(0.5), 0);
    T_TRUE(e == L::min_exponent - L::digits + 1); // -148 / -1073
    T_NEAR(math::frexp(-dmin, &e), T(-0.5), 0);
    T_NEAR(math::frexp(tmin, &e), T(0.5), 0);
    T_TRUE(e == L::min_exponent);
    T_NEAR(math::frexp(tmax, &e), next_down(one), 0);
    T_TRUE(e == L::max_exponent);
    T_NEAR(math::frexp(inf, &e), inf, 0);
    T_NEAR(math::frexp(-inf, &e), -inf, 0);
    T_NAN(math::frexp(nan, &e));

    // ldexp
    T_NEAR(math::ldexp(T(3), -1), T(1.5), 0);
    T_NEAR(math::ldexp(one, 0), one, 0);
    T_NEAR(math::ldexp(next_down(one), 1), 2 - eps, 0);
    T_NEAR(math::ldexp(tmax, 0), tmax, 0);
    T_NEAR(math::ldexp(zero, INT_MAX), zero, 0);
    T_NEAR(math::ldexp(nzero, 5), nzero, 0);
    T_NEAR(math::ldexp(inf, -5), inf, 0);
    T_NEAR(math::ldexp(-inf, 5), -inf, 0);
    T_NAN(math::ldexp(nan, 3));
    T_NEAR(math::ldexp(one, L::max_exponent), inf, 0);
    T_NEAR(math::ldexp(-one, L::max_exponent), -inf, 0);
    T_TRUE(math::ldexp(one, L::max_exponent - 1) < inf);
    T_NEAR(math::ldexp(one, INT_MAX), inf, 0);
    T_NEAR(math::ldexp(-one, INT_MAX), -inf, 0);
    T_NEAR(math::ldexp(one, INT_MIN), zero, 0);
    T_NEAR(math::ldexp(-one, INT_MIN), nzero, 0);
    T_NEAR(math::ldexp(one, L::min_exponent - L::digits), dmin, 0);
    T_NEAR(math::ldexp(dmin, -L::min_exponent + L::digits), one, 0);       // back up from the denormals
    T_NEAR(math::ldexp(T(1.5), L::min_exponent - L::digits - 1), dmin, 0); // 0.75 dmin
    T_NEAR(math::ldexp(dmin, -1), zero, 0);                                // 0.5 dmin: ties to even
    T_NEAR(math::ldexp(-dmin, -1), nzero, 0);
    T_NEAR(math::ldexp(3 * dmin, -1), 2 * dmin, 0); // 1.5 dmin: ties to even
    T_NEAR(math::ldexp(tmin, -1), tmin / 2, 0);
    T_NEAR(math::ldexp(tmax, -1), tmax / 2, 0);
    T_NEAR(math::ldexp(tmax, 1), inf, 0);

    // modf
    T ip = T(12345);
    T_NEAR(math::modf(T(2.5), &ip), T(0.5), 0);
    T_NEAR(ip, two, 0);
    T_NEAR(math::modf(T(-2.5), &ip), T(-0.5), 0);
    T_NEAR(ip, T(-2), 0);
    T_NEAR(math::modf(T(-0.5), &ip), T(-0.5), 0);
    T_NEAR(ip, nzero, 0);
    T_NEAR(math::modf(T(0.5), &ip), T(0.5), 0);
    T_NEAR(ip, zero, 0);
    T_NEAR(math::modf(zero, &ip), zero, 0);
    T_NEAR(ip, zero, 0);
    T_NEAR(math::modf(nzero, &ip), nzero, 0);
    T_NEAR(ip, nzero, 0);
    T_NEAR(math::modf(dmin, &ip), dmin, 0);
    T_NEAR(ip, zero, 0);
    T_NEAR(math::modf(-dmin, &ip), -dmin, 0);
    T_NEAR(ip, nzero, 0);
    T_NEAR(math::modf(tmax, &ip), zero, 0);
    T_NEAR(ip, tmax, 0);
    T_NEAR(math::modf(-tmax, &ip), nzero, 0);
    T_NEAR(ip, -tmax, 0);
    T_NEAR(math::modf(inf, &ip), zero, 0);
    T_NEAR(ip, inf, 0);
    T_NEAR(math::modf(-inf, &ip), nzero, 0);
    T_NEAR(ip, -inf, 0);
    T_NAN(math::modf(nan, &ip));
    T_NAN(ip);
    T_NEAR(math::modf(next_down(one), &ip), next_down(one), 0);
    T_NEAR(ip, zero, 0);
    T_NEAR(math::modf(next_up(one), &ip), eps, 0);
    T_NEAR(ip, one, 0);
    return 0;
}

//=========================================================================
// TIER 3: abs / copy_sign / fmin / fmax / classification / comparison / min / max / clamp / sign / square
//=========================================================================

template <typename T>
constexpr int light_edges()
{
    T_CONSTS;

    // abs clears exactly the sign
    T_NEAR(math::abs(nzero), zero, 0);
    T_NEAR(math::abs(-inf), inf, 0);
    T_NEAR(math::abs(-dmin), dmin, 0);
    T_NEAR(math::abs(-tmax), tmax, 0);
    T_NEAR(math::abs(T(-2.5)), T(2.5), 0);
    T_TRUE(math::abs(-nan) != math::abs(-nan));
    T_TRUE(!float_bits<T>(math::abs(-nan)).sign());

    // copy_sign
    T_NEAR(math::copy_sign(one, nzero), -one, 0);
    T_NEAR(math::copy_sign(-one, zero), one, 0);
    T_NEAR(math::copy_sign(inf, -one), -inf, 0);
    T_NEAR(math::copy_sign(zero, -one), nzero, 0);
    T_NEAR(math::copy_sign(nzero, one), zero, 0);
    T_NEAR(math::copy_sign(dmin, -tmax), -dmin, 0);
    T_NEAR(math::copy_sign(one, -nan), -one, 0);
    T_NEAR(math::copy_sign(one, nan), one, 0);
    T_TRUE(math::copy_sign(nan, -one) != math::copy_sign(nan, -one));
    T_TRUE(float_bits<T>(math::copy_sign(nan, -one)).sign());
    T_TRUE(!float_bits<T>(math::copy_sign(nan, one)).sign());

    // fmin / fmax: a single nan is ignored
    T_NEAR(math::fmax(nan, one), one, 0);
    T_NEAR(math::fmax(one, nan), one, 0);
    T_NEAR(math::fmin(nan, -one), -one, 0);
    T_NEAR(math::fmin(-one, nan), -one, 0);
    T_NAN(math::fmax(nan, nan));
    T_NAN(math::fmin(nan, nan));
    T_NEAR(math::fmax(-inf, nan), -inf, 0);
    T_NEAR(math::fmin(inf, nan), inf, 0);
    T_NEAR(math::fmax(-tmax, dmin), dmin, 0);
    T_NEAR(math::fmin(-tmax, dmin), -tmax, 0);
    T_TRUE(math::fmax(nzero, zero) == 0); // sign of the result is unspecified
    T_TRUE(math::fmin(nzero, zero) == 0);

    // classification
    const T v[] = { nan, -nan, inf, -inf, zero, nzero, dmin, -dmin, tmin, -tmin, tmax, -tmax, one, -one };
    for (int i = 0; i < 14; ++i)
    {
        const T x = v[i];
        const bool isn = i < 2;            // nan, -nan
        const bool isi = i == 2 || i == 3; // inf, -inf
        T_TRUE(math::is_nan(x) == isn);
        T_TRUE(math::is_inf(x) == isi);
        T_TRUE(math::is_finite(x) == (!isn && !isi));
        T_TRUE(math::signbit(x) == float_bits<T>(x).sign());
    }

    // comparison: nan is unordered, -0 == +0
    for (int i = 0; i < 14; ++i)
    {
        for (int j = 0; j < 14; ++j)
        {
            const T x = v[i], y = v[j];
            T_TRUE(math::is_less(x, y) == (x < y));
            T_TRUE(math::is_less_equal(x, y) == (x <= y));
            T_TRUE(math::is_greater(x, y) == (x > y));
            T_TRUE(math::is_greater_equal(x, y) == (x >= y));
            T_TRUE(math::is_less_greater(x, y) == (x < y || x > y));
        }
    }

    // min / max / clamp
    T_NEAR(math::min(-tmax, tmax), -tmax, 0);
    T_NEAR(math::max(-tmax, tmax), tmax, 0);
    T_NEAR(math::min(-inf, inf), -inf, 0);
    T_NEAR(math::max(dmin, zero), dmin, 0);
    T_NEAR(math::min(dmin, -dmin), -dmin, 0);
    T_NEAR(math::clamp(T(5), zero, T(3)), T(3), 0);
    T_NEAR(math::clamp(T(-1), zero, T(3)), zero, 0);
    T_NEAR(math::clamp(T(2), zero, T(3)), T(2), 0);
    T_NEAR(math::clamp(zero, zero, T(3)), zero, 0);
    T_NEAR(math::clamp(T(3), zero, T(3)), T(3), 0);
    T_NEAR(math::clamp(one, T(2), T(2)), T(2), 0); // lo == hi
    T_NEAR(math::clamp(inf, zero, T(3)), T(3), 0);
    T_NEAR(math::clamp(-inf, zero, T(3)), zero, 0);
    T_NEAR(math::clamp(dmin, -dmin, dmin), dmin, 0);

    // sign / square
    T_TRUE(static_cast<int>(math::sign(nzero)) == 0);
    T_TRUE(static_cast<int>(math::sign(zero)) == 0);
    T_TRUE(static_cast<int>(math::sign(-dmin)) == -1);
    T_TRUE(static_cast<int>(math::sign(dmin)) == 1);
    T_TRUE(static_cast<int>(math::sign(inf)) == 1);
    T_TRUE(static_cast<int>(math::sign(-inf)) == -1);
    T_NEAR(math::square(T(-3)), T(9), 0);
    T_NEAR(math::square(nzero), zero, 0);
    T_NEAR(math::square(dmin), zero, 0);
    T_NEAR(math::square(tmax), inf, 0);
    T_NEAR(math::square(-tmax), inf, 0);
    T_NEAR(math::square(-inf), inf, 0);
    T_NAN(math::square(nan));
    return 0;
}

template <typename T>
constexpr int angle_and_constant_edges()
{
    T_CONSTS;
    typedef math::constants<T> C;
    typedef typename float_bits<T>::uint_type U;

    // exact encodings of the constants (correctly rounded)
    T_TRUE(float_bits<T>(C::pi()).bits == static_cast<U>(sizeof(T) == 4 ? 0x40490FDBull : 0x400921FB54442D18ull));
    T_TRUE(float_bits<T>(C::half_pi()).bits == static_cast<U>(sizeof(T) == 4 ? 0x3FC90FDBull : 0x3FF921FB54442D18ull));
    T_TRUE(float_bits<T>(C::e()).bits == static_cast<U>(sizeof(T) == 4 ? 0x402DF854ull : 0x4005BF0A8B145769ull));
    T_TRUE(float_bits<T>(C::deg_to_rad()).bits == static_cast<U>(sizeof(T) == 4 ? 0x3C8EFA35ull : 0x3F91DF46A2529D39ull));
    T_TRUE(float_bits<T>(C::rad_to_deg()).bits == static_cast<U>(sizeof(T) == 4 ? 0x42652EE1ull : 0x404CA5DC1A63C1F8ull));
    T_TRUE(C::half_pi() * 2 == C::pi());

    // radians / degrees
    T_NEAR(math::radians(zero), zero, 0);
    T_NEAR(math::radians(nzero), nzero, 0);
    T_NEAR(math::degrees(zero), zero, 0);
    T_NEAR(math::degrees(nzero), nzero, 0);
    T_NEAR(math::radians(inf), inf, 0);
    T_NEAR(math::radians(-inf), -inf, 0);
    T_NEAR(math::degrees(inf), inf, 0);
    T_NAN(math::radians(nan));
    T_NAN(math::degrees(nan));
    T_NEAR(math::radians(dmin), zero, 0); // underflows to +0
    T_NEAR(math::radians(-dmin), nzero, 0);
    T_NEAR(math::degrees(tmax), inf, 0); // overflows
    T_NEAR(math::radians(T(180)), pi, 1);
    T_NEAR(math::radians(T(90)), hp, 1);
    T_NEAR(math::radians(T(360)), 2 * pi, 1);
    T_NEAR(math::radians(T(-180)), -pi, 1);
    T_NEAR(math::radians(one), C::deg_to_rad(), 1);
    T_NEAR(math::degrees(pi), T(180), 1);
    T_NEAR(math::degrees(hp), T(90), 1);
    T_NEAR(math::degrees(one), C::rad_to_deg(), 1);
    for (int d = -720; d <= 720; d += 45)
    {
        const T x = static_cast<T>(d);
        T_TRUE(abs_(math::degrees(math::radians(x)) - x) <= 8 * eps * (abs_(x) + one));
    }
    return 0;
}

//=========================================================================
// constexpr-vs-runtime differential (opt in)
//=========================================================================

#if defined(VX_TEST_MATH_CONSTEXPR)

template <typename T, size_t N>
struct vals
{
    T v[N];
};

template <typename T>
constexpr vals<T, 24> cx_inputs()
{
    T_CONSTS;
    vals<T, 24> r = {};
    const T in[24] = { zero, nzero, dmin, -dmin, tmin, eps, T(0.5), next_down(one), one, next_up(one), -one, two, T(10),
        hp, pi, T(100), pick<T>(88.0, 700.0), pick<T>(-88.0, -700.0), T(1e5), tmax, -tmax, inf, -inf, nan };
    for (size_t i = 0; i < 24; ++i)
    {
        r.v[i] = in[i];
    }
    return r;
}

    #define T_CX_TABLE(fn) \
        template <typename T, size_t N> \
        constexpr vals<T, N> cx_##fn(const vals<T, N>& in) \
        { \
            vals<T, N> r = {}; \
            for (size_t i = 0; i < N; ++i) \
            { \
                r.v[i] = math::fn(in.v[i]); \
            } \
            return r; \
        } \
        template <typename T> \
        bool cx_check_##fn() \
        { \
            static constexpr vals<T, 24> in = cx_inputs<T>(); \
            constexpr vals<T, 24> ct = cx_##fn(in); /* compile time */ \
            vals<T, 24> rt = cx_##fn(in);           /* runtime: not a constant-evaluated context */ \
            for (size_t i = 0; i < 24; ++i) \
            { \
                if (!ulp_close<T>(ct.v[i], rt.v[i], VX_TEST_MATH_CX_ULPS)) \
                { \
                    VX_MESSAGE("  " #fn "<%s>(%a): constexpr %.17g, runtime %.17g", tn<T>(), static_cast<double>(in.v[i]), \
                        static_cast<double>(ct.v[i]), static_cast<double>(rt.v[i])); \
                    return false; \
                } \
            } \
            return true; \
        }

    #define T_CX_LIST(X) \
        X(sin) \
        X(cos) \
        X(tan) X(asin) X(acos) X(atan) X(sinh) X(cosh) X(tanh) X(asinh) X(acosh) X(atanh) X(exp) X(exp2) \
            X(expm1) X(log) X(log2) X(log10) X(log1p) X(sqrt) X(cbrt) X(floor) X(ceil) X(trunc) X(round)

T_CX_LIST(T_CX_TABLE)

template <typename T>
bool cx_differential()
{
    bool ok = true;
    #define T_CX_RUN(fn) ok = cx_check_##fn<T>() && ok;
    T_CX_LIST(T_CX_RUN)
    #undef T_CX_RUN
    return ok;
}

#endif // VX_TEST_MATH_CONSTEXPR

//=========================================================================
// edge-point comparison against std:: (runtime only)
//=========================================================================

template <typename T>
struct points
{
    std::vector<T> v;
    void add(const T x)
    {
        v.push_back(x);
        v.push_back(-x);
    }
    void add3(const T x)
    {
        add(x);
        add(next_up(x));
        add(next_down(x));
    }
};

template <typename T, typename M, typename R>
bool diff1(const char* name, M mine, R ref, const points<T>& p, const unsigned ulps)
{
    for (size_t i = 0; i < p.v.size(); ++i)
    {
        const T x = p.v[i];
        const T got = mine(x);
        const T want = ref(x);
        if (!ulp_close<T>(got, want, ulps))
        {
            VX_MESSAGE("  %s<%s>(%a = %.17g): got %.17g (%a), std %.17g (%a)", name, tn<T>(), static_cast<double>(x),
                static_cast<double>(x), static_cast<double>(got), static_cast<double>(got), static_cast<double>(want),
                static_cast<double>(want));
            return false;
        }
    }
    return true;
}

template <typename T, typename M, typename R>
bool diff2(const char* name, M mine, R ref, const points<T>& a, const points<T>& b, const unsigned ulps)
{
    for (size_t i = 0; i < a.v.size(); ++i)
    {
        for (size_t j = 0; j < b.v.size(); ++j)
        {
            const T x = a.v[i], y = b.v[j];
            const T got = mine(x, y);
            const T want = ref(x, y);
            if (!ulp_close<T>(got, want, ulps))
            {
                VX_MESSAGE("  %s<%s>(%.17g, %.17g): got %.17g (%a), std %.17g (%a)", name, tn<T>(), static_cast<double>(x),
                    static_cast<double>(y), static_cast<double>(got), static_cast<double>(got), static_cast<double>(want),
                    static_cast<double>(want));
                return false;
            }
        }
    }
    return true;
}

#define T_DIFF1(fn, pts, ulps) \
    if (!diff1<T>(#fn, [](const T x) { return math::fn(x); }, [](const T x) { return std::fn(x); }, pts, ulps)) \
    { \
        return false; \
    }

#define T_DIFF2(fn, stdfn, pa, pb, ulps) \
    if (!diff2<T>(#fn, [](const T x, const T y) { return math::fn(x, y); }, [](const T x, const T y) { return std::stdfn(x, y); }, pa, pb, ulps)) \
    { \
        return false; \
    }

template <typename T>
points<T> trig_points()
{
    T_CONSTS;
    points<T> p;
    const T base[] = { zero, dmin, tmin, eps, T(0.1), T(0.5), one, T(1.5), two, T(3), T(10), T(100), T(1000),
        T(12345.678), T(1e5), T(1e10), T(1e22), T(1e30), tmax };
    for (size_t i = 0; i < sizeof(base) / sizeof(base[0]); ++i)
    {
        p.add3(base[i]);
    }
    for (int k = 1; k <= 64; ++k)
    {
        p.add3(static_cast<T>(k) * hp); // every quadrant boundary
    }
    T x = one;
    for (int k = 0; k < L::max_exponent; ++k)
    {
        p.add3(x);
        if (k + 1 < L::max_exponent)
        {
            x *= 2;
        }
    }
    p.add(inf);
    p.add(nan);
    return p;
}

template <typename T>
points<T> exp_points()
{
    T_CONSTS;
    points<T> p;
    const T base[] = { zero, dmin, tmin, eps, T(0.5), one, two, T(10), T(100), tmax };
    for (size_t i = 0; i < sizeof(base) / sizeof(base[0]); ++i)
    {
        p.add3(base[i]);
    }
    p.add3(std::log(tmax)); // overflow threshold
    p.add3(std::log(tmin)); // denormal threshold
    p.add3(std::log(dmin));
    p.add3(std::log(dmin) - ln2); // underflow to zero
    for (int k = L::min_exponent - L::digits - 3; k <= L::max_exponent + 2; ++k)
    {
        p.add(static_cast<T>(k));
        p.add(static_cast<T>(k) + T(0.5));
    }
    p.add(inf);
    p.add(nan);
    return p;
}

template <typename T>
points<T> log_points()
{
    T_CONSTS;
    points<T> p;
    p.add3(zero);
    p.add3(dmin);
    p.add3(tmin);
    p.add3(tmax);
    p.add3(one);
    p.add3(T(2.718281828459045));
    p.add3(T(0.1));
    p.add3(T(10));
    T x = one;
    for (int k = 0; k < L::max_exponent; ++k)
    {
        p.add3(x);
        if (k + 1 < L::max_exponent)
        {
            x *= 2;
        }
    }
    x = one;
    for (int k = 0; k > L::min_exponent - L::digits; --k)
    {
        x *= T(0.5);
        p.add3(x);
    }
    T t = one;
    for (int k = 0; k <= pick<int>(10, 22); ++k)
    {
        p.add3(t);
        t *= 10;
    }
    p.add(inf);
    p.add(nan);
    return p;
}

template <typename T>
points<T> hyperbolic_points()
{
    T_CONSTS;
    points<T> p;
    const int limit = pick<int>(100, 720);
    for (int i = 0; i <= 4 * limit; ++i)
    {
        p.add(static_cast<T>(i) * T(0.25));
    }
    p.add3(zero);
    p.add3(dmin);
    p.add3(tmin);
    p.add3(eps);
    p.add3(tmax);
    p.add3(std::asinh(tmax));
    p.add3(std::log(tmax));
    p.add3(std::log(tmax) + ln2); // sinh / cosh overflow
    p.add(inf);
    p.add(nan);
    return p;
}

template <typename T>
points<T> unit_points()
{
    T_CONSTS;
    points<T> p;
    T x = one;
    for (int i = 0; i < 64; ++i)
    {
        p.add(x); // 1, then every float just below 1
        x = next_down(x);
    }
    x = one;
    for (int i = 0; i < 16; ++i)
    {
        x = next_up(x);
        p.add(x); // and just above
    }
    for (int k = 1; k < 60; ++k)
    {
        p.add(std::ldexp(T(1), -k));
    }
    p.add3(zero);
    p.add3(dmin);
    p.add3(tmin);
    p.add3(T(0.5));
    p.add3(two);
    p.add3(tmax);
    p.add(inf);
    p.add(nan);
    return p;
}

template <typename T>
bool trig_diff()
{
    const points<T> p = trig_points<T>();
    T_DIFF1(sin, p, VX_TEST_MATH_ULPS);
    T_DIFF1(cos, p, VX_TEST_MATH_ULPS);
    T_DIFF1(tan, p, VX_TEST_MATH_ULPS);
    return true;
}

template <typename T>
bool exp_diff()
{
    const points<T> p = exp_points<T>();
    T_DIFF1(exp, p, VX_TEST_MATH_ULPS);
    T_DIFF1(exp2, p, VX_TEST_MATH_ULPS);
    T_DIFF1(expm1, p, VX_TEST_MATH_ULPS);
    return true;
}

template <typename T>
bool log_diff()
{
    const points<T> p = log_points<T>();
    T_DIFF1(log, p, VX_TEST_MATH_ULPS);
    T_DIFF1(log2, p, VX_TEST_MATH_ULPS);
    T_DIFF1(log10, p, VX_TEST_MATH_ULPS);
    T_DIFF1(log1p, p, VX_TEST_MATH_ULPS);
    T_DIFF1(sqrt, p, 0);
    T_DIFF1(cbrt, p, VX_TEST_MATH_ULPS);
    return true;
}

template <typename T>
bool hyperbolic_diff()
{
    const points<T> p = hyperbolic_points<T>();
    T_DIFF1(sinh, p, VX_TEST_MATH_ULPS);
    T_DIFF1(cosh, p, VX_TEST_MATH_ULPS);
    T_DIFF1(tanh, p, VX_TEST_MATH_ULPS);
    T_DIFF1(asinh, p, VX_TEST_MATH_ULPS);
    T_DIFF1(acosh, p, VX_TEST_MATH_ULPS);
    return true;
}

template <typename T>
bool unit_diff()
{
    const points<T> p = unit_points<T>();
    T_DIFF1(asin, p, VX_TEST_MATH_ULPS);
    T_DIFF1(acos, p, VX_TEST_MATH_ULPS);
    T_DIFF1(atan, p, VX_TEST_MATH_ULPS);
    T_DIFF1(atanh, p, VX_TEST_MATH_ULPS);
    T_DIFF1(floor, p, 0);
    T_DIFF1(ceil, p, 0);
    T_DIFF1(trunc, p, 0);
    T_DIFF1(round, p, 0);
    return true;
}

template <typename T>
bool binary_diff()
{
    T_CONSTS;
    points<T> a, b;
    const T base[] = { zero, dmin, tmin, T(0.5), one, T(1.5), two, T(2.718281828459045), T(10), T(1000), T(1e10), tmax };
    for (size_t i = 0; i < sizeof(base) / sizeof(base[0]); ++i)
    {
        a.add3(base[i]);
    }
    const T ex[] = { zero, dmin, T(0.25), T(0.5), T(1) / 3, one, T(1.5), two, T(3), T(10), T(100), T(1000), T(1e10), tmax };
    for (size_t i = 0; i < sizeof(ex) / sizeof(ex[0]); ++i)
    {
        b.add(ex[i]);
    }
    a.add(inf);
    a.add(nan);
    b.add(inf);
    b.add(nan);

    T_DIFF2(pow, pow, a, b, VX_TEST_MATH_ULPS);
    T_DIFF2(atan2, atan2, a, b, VX_TEST_MATH_ULPS);
    T_DIFF2(hypot, hypot, a, b, VX_TEST_MATH_ULPS);
    T_DIFF2(fmod, fmod, a, b, 0);
    T_DIFF2(remainder, remainder, a, b, 0);
    T_DIFF2(fmax, fmax, a, b, 0);
    T_DIFF2(fmin, fmin, a, b, 0);
    T_DIFF2(copy_sign, copysign, a, b, 0);
    return true;
}

//=========================================================================
// integers
//=========================================================================

bool iprop_failed(const char* prop, const char* fn, const long long a, const long long b)
{
    VX_MESSAGE("  %s: %s  (a=%lld b=%lld)", fn, prop, a, b);
    return false;
}

#define VX_IPROP(cond, fn, a, b) \
    do \
    { \
        if (!(cond)) \
        { \
            return iprop_failed(#cond, fn, static_cast<long long>(a), static_cast<long long>(b)); \
        } \
    } while (0)

#define T_INT_TYPES(call) \
    VX_SOFT_CHECK(call<signed char>()); \
    VX_SOFT_CHECK(call<short>()); \
    VX_SOFT_CHECK(call<int>()); \
    VX_SOFT_CHECK(call<long>()); \
    VX_SOFT_CHECK(call<long long>()); \
    VX_SOFT_CHECK(call<unsigned char>()); \
    VX_SOFT_CHECK(call<unsigned short>()); \
    VX_SOFT_CHECK(call<unsigned>()); \
    VX_SOFT_CHECK(call<unsigned long>()); \
    VX_SOFT_CHECK(call<unsigned long long>())

ull euclid(ull a, ull b)
{
    while (b != 0)
    {
        const ull t = a % b;
        a = b;
        b = t;
    }
    return a;
}

template <typename I>
bool gcd_lcm_edges()
{
    typedef std::numeric_limits<I> L;
    const ull mx = static_cast<ull>(L::max());
    const I imax = L::max();

    VX_IPROP(math::gcd(I(0), I(0)) == 0, "gcd(0, 0)", 0, 0);
    VX_IPROP(math::lcm(I(0), I(0)) == 0, "lcm(0, 0)", 0, 0);
    VX_IPROP(math::gcd(imax, imax) == imax, "gcd(max, max)", 0, 0);
    VX_IPROP(math::gcd(imax, I(1)) == 1, "gcd(max, 1)", 0, 0);
    VX_IPROP(math::gcd(I(1), imax) == 1, "gcd(1, max)", 0, 0);
    VX_IPROP(math::gcd(imax, I(0)) == imax, "gcd(max, 0)", 0, 0);
    VX_IPROP(math::gcd(I(0), imax) == imax, "gcd(0, max)", 0, 0);
    VX_IPROP(math::gcd(imax, static_cast<I>(imax - 1)) == 1, "gcd(max, max - 1)", 0, 0);
    VX_IPROP(math::lcm(imax, I(1)) == imax, "lcm(max, 1)", 0, 0);
    VX_IPROP(math::lcm(I(1), imax) == imax, "lcm(1, max)", 0, 0);
    VX_IPROP(math::lcm(imax, imax) == imax, "lcm(max, max)", 0, 0);
    VX_IPROP(math::lcm(imax, I(0)) == 0, "lcm(max, 0)", 0, 0);
    VX_IPROP(math::lcm(I(0), imax) == 0, "lcm(0, max)", 0, 0);

    // powers of two
    for (int k = 0; k < L::digits; ++k)
    {
        for (int j = 0; j <= k; ++j)
        {
            const I pk = static_cast<I>(static_cast<I>(1) << k), pj = static_cast<I>(static_cast<I>(1) << j);
            VX_IPROP(math::gcd(pk, pj) == pj, "gcd(2^k, 2^j)", k, j);
            VX_IPROP(math::gcd(pj, pk) == pj, "gcd(2^j, 2^k)", k, j);
            VX_IPROP(math::lcm(pk, pj) == pk, "lcm(2^k, 2^j)", k, j);
        }
    }

    // Fibonacci: the worst case for Euclid, and gcd(F(a), F(b)) == F(gcd(a, b))
    std::vector<ull> f;
    f.push_back(0);
    f.push_back(1);
    for (;;)
    {
        const ull nx = f[f.size() - 1] + f[f.size() - 2];
        if (nx < f.back() || nx > mx)
        {
            break;
        }
        f.push_back(nx);
    }
    for (size_t a = 0; a < f.size(); ++a)
    {
        for (size_t b = 0; b < f.size(); ++b)
        {
            const ull want = f[static_cast<size_t>(euclid(a, b))];
            VX_IPROP(static_cast<ull>(math::gcd(static_cast<I>(f[a]), static_cast<I>(f[b]))) == want, "gcd of Fibonacci numbers", a, b);
        }
    }
    for (size_t a = 1; a + 1 < f.size(); ++a)
    {
        if (f[a] <= mx / f[a + 1])
        {
            VX_IPROP(static_cast<ull>(math::lcm(static_cast<I>(f[a]), static_cast<I>(f[a + 1]))) == f[a] * f[a + 1],
                "lcm of consecutive Fibonacci numbers", a, 0);
        }
    }

    // the largest lcm that still fits: n * (n + 1) <= max
    ull lo = 1, hi = 4294967295ull;
    while (lo < hi)
    {
        const ull mid = lo + (hi - lo + 1) / 2;
        if (mid * (mid + 1) <= mx)
        {
            lo = mid;
        }
        else
        {
            hi = mid - 1;
        }
    }
    const I n = static_cast<I>(lo);
    VX_IPROP(math::gcd(n, static_cast<I>(n + 1)) == 1, "gcd(n, n + 1)", lo, 0);
    VX_IPROP(static_cast<ull>(math::lcm(n, static_cast<I>(n + 1))) == lo * (lo + 1), "lcm at the overflow boundary", lo, 0);

    // dense small range against Euclid
    for (int a = 0; a <= 60; ++a)
    {
        for (int b = 0; b <= 60; ++b)
        {
            const ull ua = static_cast<ull>(a);
            const ull ub = static_cast<ull>(b);
            const ull g = euclid(ua, ub);
            VX_IPROP(static_cast<ull>(math::gcd(static_cast<I>(a), static_cast<I>(b))) == g, "gcd small", a, b);
            if (a != 0 && b != 0)
            {
                const ull want = ua / g * ub;
                if (want <= mx)
                {
                    VX_IPROP(static_cast<ull>(math::lcm(static_cast<I>(a), static_cast<I>(b))) == want, "lcm small", a, b);
                }
            }
        }
    }
    return true;
}

template <typename I>
bool is_pow2_edges()
{
    typedef std::numeric_limits<I> L;
    VX_IPROP(!math::is_pow2(static_cast<I>(0)), "is_pow2(0)", 0, 0);
    VX_IPROP(math::is_pow2(static_cast<I>(1)), "is_pow2(1)", 1, 0);
    VX_IPROP(!math::is_pow2(L::max()), "is_pow2(max)", 0, 0);
    for (int k = 0; k < L::digits; ++k)
    {
        const I p = static_cast<I>(static_cast<I>(1) << k);
        VX_IPROP(math::is_pow2(p), "2^k", k, 0);
        if (k >= 2)
        {
            VX_IPROP(!math::is_pow2(static_cast<I>(p - 1)), "2^k - 1", k, 0);
        }
        if (k >= 1)
        {
            VX_IPROP(!math::is_pow2(static_cast<I>(p + 1)), "2^k + 1", k, 0);
        }
    }
    if (!L::is_signed)
    {
        VX_IPROP(math::is_pow2(static_cast<I>(static_cast<I>(1) << (L::digits - 1))), "top bit of an unsigned type", 0, 0);
    }
    const ull top = static_cast<ull>(L::max()) < 65535ull ? static_cast<ull>(L::max()) : 65535ull;
    for (ull v = 0; v <= top; ++v)
    {
        VX_IPROP(math::is_pow2(static_cast<I>(v)) == (v != 0 && (v & (v - 1)) == 0), "is_pow2 over every small value", v, 0);
    }
    return true;
}

template <typename I>
bool int_utility_edges()
{
    typedef std::numeric_limits<I> L;
    const I vals[] = { static_cast<I>(0), static_cast<I>(1), static_cast<I>(2), static_cast<I>(L::max() / 2),
        static_cast<I>(L::max() - 1), L::max(), static_cast<I>(L::min() + 1), L::min() };

    for (size_t i = 0; i < 8; ++i)
    {
        for (size_t j = 0; j < 8; ++j)
        {
            const I a = vals[i], b = vals[j];
            VX_IPROP(math::min(a, b) == (b < a ? b : a), "min", a, b);
            VX_IPROP(math::max(a, b) == (a < b ? b : a), "max", a, b);
            const I lo = a < b ? a : b, hi = a < b ? b : a;
            for (size_t k = 0; k < 8; ++k)
            {
                const I x = vals[k];
                VX_IPROP(math::clamp(x, lo, hi) == (x < lo ? lo : (x > hi ? hi : x)), "clamp", x, lo);
            }
        }
        const I a = vals[i];
        const long long want_sign = a > static_cast<I>(0) ? 1 : (a == static_cast<I>(0) ? 0 : -1);
        VX_IPROP(static_cast<long long>(math::sign(a)) == want_sign, "sign", a, 0);
        if (a != L::min())
        {
            const long long wa = static_cast<long long>(a);
            const long long want_abs = (L::is_signed && wa < 0) ? -wa : wa;
            VX_IPROP(static_cast<long long>(math::abs(a)) == want_abs, "abs", a, 0);
        }
    }
    for (int v = 0; v <= 10; ++v)
    {
        VX_IPROP(static_cast<long long>(math::square(static_cast<I>(v))) == static_cast<long long>(v) * v, "square", v, 0);
    }
    return true;
}

//=========================================================================
// integer arguments: must promote to double, not float (values chosen to expose that)
//=========================================================================

template <typename I, typename F>
bool for_promoted(F f)
{
    typedef std::numeric_limits<I> L;
    const I v[] = { static_cast<I>(0), static_cast<I>(1), static_cast<I>(2), static_cast<I>(3), static_cast<I>(100),
        static_cast<I>(16777217), static_cast<I>(2147483647), static_cast<I>(9007199254740993ll), static_cast<I>(-1),
        static_cast<I>(-7), L::max(), static_cast<I>(L::max() - 1), L::min(), static_cast<I>(L::min() + 1) };
    for (size_t i = 0; i < sizeof(v) / sizeof(v[0]); ++i)
    {
        if (!f(v[i]))
        {
            return false;
        }
    }
    return true;
}

#define T_UNARY_LIST(X) \
    X(sqrt) \
    X(cbrt) \
    X(exp) X(exp2) X(expm1) X(log) X(log2) X(log10) X(log1p) X(sin) X(cos) X(tan) X(asin) X(acos) \
        X(atan) X(sinh) X(cosh) X(tanh) X(asinh) X(acosh) X(atanh) X(floor) X(ceil) X(trunc) X(round)

#define T_BINARY_LIST(X) X(pow) X(atan2) X(hypot) X(fmod) X(remainder) X(fmax) X(fmin) X(copy_sign)

#define T_PROMOTE_UNARY(fn) \
    template <typename I> \
    bool promote_##fn() \
    { \
        static_assert(std::is_same<decltype(math::fn(I())), double>::value, #fn ": integers must promote to double"); \
        return for_promoted<I>([](const I i) -> bool { \
            const double a = math::fn(i); \
            const double b = math::fn(static_cast<double>(i)); \
            if (!ulp_close<double>(a, b, 0)) \
            { \
                VX_MESSAGE("  " #fn "(%lld): got %.17g, as double %.17g", static_cast<long long>(i), a, b); \
                return false; \
            } \
            return true; }); \
    }

#define T_PROMOTE_BINARY(fn) \
    template <typename I> \
    bool promote_##fn() \
    { \
        static_assert(std::is_same<decltype(math::fn(I(), I())), double>::value, #fn ": integers must promote to double"); \
        return for_promoted<I>([](const I a) -> bool { return for_promoted<I>([a](const I b) -> bool { \
                const double r = math::fn(a, b); \
                const double w = math::fn(static_cast<double>(a), static_cast<double>(b)); \
                if (!ulp_close<double>(r, w, 0)) \
                { \
                    VX_MESSAGE("  " #fn "(%lld, %lld): got %.17g, as double %.17g", static_cast<long long>(a), \
                        static_cast<long long>(b), r, w); \
                    return false; \
                } \
                return true; }); }); \
    }

T_UNARY_LIST(T_PROMOTE_UNARY)
T_BINARY_LIST(T_PROMOTE_BINARY)

template <typename I>
bool promote_all()
{
    bool ok = true;
#define T_PROMOTE_RUN(fn) ok = promote_##fn<I>() && ok;
    T_UNARY_LIST(T_PROMOTE_RUN)
    T_BINARY_LIST(T_PROMOTE_RUN)
#undef T_PROMOTE_RUN
    return ok;
}

// compile-time constexpr scenarios
T_CX(trig_special);
T_CX(trig_landmarks);
T_CX(trig_orderings);
T_CX(trig_large);
T_CX(asin_acos_edges);
T_CX(atan_edges);
T_CX(atan2_edges);
T_CX(exp_edges);
T_CX(log_edges);
T_CX(pow_special);
T_CX(pow_exact);
T_CX(hyperbolic_edges);
T_CX(root_edges);
T_CX(rounding_edges);
T_CX(modular_edges);
T_CX(fma_edges);
T_CX(manip_edges);
T_CX(light_edges);
T_CX(angle_and_constant_edges);

} // namespace

//=========================================================================
// tests
//=========================================================================

VX_TEST_CASE(math_trig_edges)
{
    VX_SECTION("special values, denormals, small-angle region");
    T_RUN(trig_special);
    VX_SECTION("landmarks: multiples of pi, 1e22, Kahan's worst case");
    T_RUN(trig_landmarks);
    VX_SECTION("ordering across pi and pi/2, tan poles, symmetry");
    T_RUN(trig_orderings);
    VX_SECTION("every power of two");
    T_RUN(trig_large);
    VX_SECTION("edge points vs std");
    VX_SOFT_CHECK(trig_diff<float>());
    VX_SOFT_CHECK(trig_diff<double>());
}

VX_TEST_CASE(math_inverse_trig_edges)
{
    T_RUN(asin_acos_edges);
    T_RUN(atan_edges);
    T_RUN(atan2_edges);
    VX_SOFT_CHECK(unit_diff<float>());
    VX_SOFT_CHECK(unit_diff<double>());
}

VX_TEST_CASE(math_exp_log_edges)
{
    VX_SECTION("exp family: thresholds, denormals, exact integers");
    T_RUN(exp_edges);
    VX_SECTION("log family: powers of two and ten, accuracy near 1");
    T_RUN(log_edges);
    VX_SECTION("edge points vs std");
    VX_SOFT_CHECK(exp_diff<float>());
    VX_SOFT_CHECK(exp_diff<double>());
    VX_SOFT_CHECK(log_diff<float>());
    VX_SOFT_CHECK(log_diff<double>());
}

VX_TEST_CASE(math_pow_edges)
{
    VX_SECTION("Annex F special values");
    T_RUN(pow_special);
    VX_SECTION("exact results");
    T_RUN(pow_exact);
    VX_SECTION("edge pairs vs std (also atan2, hypot, fmod, remainder, fmin, fmax, copy_sign)");
    VX_SOFT_CHECK(binary_diff<float>());
    VX_SOFT_CHECK(binary_diff<double>());
}

VX_TEST_CASE(math_hyperbolic_edges)
{
    T_RUN(hyperbolic_edges);
    VX_SOFT_CHECK(hyperbolic_diff<float>());
    VX_SOFT_CHECK(hyperbolic_diff<double>());
}

VX_TEST_CASE(math_roots_rounding_modular_edges)
{
    VX_SECTION("sqrt / cbrt / hypot");
    T_RUN(root_edges);
    VX_SECTION("floor / ceil / trunc / round");
    T_RUN(rounding_edges);
    VX_SECTION("fmod / remainder");
    T_RUN(modular_edges);
    VX_SECTION("fma");
    T_RUN(fma_edges);
    VX_SECTION("frexp / ldexp / modf");
    T_RUN(manip_edges);
}

VX_TEST_CASE(math_light_edges)
{
    T_RUN(light_edges);
    T_RUN(angle_and_constant_edges);
}

VX_TEST_CASE(math_integer_edges)
{
    VX_SECTION("gcd / lcm");
    T_INT_TYPES(gcd_lcm_edges);
    VX_SECTION("is_pow2");
    T_INT_TYPES(is_pow2_edges);
    VX_SECTION("min / max / clamp / sign / abs / square");
    T_INT_TYPES(int_utility_edges);
}

VX_TEST_CASE(math_integer_arguments_promote_to_double)
{
    T_INT_TYPES(promote_all);
}

#if defined(VX_TEST_MATH_CONSTEXPR)
VX_TEST_CASE(math_constexpr_matches_runtime)
{
    VX_SOFT_CHECK(cx_differential<float>());
    VX_SOFT_CHECK(cx_differential<double>());
}
#endif

//=============================================================================
// pow2, integer and mixed type overloads
//=============================================================================

VX_TEST_CASE(test_pow2)
{
    VX_STATIC_CHECK(vx::math::pow2(0) == 1);
    VX_STATIC_CHECK(vx::math::pow2(10) == 1024);

    VX_CHECK(vx::math::pow2(std::uint64_t{ 40 }) == (std::uint64_t{ 1 } << 40));
    VX_CHECK(vx::math::pow2(3.0f) == 8.0f);
    VX_CHECK(vx::math::pow2(-1.0) == 0.5);
}

VX_TEST_CASE(test_integer_classification)
{
    VX_STATIC_CHECK(!vx::math::is_nan(1));
    VX_STATIC_CHECK(!vx::math::is_inf(1));
    VX_STATIC_CHECK(vx::math::is_finite(1));
    VX_STATIC_CHECK(vx::math::signbit(-1));
    VX_STATIC_CHECK(!vx::math::signbit(1));
    VX_STATIC_CHECK(!vx::math::signbit(1u));
}

VX_TEST_CASE(test_integer_decomposition)
{
    int exp = 0;
    VX_CHECK(vx::math::frexp(8, &exp) == 0.5);
    VX_CHECK(exp == 4);
    VX_CHECK(vx::math::ldexp(3, 2) == 12.0);

    double whole = 0.0;
    VX_CHECK(vx::math::modf(5, &whole) == 0.0);
    VX_CHECK(whole == 5.0);
}

VX_TEST_CASE(test_mixed_type_fma_and_compare)
{
    VX_CHECK(vx::math::fma(2, 3.0f, 4.0) == 10.0);

    VX_STATIC_CHECK(vx::math::is_greater(2, 1.5));
    VX_STATIC_CHECK(vx::math::is_greater_equal(2.0f, 2));
    VX_STATIC_CHECK(vx::math::is_less(1.5f, 2));
    VX_STATIC_CHECK(vx::math::is_less_equal(2, 2.0));
    VX_STATIC_CHECK(vx::math::is_less_greater(1, 2.0f));

    VX_CHECK(vx::math::is_greater(2, 1.5));
    VX_CHECK(vx::math::is_greater_equal(2.0f, 2));
    VX_CHECK(vx::math::is_less(1.5f, 2));
    VX_CHECK(vx::math::is_less_equal(2, 2.0));
    VX_CHECK(vx::math::is_less_greater(1, 2.0f));
}

namespace {

template <typename T>
void check_sincos(const T x)
{
    T s = 0;
    T c = 0;
    vx::math::sincos(x, &s, &c);
    VX_CHECK(ulp_close(s, std::sin(x), 1));
    VX_CHECK(ulp_close(c, std::cos(x), 1));
}

template <typename T>
void sincos_edges()
{
    using L = std::numeric_limits<T>;
    const T pi = static_cast<T>(3.14159265358979323846);

    const T inputs[] = {
        T(0), T(0.5), T(1), pi / 4, pi / 2, pi, 2 * pi, T(100), T(12345.678), T(1e22),
        L::denorm_min(), L::min(), L::epsilon(), L::max(), L::infinity(), L::quiet_NaN()
    };

    for (const T x : inputs)
    {
        check_sincos(x);
        check_sincos(-x);
    }
}

// expects finite input that fits in long
template <typename T>
void check_to_integer(const T x)
{
    VX_CHECK(vx::math::lround(x) == std::lround(x));
    VX_CHECK(vx::math::llround(x) == std::llround(x));
    VX_CHECK(vx::math::lrint(x) == std::lrint(x));
    VX_CHECK(vx::math::llrint(x) == std::llrint(x));
}

template <typename T>
void check_rint(const T x)
{
    VX_CHECK(ulp_close(vx::math::rint(x), std::rint(x), 0));
    VX_CHECK(ulp_close(vx::math::nearbyint(x), std::nearbyint(x), 0));
}

template <typename T>
void rint_family_edges()
{
    using L = std::numeric_limits<T>;

    // small enough for a 32 bit long, includes ties and their neighbors
    const T small[] = {
        T(0), L::denorm_min(), L::min(), T(0.4), std::nextafter(T(0.5), T(0)), T(0.5),
        std::nextafter(T(0.5), T(1)), T(1), T(1.5), T(2.5), T(3.5), T(1000000.5), T(1073741824)
    };

    for (const T x : small)
    {
        check_rint(x);
        check_rint(-x);
        check_to_integer(x);
        check_to_integer(-x);
    }

    // values with no fraction bits left, and non-finite values
    const T integral = std::ldexp(T(1), L::digits - 1);
    const T large[] = { integral - T(0.5), integral, integral + T(1), L::max(), L::infinity(), L::quiet_NaN() };

    for (const T x : large)
    {
        check_rint(x);
        check_rint(-x);
    }
}

} // namespace

VX_TEST_CASE(math_sincos)
{
    VX_SECTION("float");
    sincos_edges<float>();

    VX_SECTION("double");
    sincos_edges<double>();

    VX_SECTION("integral");
    double s = 0.0;
    double c = 0.0;
    vx::math::sincos(1, &s, &c);
    VX_CHECK(ulp_close(s, std::sin(1.0), 1));
    VX_CHECK(ulp_close(c, std::cos(1.0), 1));
}

VX_TEST_CASE(math_rint_family)
{
    VX_SECTION("float");
    rint_family_edges<float>();

    VX_SECTION("double");
    rint_family_edges<double>();

    VX_SECTION("ties");
    // round goes away from zero, rint goes to even
    VX_CHECK(vx::math::lround(2.5) == 3);
    VX_CHECK(vx::math::lround(-2.5) == -3);
    VX_CHECK(vx::math::llround(2.5f) == 3);
    VX_CHECK(vx::math::lrint(2.5) == 2);
    VX_CHECK(vx::math::lrint(-2.5) == -2);
    VX_CHECK(vx::math::llrint(3.5f) == 4);

    VX_SECTION("integral");
    VX_CHECK(vx::math::rint(7) == 7.0);
    VX_CHECK(vx::math::nearbyint(-7) == -7.0);
    VX_CHECK(vx::math::lround(7) == 7);
    VX_CHECK(vx::math::llround(-7) == -7);
    VX_CHECK(vx::math::lrint(7) == 7);
    VX_CHECK(vx::math::llrint(-7) == -7);
}

int main(int argc, char** argv)
{
    return VX_RUN_TESTS(argc, argv);
}
