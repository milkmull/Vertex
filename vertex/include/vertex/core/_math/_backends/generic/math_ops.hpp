#pragma once

#include <cmath>

namespace vx {
namespace math {
namespace detail {

struct math_ops_generic
{
    //=========================================================================
    // Basic
    //=========================================================================

    static float absf(float x) noexcept
    {
        return std::fabs(x);
    }

    static double absd(double x) noexcept
    {
        return std::fabs(x);
    }

    static float fmodf(float x, float y) noexcept
    {
        return std::fmod(x, y);
    }

    static double fmodd(double x, double y) noexcept
    {
        return std::fmod(x, y);
    }

    static float remainderf(float x, float y) noexcept
    {
        return std::remainder(x, y);
    }

    static double remainderd(double x, double y) noexcept
    {
        return std::remainder(x, y);
    }

    static float fmaf(float x, float y, float z) noexcept
    {
        return std::fma(x, y, z);
    }

    static double fmad(double x, double y, double z) noexcept
    {
        return std::fma(x, y, z);
    }

    static float maxf(float x, float y) noexcept
    {
        return std::fmax(x, y);
    }

    static double maxd(double x, double y) noexcept
    {
        return std::fmax(x, y);
    }

    static float minf(float x, float y) noexcept
    {
        return std::fmin(x, y);
    }

    static double mind(double x, double y) noexcept
    {
        return std::fmin(x, y);
    }

    static float copysignf(float x, float y) noexcept
    {
        return std::copysign(x, y);
    }

    static double copysignd(double x, double y) noexcept
    {
        return std::copysign(x, y);
    }

    //=========================================================================
    // Exponential and logarithmic
    //=========================================================================

    static float expf(float x) noexcept
    {
        return std::exp(x);
    }

    static double expd(double x) noexcept
    {
        return std::exp(x);
    }

    static float exp2f(float x) noexcept
    {
        return std::exp2(x);
    }

    static double exp2d(double x) noexcept
    {
        return std::exp2(x);
    }

    static float expm1f(float x) noexcept
    {
        return std::expm1(x);
    }

    static double expm1d(double x) noexcept
    {
        return std::expm1(x);
    }

    static float logf(float x) noexcept
    {
        return std::log(x);
    }

    static double logd(double x) noexcept
    {
        return std::log(x);
    }

    static float log2f(float x) noexcept
    {
        return std::log2(x);
    }

    static double log2d(double x) noexcept
    {
        return std::log2(x);
    }

    static float log10f(float x) noexcept
    {
        return std::log10(x);
    }

    static double log10d(double x) noexcept
    {
        return std::log10(x);
    }

    static float log1pf(float x) noexcept
    {
        return std::log1p(x);
    }

    static double log1pd(double x) noexcept
    {
        return std::log1p(x);
    }

    //=========================================================================
    // Power
    //=========================================================================

    static float powf(float x, float y) noexcept
    {
        return std::powf(x, y);
    }

    static double powd(double x, double y) noexcept
    {
        return std::pow(x, y);
    }

    static float sqrtf(float x) noexcept
    {
        return std::sqrt(x);
    }

    static double sqrtd(double x) noexcept
    {
        return std::sqrt(x);
    }

    static float cbrtf(float x) noexcept
    {
        return std::cbrt(x);
    }

    static double cbrtd(double x) noexcept
    {
        return std::cbrt(x);
    }

    static float hypotf(float x, float y) noexcept
    {
        return std::hypot(x, y);
    }

    static double hypotd(double x, double y) noexcept
    {
        return std::hypot(x, y);
    }

    //=========================================================================
    // Trigonometric
    //=========================================================================

    static float sinf(float x) noexcept
    {
        return std::sin(x);
    }

    static double sind(double x) noexcept
    {
        return std::sin(x);
    }

    static float cosf(float x) noexcept
    {
        return std::cos(x);
    }

    static double cosd(double x) noexcept
    {
        return std::cos(x);
    }

    static float tanf(float x) noexcept
    {
        return std::tan(x);
    }

    static double tand(double x) noexcept
    {
        return std::tan(x);
    }

    static float asinf(float x) noexcept
    {
        return std::asin(x);
    }

    static double asind(double x) noexcept
    {
        return std::asin(x);
    }

    static float acosf(float x) noexcept
    {
        return std::acos(x);
    }

    static double acosd(double x) noexcept
    {
        return std::acos(x);
    }

    static float atanf(float x) noexcept
    {
        return std::atan(x);
    }

    static double atand(double x) noexcept
    {
        return std::atan(x);
    }

    static float atan2f(float x, float y) noexcept
    {
        return std::atan2(x, y);
    }

    static double atan2d(double x, double y) noexcept
    {
        return std::atan2(x, y);
    }

    //=========================================================================
    // Hyperbolic
    //=========================================================================

    static float sinhf(float x) noexcept
    {
        return std::sinh(x);
    }

    static double sinhd(double x) noexcept
    {
        return std::sinh(x);
    }

    static float coshf(float x) noexcept
    {
        return std::cosh(x);
    }

    static double coshd(double x) noexcept
    {
        return std::cosh(x);
    }

    static float tanhf(float x) noexcept
    {
        return std::tanh(x);
    }

    static double tanhd(double x) noexcept
    {
        return std::tanh(x);
    }

    static float asinhf(float x) noexcept
    {
        return std::asinh(x);
    }

    static double asinhd(double x) noexcept
    {
        return std::asinh(x);
    }

    static float acoshf(float x) noexcept
    {
        return std::acosh(x);
    }

    static double acoshd(double x) noexcept
    {
        return std::acosh(x);
    }

    static float atanhf(float x) noexcept
    {
        return std::atanh(x);
    }

    static double atanhd(double x) noexcept
    {
        return std::atanh(x);
    }

    //=========================================================================
    // Rounding
    //=========================================================================

    static float ceilf(float x) noexcept
    {
        return std::ceil(x);
    }

    static double ceild(double x) noexcept
    {
        return std::ceil(x);
    }

    static float floorf(float x) noexcept
    {
        return std::floor(x);
    }

    static double floord(double x) noexcept
    {
        return std::floor(x);
    }

    static float truncf(float x) noexcept
    {
        return std::trunc(x);
    }

    static double truncd(double x) noexcept
    {
        return std::trunc(x);
    }

    static float roundf(float x) noexcept
    {
        return std::round(x);
    }

    static double roundd(double x) noexcept
    {
        return std::round(x);
    }

    //=========================================================================
    // Decomposition
    //=========================================================================

    static float frexpf(float x, int* exp) noexcept
    {
        return std::frexp(x, exp);
    }

    static double frexpd(double x, int* exp) noexcept
    {
        return std::frexp(x, exp);
    }

    static float ldexpf(float x, int exp) noexcept
    {
        return std::ldexp(x, exp);
    }

    static double ldexpd(double x, int exp) noexcept
    {
        return std::ldexp(x, exp);
    }

    static float modff(float x, float* iptr) noexcept
    {
        return std::modf(x, iptr);
    }

    static double modfd(double x, double* iptr) noexcept
    {
        return std::modf(x, iptr);
    }

    //=========================================================================
    // Classification
    //=========================================================================

    static bool isinff(float x) noexcept
    {
        return std::isinf(x);
    }

    static bool isinfd(double x) noexcept
    {
        return std::isinf(x);
    }

    static bool isfinitef(float x) noexcept
    {
        return std::isfinite(x);
    }

    static bool isfinited(double x) noexcept
    {
        return std::isfinite(x);
    }

    static bool isnanf(float x) noexcept
    {
        return std::isnan(x);
    }

    static bool isnand(double x) noexcept
    {
        return std::isnan(x);
    }

    static bool signbitf(float x) noexcept
    {
        return std::signbit(x);
    }

    static bool signbitd(double x) noexcept
    {
        return std::signbit(x);
    }

    //=========================================================================
    // Comparison
    //=========================================================================

    static bool isgreaterf(float x, float y) noexcept
    {
        return std::isgreater(x, y);
    }

    static bool isgreaterd(double x, double y) noexcept
    {
        return std::isgreater(x, y);
    }

    static bool isgreaterequalf(float x, float y) noexcept
    {
        return std::isgreaterequal(x, y);
    }

    static bool isgreaterequald(double x, double y) noexcept
    {
        return std::isgreaterequal(x, y);
    }

    static bool islessf(float x, float y) noexcept
    {
        return std::isless(x, y);
    }

    static bool islessd(double x, double y) noexcept
    {
        return std::isless(x, y);
    }

    static bool islessequalf(float x, float y) noexcept
    {
        return std::islessequal(x, y);
    }

    static bool islessequald(double x, double y) noexcept
    {
        return std::islessequal(x, y);
    }

    static bool islessgreaterf(float x, float y) noexcept
    {
        return std::islessgreater(x, y);
    }

    static bool islessgreaterd(double x, double y) noexcept
    {
        return std::islessgreater(x, y);
    }
};

} // namespace detail
} // namespace math
} // namespace vx
