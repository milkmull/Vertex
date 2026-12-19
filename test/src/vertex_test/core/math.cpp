#include <cmath>
#include <cstddef>
#include <limits>
#include <type_traits>

#include "vertex/core/math.hpp" // header under test (umbrella)
#include "vertex_test/test.hpp"

namespace {

using namespace vx;

//=========================================================================
// helpers
//=========================================================================

#define VX_TEST_CHK_LOCAL(id, ...) \
    do \
    { \
        if (!(__VA_ARGS__)) \
        { \
            return id; \
        } \
    } while (0)

template <typename T>
const char* tname();
template <>
const char* tname<float>()
{
    return "float";
}
template <>
const char* tname<double>()
{
    return "double";
}

// Equal, or within a few ulps. NaN matches NaN, infinities match exactly.
template <typename T>
bool close_to(const T a, const T b)
{
    if (std::isnan(a) || std::isnan(b))
    {
        return std::isnan(a) && std::isnan(b);
    }
    if (std::isinf(a) || std::isinf(b))
    {
        return a == b;
    }

    const T diff = std::fabs(a - b);
    const T scale = std::fmax(std::fabs(a), std::fabs(b));
    return diff <= scale * std::numeric_limits<T>::epsilon() * 8 || diff <= std::numeric_limits<T>::min();
}

template <typename T>
void report(const char* name, const T got, const T want)
{
    VX_MESSAGE("  %s<%s>: got %.17g, expected %.17g", name, tname<T>(), static_cast<double>(got), static_cast<double>(want));
}

template <typename T>
void report1(const char* name, const T x, const T got, const T want)
{
    VX_MESSAGE("  %s<%s>(%.17g): got %.17g, expected %.17g",
        name,
        tname<T>(),
        static_cast<double>(x),
        static_cast<double>(got),
        static_cast<double>(want));
}

template <typename T>
void report2(const char* name, const T x, const T y, const T got, const T want)
{
    VX_MESSAGE("  %s<%s>(%.17g, %.17g): got %.17g, expected %.17g",
        name,
        tname<T>(),
        static_cast<double>(x),
        static_cast<double>(y),
        static_cast<double>(got),
        static_cast<double>(want));
}

// Unary function: float and double against std::, return types, int promotion.
#define VX_TEST_UNARY(fn, ...) \
    VX_STATIC_CHECK((std::is_same<decltype(math::fn(1.0f)), float>::value)); \
    VX_STATIC_CHECK((std::is_same<decltype(math::fn(1.0)), double>::value)); \
    VX_STATIC_CHECK((std::is_same<decltype(math::fn(1)), double>::value)); \
    template <typename T> \
    int fn##_scenario() \
    { \
        const T xs[] = { __VA_ARGS__ }; \
        for (const T x : xs) \
        { \
            const T got = math::fn(x); \
            const T want = std::fn(x); \
            if (!close_to(got, want)) \
            { \
                report1(#fn, x, got, want); \
                return 1; \
            } \
        } \
        return 0; \
    } \
    inline int fn##_int_scenario() \
    { \
        for (int i = -2; i <= 4; ++i) \
        { \
            const double got = math::fn(i); \
            const double want = std::fn(static_cast<double>(i)); \
            if (!close_to(got, want)) \
            { \
                report1(#fn "<int>", static_cast<double>(i), got, want); \
                return 1; \
            } \
        } \
        return 0; \
    }

// Binary function: every pair from the sample list.
#define VX_TEST_BINARY(fn, ...) \
    VX_STATIC_CHECK((std::is_same<decltype(math::fn(1.0f, 1.0f)), float>::value)); \
    VX_STATIC_CHECK((std::is_same<decltype(math::fn(1.0, 1.0)), double>::value)); \
    VX_STATIC_CHECK((std::is_same<decltype(math::fn(1, 1)), double>::value)); \
    template <typename T> \
    int fn##_scenario() \
    { \
        const T xs[] = { __VA_ARGS__ }; \
        for (const T x : xs) \
        { \
            for (const T y : xs) \
            { \
                const T got = math::fn(x, y); \
                const T want = std::fn(x, y); \
                if (!close_to(got, want)) \
                { \
                    report2(#fn, x, y, got, want); \
                    return 1; \
                } \
            } \
        } \
        return 0; \
    } \
    inline int fn##_int_scenario() \
    { \
        for (int i = -2; i <= 3; ++i) \
        { \
            for (int j = -2; j <= 3; ++j) \
            { \
                const double got = math::fn(i, j); \
                const double want = std::fn(static_cast<double>(i), static_cast<double>(j)); \
                if (!close_to(got, want)) \
                { \
                    report2(#fn "<int>", static_cast<double>(i), static_cast<double>(j), got, want); \
                    return 1; \
                } \
            } \
        } \
        return 0; \
    }

#define VX_TEST_RUN_UNARY(fn) \
    do \
    { \
        VX_SOFT_CHECK(fn##_scenario<float>() == 0); \
        VX_SOFT_CHECK(fn##_scenario<double>() == 0); \
        VX_SOFT_CHECK(fn##_int_scenario() == 0); \
    } while (0)

#define VX_TEST_RUN_BINARY(fn) VX_TEST_RUN_UNARY(fn)

//=========================================================================
// the functions
//=========================================================================

// exponential
VX_TEST_UNARY(exp, -50, -1, -0.5, 0, 0.5, 1, 2, 10, 100)
VX_TEST_UNARY(exp2, -10, -1, 0, 0.5, 1, 3, 10, 100)
VX_TEST_UNARY(expm1, -10, -1e-5, 0, 1e-5, 1, 5)
VX_TEST_UNARY(log, -1, 0, 1e-10, 0.5, 1, 2, 10, 1e10)
VX_TEST_UNARY(log2, -1, 0, 1e-10, 0.5, 1, 2, 10, 1e10)
VX_TEST_UNARY(log10, -1, 0, 1e-10, 0.5, 1, 2, 10, 1e10)
VX_TEST_UNARY(log1p, -2, -1, -0.5, 0, 1e-5, 1, 100)

// power
VX_TEST_UNARY(sqrt, -1, 0, 0.25, 1, 2, 100, 1e10)
VX_TEST_UNARY(cbrt, -27, -1, 0, 0.001, 1, 2, 27, 1e10)
VX_TEST_BINARY(pow, -2, 0, 0.5, 1, 2, 3)
VX_TEST_BINARY(hypot, -3, 0, 4, 1e10)

// trigonometric
VX_TEST_UNARY(sin, -10, -3.14159, -1, -0.5, 0, 0.5, 1, 1.5707963, 3, 10, 100)
VX_TEST_UNARY(cos, -10, -3.14159, -1, -0.5, 0, 0.5, 1, 1.5707963, 3, 10, 100)
VX_TEST_UNARY(tan, -10, -3.14159, -1, -0.5, 0, 0.5, 1, 1.5707963, 3, 10, 100)
VX_TEST_UNARY(asin, -2, -1, -0.5, 0, 0.5, 1, 2)
VX_TEST_UNARY(acos, -2, -1, -0.5, 0, 0.5, 1, 2)
VX_TEST_UNARY(atan, -1e10, -2, -1, 0, 0.5, 1, 2, 1e10)
VX_TEST_BINARY(atan2, -2, -1, 0, 1, 2)

// hyperbolic
VX_TEST_UNARY(sinh, -20, -1, 0, 0.5, 1, 5, 20)
VX_TEST_UNARY(cosh, -20, -1, 0, 0.5, 1, 5, 20)
VX_TEST_UNARY(tanh, -20, -1, 0, 0.5, 1, 5, 20)
VX_TEST_UNARY(asinh, -100, -1, 0, 0.5, 1, 100)
VX_TEST_UNARY(acosh, 0, 0.5, 1, 1.5, 2, 100)
VX_TEST_UNARY(atanh, -2, -1, -0.5, 0, 0.5, 1, 2)

// rounding
VX_TEST_UNARY(ceil, -2.5, -1.5, -1, -0.5, -0.25, 0, 0.25, 0.5, 1, 1.5, 2.5, 1000000.5)
VX_TEST_UNARY(floor, -2.5, -1.5, -1, -0.5, -0.25, 0, 0.25, 0.5, 1, 1.5, 2.5, 1000000.5)
VX_TEST_UNARY(trunc, -2.5, -1.5, -1, -0.5, -0.25, 0, 0.25, 0.5, 1, 1.5, 2.5, 1000000.5)
VX_TEST_UNARY(round, -2.5, -1.5, -1, -0.5, -0.25, 0, 0.25, 0.5, 1, 1.5, 2.5, 1000000.5)

// basic
VX_TEST_BINARY(fmod, -5.5, -1, 0, 0.5, 1, 3, 5.5, 10)
VX_TEST_BINARY(remainder, -5.5, -1, 0, 0.5, 1, 3, 5.5, 10)
VX_TEST_BINARY(fmax, -5.5, -1, 0, 0.5, 1, 3, 5.5, 10)
VX_TEST_BINARY(fmin, -5.5, -1, 0, 0.5, 1, 3, 5.5, 10)

template <typename T>
int fma_scenario()
{
    const T xs[] = { -3, -0.5, 0, 0.5, 2, 1e5 };
    for (const T x : xs)
    {
        for (const T y : xs)
        {
            for (const T z : xs)
            {
                const T got = math::fma(x, y, z);
                const T want = std::fma(x, y, z);
                if (!close_to(got, want))
                {
                    VX_MESSAGE("  fma<%s>(%.17g, %.17g, %.17g): got %.17g, expected %.17g",
                        tname<T>(),
                        static_cast<double>(x),
                        static_cast<double>(y),
                        static_cast<double>(z),
                        static_cast<double>(got),
                        static_cast<double>(want));
                    return 1;
                }
            }
        }
    }
    return 0;
}

VX_STATIC_CHECK((std::is_same<decltype(math::fma(1.0f, 1.0f, 1.0f)), float>::value));
VX_STATIC_CHECK((std::is_same<decltype(math::fma(1.0, 1.0, 1.0)), double>::value));
VX_STATIC_CHECK((std::is_same<decltype(math::fma(1, 1, 1)), double>::value));

// copy_sign is exact, including for zero and nan
template <typename T>
int copy_sign_scenario()
{
    const T vals[] = { 0, -T(0), 1, -1, 2.5, -2.5, std::numeric_limits<T>::infinity(), -std::numeric_limits<T>::infinity() };
    for (const T mag : vals)
    {
        for (const T sgn : vals)
        {
            const T got = math::copy_sign(mag, sgn);
            const T want = std::copysign(mag, sgn);
            if (got != want || std::signbit(got) != std::signbit(want))
            {
                report2("copy_sign", mag, sgn, got, want);
                return 1;
            }
        }
    }

    const T nan = std::numeric_limits<T>::quiet_NaN();
    if (!std::isnan(math::copy_sign(nan, T(-1))) || !std::signbit(math::copy_sign(nan, T(-1))))
    {
        return 2;
    }
    return 0;
}

VX_STATIC_CHECK((std::is_same<decltype(math::copy_sign(1.0f, 1.0f)), float>::value));
VX_STATIC_CHECK((std::is_same<decltype(math::copy_sign(1.0, 1.0)), double>::value));

// abs: value only, because the return type for int is not assumed
template <typename T>
int abs_scenario()
{
    const T vals[] = { 0, -T(0), 1, -1, 2.5, -2.5, std::numeric_limits<T>::infinity(), -std::numeric_limits<T>::infinity() };
    for (const T x : vals)
    {
        const T got = math::abs(x);
        const T want = std::fabs(x);
        if (got != want || std::signbit(got))
        {
            report1("abs", x, got, want);
            return 1;
        }
    }
    return std::isnan(math::abs(std::numeric_limits<T>::quiet_NaN())) ? 0 : 2;
}

VX_STATIC_CHECK((std::is_same<decltype(math::abs(1.0f)), float>::value));
VX_STATIC_CHECK((std::is_same<decltype(math::abs(1.0)), double>::value));

// min / max / clamp
template <typename T>
int min_max_clamp_scenario()
{
    VX_TEST_CHK_LOCAL(1, math::min(T(1), T(2)) == T(1));
    VX_TEST_CHK_LOCAL(2, math::min(T(2), T(1)) == T(1));
    VX_TEST_CHK_LOCAL(3, math::min(T(-3), T(-3)) == T(-3));
    VX_TEST_CHK_LOCAL(4, math::max(T(1), T(2)) == T(2));
    VX_TEST_CHK_LOCAL(5, math::max(T(2), T(1)) == T(2));
    VX_TEST_CHK_LOCAL(6, math::max(T(-1), T(-2)) == T(-1));

    VX_TEST_CHK_LOCAL(7, math::clamp(T(5), T(0), T(3)) == T(3));
    VX_TEST_CHK_LOCAL(8, math::clamp(T(-1), T(0), T(3)) == T(0));
    VX_TEST_CHK_LOCAL(9, math::clamp(T(2), T(0), T(3)) == T(2));
    VX_TEST_CHK_LOCAL(10, math::clamp(T(0), T(0), T(3)) == T(0));
    VX_TEST_CHK_LOCAL(11, math::clamp(T(3), T(0), T(3)) == T(3));
    VX_TEST_CHK_LOCAL(12, math::clamp(T(1), T(1), T(1)) == T(1));
    return 0;
}

//=========================================================================
// classification
//=========================================================================

VX_STATIC_CHECK((std::is_same<decltype(math::is_inf(1.0f)), bool>::value));
VX_STATIC_CHECK((std::is_same<decltype(math::is_finite(1.0)), bool>::value));
VX_STATIC_CHECK((std::is_same<decltype(math::is_nan(1.0)), bool>::value));
VX_STATIC_CHECK((std::is_same<decltype(math::signbit(1.0f)), bool>::value));

template <typename T>
int classify_scenario()
{
    typedef std::numeric_limits<T> L;
    const T vals[] = { 0, -T(0), 1, -1, L::infinity(), -L::infinity(), L::quiet_NaN(), -L::quiet_NaN(),
        L::max(), L::lowest(), L::min(), L::denorm_min(), -L::denorm_min() };

    for (const T x : vals)
    {
        if (math::is_inf(x) != std::isinf(x))
        {
            report1("is_inf", x, T(math::is_inf(x)), T(std::isinf(x)));
            return 1;
        }
        if (math::is_finite(x) != std::isfinite(x))
        {
            report1("is_finite", x, T(math::is_finite(x)), T(std::isfinite(x)));
            return 2;
        }
        if (math::is_nan(x) != std::isnan(x))
        {
            report1("is_nan", x, T(math::is_nan(x)), T(std::isnan(x)));
            return 3;
        }
        if (math::signbit(x) != std::signbit(x))
        {
            report1("signbit", x, T(math::signbit(x)), T(std::signbit(x)));
            return 4;
        }
    }
    return 0;
}

//=========================================================================
// comparison (nan-aware, like std::isgreater and friends)
//=========================================================================

VX_STATIC_CHECK((std::is_same<decltype(math::is_greater(1.0f, 1.0f)), bool>::value));
VX_STATIC_CHECK((std::is_same<decltype(math::is_less_greater(1.0, 1.0)), bool>::value));

template <typename T>
int comparison_scenario()
{
    typedef std::numeric_limits<T> L;
    const T vals[] = { -1, 0, 1, 2, L::infinity(), -L::infinity(), L::quiet_NaN() };

    for (const T x : vals)
    {
        for (const T y : vals)
        {
            if (math::is_greater(x, y) != std::isgreater(x, y))
            {
                report2("is_greater", x, y, T(0), T(0));
                return 1;
            }
            if (math::is_greater_equal(x, y) != std::isgreaterequal(x, y))
            {
                report2("is_greater_equal", x, y, T(0), T(0));
                return 2;
            }
            if (math::is_less(x, y) != std::isless(x, y))
            {
                report2("is_less", x, y, T(0), T(0));
                return 3;
            }
            if (math::is_less_equal(x, y) != std::islessequal(x, y))
            {
                report2("is_less_equal", x, y, T(0), T(0));
                return 4;
            }
            if (math::is_less_greater(x, y) != std::islessgreater(x, y))
            {
                report2("is_less_greater", x, y, T(0), T(0));
                return 5;
            }
        }
    }
    return 0;
}

//=========================================================================
// float manipulation
//=========================================================================

template <typename T>
int float_manip_scenario()
{
    const T xs[] = { -100.5, -1, -0.375, 0, 0.375, 1, 2, 1000.25, 1e10 };

    for (const T x : xs)
    {
        // frexp
        int e_got = 12345;
        int e_want = 54321;
        const T m_got = math::frexp(x, &e_got);
        const T m_want = std::frexp(x, &e_want);
        if (!close_to(m_got, m_want) || e_got != e_want)
        {
            report1("frexp", x, m_got, m_want);
            return 1;
        }
        if (x != 0 && !(std::fabs(m_got) >= T(0.5) && std::fabs(m_got) < T(1)))
        {
            return 2;
        }

        // modf
        T ip_got = 123;
        T ip_want = 321;
        const T f_got = math::modf(x, &ip_got);
        const T f_want = std::modf(x, &ip_want);
        if (!close_to(f_got, f_want) || !close_to(ip_got, ip_want))
        {
            report1("modf", x, f_got, f_want);
            return 3;
        }
        if (ip_got + f_got != x)
        {
            return 4;
        }

        // ldexp
        const int exps[] = { -5, 0, 3, 10 };
        for (const int n : exps)
        {
            const T got = math::ldexp(x, n);
            const T want = std::ldexp(x, n);
            if (!close_to(got, want))
            {
                report1("ldexp", x, got, want);
                return 5;
            }
        }
    }
    return 0;
}

VX_STATIC_CHECK((std::is_same<decltype(math::ldexp(1.0f, 1)), float>::value));
VX_STATIC_CHECK((std::is_same<decltype(math::ldexp(1.0, 1)), double>::value));

//=========================================================================
// utility
//=========================================================================

template <typename T>
int sign_square_scenario()
{
    VX_TEST_CHK_LOCAL(1, static_cast<int>(math::sign(T(-2.5))) == -1);
    VX_TEST_CHK_LOCAL(2, static_cast<int>(math::sign(T(-1))) == -1);
    VX_TEST_CHK_LOCAL(3, static_cast<int>(math::sign(T(0))) == 0);
    VX_TEST_CHK_LOCAL(4, static_cast<int>(math::sign(T(1))) == 1);
    VX_TEST_CHK_LOCAL(5, static_cast<int>(math::sign(T(2.5))) == 1);

    VX_TEST_CHK_LOCAL(6, math::square(T(3)) == T(9));
    VX_TEST_CHK_LOCAL(7, math::square(T(-2)) == T(4));
    VX_TEST_CHK_LOCAL(8, math::square(T(0)) == T(0));
    VX_TEST_CHK_LOCAL(9, math::square(T(0.5)) == T(0.25));
    return 0;
}

template <typename T>
int angle_scenario()
{
    typedef math::constants<T> C;

    VX_TEST_CHK_LOCAL(1, close_to(math::radians(T(180)), C::pi()));
    VX_TEST_CHK_LOCAL(2, close_to(math::radians(T(90)), C::half_pi()));
    VX_TEST_CHK_LOCAL(3, close_to(math::radians(T(360)), C::pi() * 2));
    VX_TEST_CHK_LOCAL(4, math::radians(T(0)) == T(0));
    VX_TEST_CHK_LOCAL(5, close_to(math::degrees(C::pi()), T(180)));
    VX_TEST_CHK_LOCAL(6, close_to(math::degrees(C::half_pi()), T(90)));
    VX_TEST_CHK_LOCAL(7, math::degrees(T(0)) == T(0));

    for (int d = -360; d <= 360; d += 15)
    {
        const T back = math::degrees(math::radians(T(d)));
        if (!(std::fabs(back - T(d)) <= T(1e-4) * (T(1) + std::fabs(T(d)))))
        {
            return 8;
        }
    }
    return 0;
}

//=========================================================================
// constants
//=========================================================================

typedef math::constants<float> cf;
typedef math::constants<double> cd;

VX_STATIC_CHECK((std::is_same<decltype(cf::pi()), float>::value));
VX_STATIC_CHECK((std::is_same<decltype(cd::pi()), double>::value));
VX_STATIC_CHECK(noexcept(cf::pi()));
VX_STATIC_CHECK(noexcept(cd::rad_to_deg()));

VX_STATIC_CHECK(cd::pi() == 3.14159265358979323846);
VX_STATIC_CHECK(cd::half_pi() == 1.57079632679489661923);
VX_STATIC_CHECK(cd::e() == 2.71828182845904523536);
VX_STATIC_CHECK(cd::deg_to_rad() == 0.0174532925199432957692);
VX_STATIC_CHECK(cd::rad_to_deg() == 57.2957795130823208768);
VX_STATIC_CHECK(cf::pi() == 3.14159265358979323846f);
VX_STATIC_CHECK(cf::half_pi() == 1.57079632679489661923f);
VX_STATIC_CHECK(cf::e() == 2.71828182845904523536f);
VX_STATIC_CHECK(cf::deg_to_rad() == 0.0174532925199432957692f);
VX_STATIC_CHECK(cf::rad_to_deg() == 57.2957795130823208768f);

// halving is exact in binary floating point
VX_STATIC_CHECK(cd::half_pi() * 2 == cd::pi());
VX_STATIC_CHECK(cf::half_pi() * 2 == cf::pi());

// the macros are plain double literals
VX_STATIC_CHECK(VX_MATH_PI == cd::pi());
VX_STATIC_CHECK(VX_MATH_E == cd::e());

} // namespace

//=========================================================================
// tests
//=========================================================================

VX_TEST_CASE(math_constants)
{
    VX_SECTION("against the C library");
    VX_CHECK(close_to(cd::pi(), std::acos(-1.0)));
    VX_CHECK(close_to(cd::half_pi(), std::asin(1.0)));
    VX_CHECK(close_to(cd::e(), std::exp(1.0)));
    VX_CHECK(close_to(cf::pi(), std::acos(-1.0f)));
    VX_CHECK(close_to(cf::e(), std::exp(1.0f)));

    VX_SECTION("conversion factors");
    VX_CHECK(close_to(cd::deg_to_rad(), cd::pi() / 180));
    VX_CHECK(close_to(cd::rad_to_deg(), 180 / cd::pi()));
    VX_CHECK(close_to(cd::deg_to_rad() * cd::rad_to_deg(), 1.0));
    VX_CHECK(close_to(cf::deg_to_rad() * cf::rad_to_deg(), 1.0f));

    VX_SECTION("trig identities");
    VX_CHECK(close_to(std::sin(cd::half_pi()), 1.0));
    VX_CHECK(std::fabs(std::cos(cd::half_pi())) < 1e-15);
    VX_CHECK(std::fabs(std::sin(cd::pi())) < 1e-15);
    VX_CHECK(close_to(std::log(cd::e()), 1.0));
}

VX_TEST_CASE(math_exponential)
{
    VX_TEST_RUN_UNARY(exp);
    VX_TEST_RUN_UNARY(exp2);
    VX_TEST_RUN_UNARY(expm1);
    VX_TEST_RUN_UNARY(log);
    VX_TEST_RUN_UNARY(log2);
    VX_TEST_RUN_UNARY(log10);
    VX_TEST_RUN_UNARY(log1p);

    VX_SECTION("known values");
    VX_CHECK(math::exp(0.0) == 1.0);
    VX_CHECK(math::log(1.0) == 0.0);
    VX_CHECK(math::exp2(10.0) == 1024.0);
    VX_CHECK(math::log2(1024.0) == 10.0);
    VX_CHECK(math::log10(1000.0) == 3.0);
    VX_CHECK(math::log(0.0) == -std::numeric_limits<double>::infinity());
    VX_CHECK(std::isnan(math::log(-1.0)));
}

VX_TEST_CASE(math_power)
{
    VX_TEST_RUN_UNARY(sqrt);
    VX_TEST_RUN_UNARY(cbrt);
    VX_TEST_RUN_BINARY(pow);
    VX_TEST_RUN_BINARY(hypot);

    VX_SECTION("known values");
    VX_CHECK(math::sqrt(16.0) == 4.0);
    VX_CHECK(math::sqrt(16) == 4.0);
    VX_CHECK(math::cbrt(-27.0) == -3.0);
    VX_CHECK(math::pow(2.0, 10.0) == 1024.0);
    VX_CHECK(math::pow(2, 10) == 1024.0);
    VX_CHECK(math::hypot(3.0, 4.0) == 5.0);
    VX_CHECK(math::hypot(3.0f, 4.0f) == 5.0f);
    VX_CHECK(std::isnan(math::sqrt(-1.0)));
}

VX_TEST_CASE(math_trigonometric)
{
    VX_TEST_RUN_UNARY(sin);
    VX_TEST_RUN_UNARY(cos);
    VX_TEST_RUN_UNARY(tan);
    VX_TEST_RUN_UNARY(asin);
    VX_TEST_RUN_UNARY(acos);
    VX_TEST_RUN_UNARY(atan);
    VX_TEST_RUN_BINARY(atan2);

    VX_SECTION("known values");
    VX_CHECK(math::sin(0.0) == 0.0);
    VX_CHECK(math::cos(0.0) == 1.0);
    VX_CHECK(math::atan2(0.0, -1.0) == cd::pi());
    VX_CHECK(close_to(math::atan2(1.0, 1.0), cd::pi() / 4));
    VX_CHECK(close_to(math::asin(1.0), cd::half_pi()));
}

VX_TEST_CASE(math_hyperbolic)
{
    VX_TEST_RUN_UNARY(sinh);
    VX_TEST_RUN_UNARY(cosh);
    VX_TEST_RUN_UNARY(tanh);
    VX_TEST_RUN_UNARY(asinh);
    VX_TEST_RUN_UNARY(acosh);
    VX_TEST_RUN_UNARY(atanh);

    VX_SECTION("known values");
    VX_CHECK(math::sinh(0.0) == 0.0);
    VX_CHECK(math::cosh(0.0) == 1.0);
    VX_CHECK(math::tanh(0.0) == 0.0);
    VX_CHECK(math::acosh(1.0) == 0.0);
}

VX_TEST_CASE(math_rounding)
{
    VX_TEST_RUN_UNARY(ceil);
    VX_TEST_RUN_UNARY(floor);
    VX_TEST_RUN_UNARY(trunc);
    VX_TEST_RUN_UNARY(round);

    VX_SECTION("exact results");
    VX_CHECK(math::ceil(1.2) == 2.0);
    VX_CHECK(math::ceil(-1.2) == -1.0);
    VX_CHECK(math::floor(1.8) == 1.0);
    VX_CHECK(math::floor(-1.2) == -2.0);
    VX_CHECK(math::trunc(1.8) == 1.0);
    VX_CHECK(math::trunc(-1.8) == -1.0);
    VX_CHECK(math::round(2.5) == 3.0); // halves round away from zero
    VX_CHECK(math::round(-2.5) == -3.0);
    VX_CHECK(math::round(0.49999) == 0.0);
}

VX_TEST_CASE(math_basic)
{
    VX_TEST_RUN_BINARY(fmod);
    VX_TEST_RUN_BINARY(remainder);
    VX_TEST_RUN_BINARY(fmax);
    VX_TEST_RUN_BINARY(fmin);

    VX_SECTION("fma");
    VX_CHECK(fma_scenario<float>() == 0);
    VX_CHECK(fma_scenario<double>() == 0);
    VX_CHECK(math::fma(2, 3, 4) == 10.0);

    VX_SECTION("copy_sign");
    VX_CHECK(copy_sign_scenario<float>() == 0);
    VX_CHECK(copy_sign_scenario<double>() == 0);

    VX_SECTION("abs");
    VX_CHECK(abs_scenario<float>() == 0);
    VX_CHECK(abs_scenario<double>() == 0);
    VX_CHECK(math::abs(-3) == 3);
    VX_CHECK(math::abs(3) == 3);

    VX_SECTION("fmod versus remainder");
    VX_CHECK(math::fmod(5.5, 2.0) == 1.5);
    VX_CHECK(math::remainder(5.5, 2.0) == -0.5); // quotient rounds to nearest

    VX_SECTION("fmax / fmin ignore a single nan");
    {
        const double nan = std::numeric_limits<double>::quiet_NaN();
        VX_CHECK(math::fmax(nan, 1.0) == 1.0);
        VX_CHECK(math::fmax(1.0, nan) == 1.0);
        VX_CHECK(math::fmin(nan, 1.0) == 1.0);
        VX_CHECK(math::fmin(1.0, nan) == 1.0);
    }
}

VX_TEST_CASE(math_float_manipulation)
{
    VX_SECTION("float");
    VX_CHECK(float_manip_scenario<float>() == 0);

    VX_SECTION("double");
    VX_CHECK(float_manip_scenario<double>() == 0);

    VX_SECTION("known values");
    {
        int e = 0;
        VX_CHECK(math::frexp(8.0, &e) == 0.5);
        VX_CHECK(e == 4);

        double ip = 0;
        VX_CHECK(math::modf(3.25, &ip) == 0.25);
        VX_CHECK(ip == 3.0);

        VX_CHECK(math::ldexp(1.0, 10) == 1024.0);
        VX_CHECK(math::ldexp(3.0f, -1) == 1.5f);
    }
}

VX_TEST_CASE(math_classification)
{
    VX_SECTION("float");
    VX_CHECK(classify_scenario<float>() == 0);

    VX_SECTION("double");
    VX_CHECK(classify_scenario<double>() == 0);

    VX_SECTION("integers are finite, never nan or inf");
    VX_CHECK(!math::is_nan(5));
    VX_CHECK(!math::is_inf(5));
    VX_CHECK(math::is_finite(5));
    VX_CHECK(math::signbit(-5));
    VX_CHECK(!math::signbit(5));
    VX_CHECK(!math::signbit(0));

    VX_SECTION("negative zero");
    VX_CHECK(math::signbit(-0.0));
    VX_CHECK(math::signbit(-0.0f));
    VX_CHECK(!math::signbit(0.0));
}

VX_TEST_CASE(math_comparison)
{
    VX_SECTION("float");
    VX_CHECK(comparison_scenario<float>() == 0);

    VX_SECTION("double");
    VX_CHECK(comparison_scenario<double>() == 0);

    VX_SECTION("nan compares false for everything but is_less_greater");
    {
        const double nan = std::numeric_limits<double>::quiet_NaN();
        VX_CHECK(!math::is_greater(nan, 1.0));
        VX_CHECK(!math::is_less(nan, 1.0));
        VX_CHECK(!math::is_less_equal(nan, nan));
        VX_CHECK(!math::is_greater_equal(nan, nan));
        VX_CHECK(!math::is_less_greater(nan, 1.0));
        VX_CHECK(!math::is_less_greater(1.0, 1.0));
        VX_CHECK(math::is_less_greater(1.0, 2.0));
    }

    VX_SECTION("integers");
    VX_CHECK(math::is_less(1, 2));
    VX_CHECK(!math::is_less(2, 2));
    VX_CHECK(math::is_less_equal(2, 2));
    VX_CHECK(math::is_greater(3, 2));
    VX_CHECK(math::is_greater_equal(2, 2));
    VX_CHECK(math::is_less_greater(1, 2));
}

VX_TEST_CASE(math_utility)
{
    VX_SECTION("min / max / clamp: int");
    VX_CHECK(min_max_clamp_scenario<int>() == 0);

    VX_SECTION("min / max / clamp: float");
    VX_CHECK(min_max_clamp_scenario<float>() == 0);

    VX_SECTION("min / max / clamp: double");
    VX_CHECK(min_max_clamp_scenario<double>() == 0);

    VX_SECTION("sign / square: int");
    VX_CHECK(sign_square_scenario<int>() == 0);

    VX_SECTION("sign / square: float");
    VX_CHECK(sign_square_scenario<float>() == 0);

    VX_SECTION("sign / square: double");
    VX_CHECK(sign_square_scenario<double>() == 0);

    VX_SECTION("radians / degrees: float");
    VX_CHECK(angle_scenario<float>() == 0);

    VX_SECTION("radians / degrees: double");
    VX_CHECK(angle_scenario<double>() == 0);

    VX_SECTION("radians / degrees: integer promotes to double");
    {
        VX_STATIC_CHECK((std::is_same<decltype(math::radians(180)), double>::value));
        VX_STATIC_CHECK((std::is_same<decltype(math::degrees(1)), double>::value));
        VX_CHECK(close_to(math::radians(180), cd::pi()));
        VX_CHECK(close_to(math::degrees(0), 0.0));
    }

    VX_SECTION("is_pow2");
    {
        VX_CHECK(!math::is_pow2(0));
        for (int i = 1; i <= 4096; ++i)
        {
            const bool expected = (i & (i - 1)) == 0;
            if (math::is_pow2(i) != expected)
            {
                VX_MESSAGE("  is_pow2(%d) should be %d", i, expected ? 1 : 0);
            }
            VX_SOFT_CHECK(math::is_pow2(i) == expected);
        }
        VX_CHECK(math::is_pow2(1 << 30));
        VX_CHECK(!math::is_pow2((1 << 30) + 1));
    }

    VX_SECTION("gcd");
    {
        VX_CHECK(math::gcd(12, 18) == 6);
        VX_CHECK(math::gcd(18, 12) == 6);
        VX_CHECK(math::gcd(7, 13) == 1);
        VX_CHECK(math::gcd(5, 5) == 5);
        VX_CHECK(math::gcd(0, 5) == 5);
        VX_CHECK(math::gcd(5, 0) == 5);
        VX_CHECK(math::gcd(1, 1000) == 1);
        VX_CHECK(math::gcd(1024, 48) == 16);
        VX_CHECK(math::gcd(270, 192) == 6);
    }

    VX_SECTION("lcm");
    {
        VX_CHECK(math::lcm(4, 6) == 12);
        VX_CHECK(math::lcm(6, 4) == 12);
        VX_CHECK(math::lcm(7, 13) == 91);
        VX_CHECK(math::lcm(5, 5) == 5);
        VX_CHECK(math::lcm(1, 9) == 9);
        VX_CHECK(math::lcm(0, 5) == 0);
        VX_CHECK(math::lcm(5, 0) == 0);
        VX_CHECK(math::lcm(21, 6) == 42);
    }

    VX_SECTION("gcd * lcm == a * b");
    {
        for (int a = 1; a <= 40; ++a)
        {
            for (int b = 1; b <= 40; ++b)
            {
                VX_SOFT_CHECK(math::gcd(a, b) * math::lcm(a, b) == a * b);
            }
        }
    }
}

int main(int argc, char** argv)
{
    return VX_RUN_TESTS(argc, argv);
}
