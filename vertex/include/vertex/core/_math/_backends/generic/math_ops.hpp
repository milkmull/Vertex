#pragma once

#include <cmath>

namespace vx {
namespace math {
namespace detail {

struct math_ops_generic
{
    //=========================================================================
    // Rounding
    //=========================================================================

    static inline float ceilf(float x) noexcept
    {
        return std::ceil(x);
    }

    static inline double ceild(double x) noexcept
    {
        return std::ceil(x);
    }

    static inline float floorf(float x) noexcept
    {
        return std::floor(x);
    }

    static inline double floord(double x) noexcept
    {
        return std::floor(x);
    }

    static inline float truncf(float x) noexcept
    {
        return std::trunc(x);
    }

    static inline double truncd(double x) noexcept
    {
        return std::trunc(x);
    }

    static inline float roundf(float x) noexcept
    {
        return std::round(x);
    }

    static inline double roundd(double x) noexcept
    {
        return std::round(x);
    }

    //=========================================================================
    // Basic
    //=========================================================================

    static inline float fabsf(float x) noexcept
    {
        return std::fabs(x);
    }

    static inline double fabsd(double x) noexcept
    {
        return std::fabs(x);
    }

    static inline float fmodf(float x, float y) noexcept
    {
        return std::fmod(x, y);
    }

    static inline double fmodd(double x, double y) noexcept
    {
        return std::fmod(x, y);
    }

    static inline float remainderf(float x, float y) noexcept
    {
        return std::remainder(x, y);
    }

    static inline double remainderd(double x, double y) noexcept
    {
        return std::remainder(x, y);
    }

    static inline float fmaf(float x, float y, float z) noexcept
    {
        return std::fma(x, y, z);
    }

    static inline double fmad(double x, double y, double z) noexcept
    {
        return std::fma(x, y, z);
    }

    static inline float fminf(float x, float y) noexcept
    {
        return std::fmin(x, y);
    }

    static inline double fmind(double x, double y) noexcept
    {
        return std::fmin(x, y);
    }

    static inline float fmaxf(float x, float y) noexcept
    {
        return std::fmax(x, y);
    }

    static inline double fmaxd(double x, double y) noexcept
    {
        return std::fmax(x, y);
    }

    static inline float copysignf(float x, float y) noexcept
    {
        return std::copysign(x, y);
    }

    static inline double copysignd(double x, double y) noexcept
    {
        return std::copysign(x, y);
    }

    //=========================================================================
    // Exponential and logarithmic
    //=========================================================================

    static inline float expf(float x) noexcept
    {
        return std::exp(x);
    }

    static inline double expd(double x) noexcept
    {
        return std::exp(x);
    }

    static inline float exp2f(float x) noexcept
    {
        return std::exp2(x);
    }

    static inline double exp2d(double x) noexcept
    {
        return std::exp2(x);
    }

    static inline float logf(float x) noexcept
    {
        return std::log(x);
    }

    static inline double logd(double x) noexcept
    {
        return std::log(x);
    }

    static inline float log2f(float x) noexcept
    {
        return std::log2(x);
    }

    static inline double log2d(double x) noexcept
    {
        return std::log2(x);
    }

    static inline float log10f(float x) noexcept
    {
        return std::log10(x);
    }

    static inline double log10d(double x) noexcept
    {
        return std::log10(x);
    }

    //=========================================================================
    // Power
    //=========================================================================

    static inline float powf(float x, float y) noexcept
    {
        return std::pow(x, y);
    }

    static inline double powd(double x, double y) noexcept
    {
        return std::pow(x, y);
    }

    static inline float sqrtf(float x) noexcept
    {
        return std::sqrt(x);
    }

    static inline double sqrtd(double x) noexcept
    {
        return std::sqrt(x);
    }

    static inline float hypotf(float x, float y) noexcept
    {
        return std::hypot(x, y);
    }

    static inline double hypotd(double x, double y) noexcept
    {
        return std::hypot(x, y);
    }

    //=========================================================================
    // Trigonometric
    //=========================================================================

    static inline float sinf(float x) noexcept
    {
        return std::sin(x);
    }

    static inline double sind(double x) noexcept
    {
        return std::sin(x);
    }

    static inline float cosf(float x) noexcept
    {
        return std::cos(x);
    }

    static inline double cosd(double x) noexcept
    {
        return std::cos(x);
    }

    static inline float tanf(float x) noexcept
    {
        return std::tan(x);
    }

    static inline double tand(double x) noexcept
    {
        return std::tan(x);
    }

    static inline float asinf(float x) noexcept
    {
        return std::asin(x);
    }

    static inline double asind(double x) noexcept
    {
        return std::asin(x);
    }

    static inline float acosf(float x) noexcept
    {
        return std::acos(x);
    }

    static inline double acosd(double x) noexcept
    {
        return std::acos(x);
    }

    static inline float atanf(float x) noexcept
    {
        return std::atan(x);
    }

    static inline double atand(double x) noexcept
    {
        return std::atan(x);
    }

    static inline float atan2f(float x, float y) noexcept
    {
        return std::atan2(x, y);
    }

    static inline double atan2d(double x, double y) noexcept
    {
        return std::atan2(x, y);
    }

    //=========================================================================
    // Hyperbolic
    //=========================================================================

    static inline float sinhf(float x) noexcept
    {
        return std::sinh(x);
    }

    static inline double sinhd(double x) noexcept
    {
        return std::sinh(x);
    }

    static inline float coshf(float x) noexcept
    {
        return std::cosh(x);
    }

    static inline double coshd(double x) noexcept
    {
        return std::cosh(x);
    }

    static inline float tanhf(float x) noexcept
    {
        return std::tanh(x);
    }

    static inline double tanhd(double x) noexcept
    {
        return std::tanh(x);
    }

    static inline float asinhf(float x) noexcept
    {
        return std::asinh(x);
    }

    static inline double asinhd(double x) noexcept
    {
        return std::asinh(x);
    }

    static inline float acoshf(float x) noexcept
    {
        return std::acosh(x);
    }

    static inline double acoshd(double x) noexcept
    {
        return std::acosh(x);
    }

    static inline float atanhf(float x) noexcept
    {
        return std::atanh(x);
    }

    static inline double atanhd(double x) noexcept
    {
        return std::atanh(x);
    }

    //=========================================================================
    // Decomposition
    //=========================================================================

    static inline float frexpf(float x, int* exp) noexcept
    {
        return std::frexp(x, exp);
    }

    static inline double frexpd(double x, int* exp) noexcept
    {
        return std::frexp(x, exp);
    }

    static inline float ldexpf(float x, int exp) noexcept
    {
        return std::ldexp(x, exp);
    }

    static inline double ldexpd(double x, int exp) noexcept
    {
        return std::ldexp(x, exp);
    }

    static inline float modff(float x, float* iptr) noexcept
    {
        return std::modf(x, iptr);
    }

    static inline double modfd(double x, double* iptr) noexcept
    {
        return std::modf(x, iptr);
    }

    //=========================================================================
    // Classification
    //=========================================================================

    static inline bool isnanf(float x) noexcept
    {
        return std::isnan(x);
    }

    static inline bool isnand(double x) noexcept
    {
        return std::isnan(x);
    }

    static inline bool isinff(float x) noexcept
    {
        return std::isinf(x);
    }

    static inline bool isinfd(double x) noexcept
    {
        return std::isinf(x);
    }

    static inline bool isfinitef(float x) noexcept
    {
        return std::isfinite(x);
    }

    static inline bool isfinited(double x) noexcept
    {
        return std::isfinite(x);
    }

    static inline bool isnormalf(float x) noexcept
    {
        return std::isnormal(x);
    }

    static inline bool isnormald(double x) noexcept
    {
        return std::isnormal(x);
    }

    static inline bool signbitf(float x) noexcept
    {
        return std::signbit(x);
    }

    static inline bool signbitd(double x) noexcept
    {
        return std::signbit(x);
    }

    //=========================================================================
    // Comparison
    //=========================================================================

    static inline bool isgreaterf(float x, float y) noexcept
    {
        return std::isgreater(x, y);
    }

    static inline bool isgreaterd(double x, double y) noexcept
    {
        return std::isgreater(x, y);
    }

    static inline bool isgreaterequalf(float x, float y) noexcept
    {
        return std::isgreaterequal(x, y);
    }

    static inline bool isgreaterequald(double x, double y) noexcept
    {
        return std::isgreaterequal(x, y);
    }

    static inline bool islessf(float x, float y) noexcept
    {
        return std::isless(x, y);
    }

    static inline bool islessd(double x, double y) noexcept
    {
        return std::isless(x, y);
    }

    static inline bool islessequalf(float x, float y) noexcept
    {
        return std::islessequal(x, y);
    }

    static inline bool islessequald(double x, double y) noexcept
    {
        return std::islessequal(x, y);
    }

    static inline bool islessgreaterf(float x, float y) noexcept
    {
        return std::islessgreater(x, y);
    }

    static inline bool islessgreaterd(double x, double y) noexcept
    {
        return std::islessgreater(x, y);
    }

    static inline bool isunorderedf(float x, float y) noexcept
    {
        return std::isunordered(x, y);
    }

    static inline bool isunorderedd(double x, double y) noexcept
    {
        return std::isunordered(x, y);
    }
};

} // namespace detail
} // namespace math
} // namespace vx
