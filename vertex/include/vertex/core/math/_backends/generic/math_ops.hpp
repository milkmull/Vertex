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

    static float abs_f(float x) noexcept
    {
        return std::fabs(x);
    }

    static double abs_d(double x) noexcept
    {
        return std::fabs(x);
    }

    static float fmod_f(float x, float y) noexcept
    {
        return std::fmod(x, y);
    }

    static double fmod_d(double x, double y) noexcept
    {
        return std::fmod(x, y);
    }

    static float remainder_f(float x, float y) noexcept
    {
        return std::remainder(x, y);
    }

    static double remainder_d(double x, double y) noexcept
    {
        return std::remainder(x, y);
    }

    static float fma_f(float x, float y, float z) noexcept
    {
        return std::fma(x, y, z);
    }

    static double fma_d(double x, double y, double z) noexcept
    {
        return std::fma(x, y, z);
    }

    static float max_f(float x, float y) noexcept
    {
        return std::fmax(x, y);
    }

    static double max_d(double x, double y) noexcept
    {
        return std::fmax(x, y);
    }

    static float min_f(float x, float y) noexcept
    {
        return std::fmin(x, y);
    }

    static double min_d(double x, double y) noexcept
    {
        return std::fmin(x, y);
    }

    static float copysign_f(float x, float y) noexcept
    {
        return std::copysign(x, y);
    }

    static double copysign_d(double x, double y) noexcept
    {
        return std::copysign(x, y);
    }

    //=========================================================================
    // Exponential and logarithmic
    //=========================================================================

    static float exp_f(float x) noexcept
    {
        return std::exp(x);
    }

    static double exp_d(double x) noexcept
    {
        return std::exp(x);
    }

    static float exp2_f(float x) noexcept
    {
        return std::exp2(x);
    }

    static double exp2_d(double x) noexcept
    {
        return std::exp2(x);
    }

    static float expm1_f(float x) noexcept
    {
        return std::expm1(x);
    }

    static double expm1_d(double x) noexcept
    {
        return std::expm1(x);
    }

    static float log_f(float x) noexcept
    {
        return std::log(x);
    }

    static double log_d(double x) noexcept
    {
        return std::log(x);
    }

    static float log2_f(float x) noexcept
    {
        return std::log2(x);
    }

    static double log2_d(double x) noexcept
    {
        return std::log2(x);
    }

    static float log10_f(float x) noexcept
    {
        return std::log10(x);
    }

    static double log10_d(double x) noexcept
    {
        return std::log10(x);
    }

    static float log1p_f(float x) noexcept
    {
        return std::log1p(x);
    }

    static double log1p_d(double x) noexcept
    {
        return std::log1p(x);
    }

    //=========================================================================
    // Power
    //=========================================================================

    static float pow_f(float x, float y) noexcept
    {
        return std::pow(x, y);
    }

    static double pow_d(double x, double y) noexcept
    {
        return std::pow(x, y);
    }

    static float sqrt_f(float x) noexcept
    {
        return std::sqrt(x);
    }

    static double sqrt_d(double x) noexcept
    {
        return std::sqrt(x);
    }

    static float cbrt_f(float x) noexcept
    {
        return std::cbrt(x);
    }

    static double cbrt_d(double x) noexcept
    {
        return std::cbrt(x);
    }

    static float hypot_f(float x, float y) noexcept
    {
        return std::hypot(x, y);
    }

    static double hypot_d(double x, double y) noexcept
    {
        return std::hypot(x, y);
    }

    //=========================================================================
    // Trigonometric
    //=========================================================================

    static float sin_f(float x) noexcept
    {
        return std::sin(x);
    }

    static double sin_d(double x) noexcept
    {
        return std::sin(x);
    }

    static float cos_f(float x) noexcept
    {
        return std::cos(x);
    }

    static double cos_d(double x) noexcept
    {
        return std::cos(x);
    }

    static float tan_f(float x) noexcept
    {
        return std::tan(x);
    }

    static double tan_d(double x) noexcept
    {
        return std::tan(x);
    }

    static float asin_f(float x) noexcept
    {
        return std::asin(x);
    }

    static double asin_d(double x) noexcept
    {
        return std::asin(x);
    }

    static float acos_f(float x) noexcept
    {
        return std::acos(x);
    }

    static double acos_d(double x) noexcept
    {
        return std::acos(x);
    }

    static float atan_f(float x) noexcept
    {
        return std::atan(x);
    }

    static double atan_d(double x) noexcept
    {
        return std::atan(x);
    }

    static float atan2_f(float x, float y) noexcept
    {
        return std::atan2(x, y);
    }

    static double atan2_d(double x, double y) noexcept
    {
        return std::atan2(x, y);
    }

    static void sincos_f(float x, float* s, float* c) noexcept
    {
        *s = std::sin(x);
        *c = std::cos(x);
    }

    static void sincos_d(double x, double* s, double* c) noexcept
    {
        *s = std::sin(x);
        *c = std::cos(x);
    }

    //=========================================================================
    // Hyperbolic
    //=========================================================================

    static float sinh_f(float x) noexcept
    {
        return std::sinh(x);
    }

    static double sinh_d(double x) noexcept
    {
        return std::sinh(x);
    }

    static float cosh_f(float x) noexcept
    {
        return std::cosh(x);
    }

    static double cosh_d(double x) noexcept
    {
        return std::cosh(x);
    }

    static float tanh_f(float x) noexcept
    {
        return std::tanh(x);
    }

    static double tanh_d(double x) noexcept
    {
        return std::tanh(x);
    }

    static float asinh_f(float x) noexcept
    {
        return std::asinh(x);
    }

    static double asinh_d(double x) noexcept
    {
        return std::asinh(x);
    }

    static float acosh_f(float x) noexcept
    {
        return std::acosh(x);
    }

    static double acosh_d(double x) noexcept
    {
        return std::acosh(x);
    }

    static float atanh_f(float x) noexcept
    {
        return std::atanh(x);
    }

    static double atanh_d(double x) noexcept
    {
        return std::atanh(x);
    }

    //=========================================================================
    // Rounding
    //=========================================================================

    static float ceil_f(float x) noexcept
    {
        return std::ceil(x);
    }

    static double ceil_d(double x) noexcept
    {
        return std::ceil(x);
    }

    static float floor_f(float x) noexcept
    {
        return std::floor(x);
    }

    static double floor_d(double x) noexcept
    {
        return std::floor(x);
    }

    static float trunc_f(float x) noexcept
    {
        return std::trunc(x);
    }

    static double trunc_d(double x) noexcept
    {
        return std::trunc(x);
    }

    static float round_f(float x) noexcept
    {
        return std::round(x);
    }

    static double round_d(double x) noexcept
    {
        return std::round(x);
    }

    static float rint_f(float x) noexcept
    {
        return std::rint(x);
    }

    static double rint_d(double x) noexcept
    {
        return std::rint(x);
    }

    static float nearbyint_f(float x) noexcept
    {
        return std::nearbyint(x);
    }

    static double nearbyint_d(double x) noexcept
    {
        return std::nearbyint(x);
    }

    static long lround_f(float x) noexcept
    {
        return std::lround(x);
    }

    static long lround_d(double x) noexcept
    {
        return std::lround(x);
    }

    static long long llround_f(float x) noexcept
    {
        return std::llround(x);
    }

    static long long llround_d(double x) noexcept
    {
        return std::llround(x);
    }

    static long lrint_f(float x) noexcept
    {
        return std::lrint(x);
    }

    static long lrint_d(double x) noexcept
    {
        return std::lrint(x);
    }

    static long long llrint_f(float x) noexcept
    {
        return std::llrint(x);
    }

    static long long llrint_d(double x) noexcept
    {
        return std::llrint(x);
    }

    //=========================================================================
    // Decomposition
    //=========================================================================

    static float frexp_f(float x, int* exp) noexcept
    {
        return std::frexp(x, exp);
    }

    static double frexp_d(double x, int* exp) noexcept
    {
        return std::frexp(x, exp);
    }

    static float ldexp_f(float x, int exp) noexcept
    {
        return std::ldexp(x, exp);
    }

    static double ldexp_d(double x, int exp) noexcept
    {
        return std::ldexp(x, exp);
    }

    static float modf_f(float x, float* iptr) noexcept
    {
        return std::modf(x, iptr);
    }

    static double modf_d(double x, double* iptr) noexcept
    {
        return std::modf(x, iptr);
    }

    //=========================================================================
    // Classification
    //=========================================================================

    static bool isinf_f(float x) noexcept
    {
        return std::isinf(x);
    }

    static bool isinf_d(double x) noexcept
    {
        return std::isinf(x);
    }

    static bool isfinite_f(float x) noexcept
    {
        return std::isfinite(x);
    }

    static bool isfinite_d(double x) noexcept
    {
        return std::isfinite(x);
    }

    static bool isnan_f(float x) noexcept
    {
        return std::isnan(x);
    }

    static bool isnan_d(double x) noexcept
    {
        return std::isnan(x);
    }

    static bool signbit_f(float x) noexcept
    {
        return std::signbit(x);
    }

    static bool signbit_d(double x) noexcept
    {
        return std::signbit(x);
    }

    //=========================================================================
    // Comparison
    //=========================================================================

    static bool isgreater_f(float x, float y) noexcept
    {
        return std::isgreater(x, y);
    }

    static bool isgreater_d(double x, double y) noexcept
    {
        return std::isgreater(x, y);
    }

    static bool isgreaterequal_f(float x, float y) noexcept
    {
        return std::isgreaterequal(x, y);
    }

    static bool isgreaterequal_d(double x, double y) noexcept
    {
        return std::isgreaterequal(x, y);
    }

    static bool isless_f(float x, float y) noexcept
    {
        return std::isless(x, y);
    }

    static bool isless_d(double x, double y) noexcept
    {
        return std::isless(x, y);
    }

    static bool islessequal_f(float x, float y) noexcept
    {
        return std::islessequal(x, y);
    }

    static bool islessequal_d(double x, double y) noexcept
    {
        return std::islessequal(x, y);
    }

    static bool islessgreater_f(float x, float y) noexcept
    {
        return std::islessgreater(x, y);
    }

    static bool islessgreater_d(double x, double y) noexcept
    {
        return std::islessgreater(x, y);
    }
};

} // namespace detail
} // namespace math
} // namespace vx
