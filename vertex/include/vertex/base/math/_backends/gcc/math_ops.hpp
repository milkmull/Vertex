#pragma once

#include "vertex/base/math/_backends/gcc/caps.hpp"
#include "vertex/base/math/_backends/gcc/intrinsics.hpp"

namespace vx {
namespace math {
namespace detail {

template <typename Base>
struct math_ops_gcc : public Base
{
    //=========================================================================
    // Basic
    //=========================================================================

#if defined(VX_DETAIL_MATH_GCC_ABSF)

    static float abs_f(float x) noexcept
    {
        return VX_DETAIL_MATH_GCC_ABSF(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_ABSD)

    static double abs_d(double x) noexcept
    {
        return VX_DETAIL_MATH_GCC_ABSD(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_FMODF)

    static float fmod_f(float x, float y) noexcept
    {
        return VX_DETAIL_MATH_GCC_FMODF(x, y);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_FMODD)

    static double fmod_d(double x, double y) noexcept
    {
        return VX_DETAIL_MATH_GCC_FMODD(x, y);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_REMAINDERF)

    static float remainder_f(float x, float y) noexcept
    {
        return VX_DETAIL_MATH_GCC_REMAINDERF(x, y);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_REMAINDERD)

    static double remainder_d(double x, double y) noexcept
    {
        return VX_DETAIL_MATH_GCC_REMAINDERD(x, y);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_FMAF)

    static float fma_f(float x, float y, float z) noexcept
    {
        return VX_DETAIL_MATH_GCC_FMAF(x, y, z);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_FMAD)

    static double fma_d(double x, double y, double z) noexcept
    {
        return VX_DETAIL_MATH_GCC_FMAD(x, y, z);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_MAXF)

    static float max_f(float x, float y) noexcept
    {
        return VX_DETAIL_MATH_GCC_MAXF(x, y);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_MAXD)

    static double max_d(double x, double y) noexcept
    {
        return VX_DETAIL_MATH_GCC_MAXD(x, y);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_MINF)

    static float min_f(float x, float y) noexcept
    {
        return VX_DETAIL_MATH_GCC_MINF(x, y);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_MIND)

    static double min_d(double x, double y) noexcept
    {
        return VX_DETAIL_MATH_GCC_MIND(x, y);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_COPYSIGNF)

    static float copysign_f(float x, float y) noexcept
    {
        return VX_DETAIL_MATH_GCC_COPYSIGNF(x, y);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_COPYSIGND)

    static double copysign_d(double x, double y) noexcept
    {
        return VX_DETAIL_MATH_GCC_COPYSIGND(x, y);
    }

#endif

    //=========================================================================
    // Exponential and logarithmic
    //=========================================================================

#if defined(VX_DETAIL_MATH_GCC_EXPF)

    static float exp_f(float x) noexcept
    {
        return VX_DETAIL_MATH_GCC_EXPF(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_EXPD)

    static double exp_d(double x) noexcept
    {
        return VX_DETAIL_MATH_GCC_EXPD(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_EXP2F)

    static float exp2_f(float x) noexcept
    {
        return VX_DETAIL_MATH_GCC_EXP2F(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_EXP2D)

    static double exp2_d(double x) noexcept
    {
        return VX_DETAIL_MATH_GCC_EXP2D(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_EXPM1F)

    static float expm1_f(float x) noexcept
    {
        return VX_DETAIL_MATH_GCC_EXPM1F(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_EXPM1D)

    static double expm1_d(double x) noexcept
    {
        return VX_DETAIL_MATH_GCC_EXPM1D(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_LOGF)

    static float log_f(float x) noexcept
    {
        return VX_DETAIL_MATH_GCC_LOGF(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_LOGD)

    static double log_d(double x) noexcept
    {
        return VX_DETAIL_MATH_GCC_LOGD(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_LOG2F)

    static float log2_f(float x) noexcept
    {
        return VX_DETAIL_MATH_GCC_LOG2F(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_LOG2D)

    static double log2_d(double x) noexcept
    {
        return VX_DETAIL_MATH_GCC_LOG2D(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_LOG10F)

    static float log10_f(float x) noexcept
    {
        return VX_DETAIL_MATH_GCC_LOG10F(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_LOG10D)

    static double log10_d(double x) noexcept
    {
        return VX_DETAIL_MATH_GCC_LOG10D(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_LOG1PF)

    static float log1p_f(float x) noexcept
    {
        return VX_DETAIL_MATH_GCC_LOG1PF(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_LOG1PD)

    static double log1p_d(double x) noexcept
    {
        return VX_DETAIL_MATH_GCC_LOG1PD(x);
    }

#endif

    //=========================================================================
    // Power
    //=========================================================================

#if defined(VX_DETAIL_MATH_GCC_POWF)

    static float pow_f(float x, float y) noexcept
    {
        return VX_DETAIL_MATH_GCC_POWF(x, y);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_POWD)

    static double pow_d(double x, double y) noexcept
    {
        return VX_DETAIL_MATH_GCC_POWD(x, y);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_SQRTF)

    static float sqrt_f(float x) noexcept
    {
        return VX_DETAIL_MATH_GCC_SQRTF(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_SQRTD)

    static double sqrt_d(double x) noexcept
    {
        return VX_DETAIL_MATH_GCC_SQRTD(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_CBRTF)

    static float cbrt_f(float x) noexcept
    {
        return VX_DETAIL_MATH_GCC_CBRTF(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_CBRTD)

    static double cbrt_d(double x) noexcept
    {
        return VX_DETAIL_MATH_GCC_CBRTD(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_HYPOTF)

    static float hypot_f(float x, float y) noexcept
    {
        return VX_DETAIL_MATH_GCC_HYPOTF(x, y);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_HYPOTD)

    static double hypot_d(double x, double y) noexcept
    {
        return VX_DETAIL_MATH_GCC_HYPOTD(x, y);
    }

#endif

    //=========================================================================
    // Trigonometric
    //=========================================================================

#if defined(VX_DETAIL_MATH_GCC_SINF)

    static float sin_f(float x) noexcept
    {
        return VX_DETAIL_MATH_GCC_SINF(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_SIND)

    static double sin_d(double x) noexcept
    {
        return VX_DETAIL_MATH_GCC_SIND(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_COSF)

    static float cos_f(float x) noexcept
    {
        return VX_DETAIL_MATH_GCC_COSF(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_COSD)

    static double cos_d(double x) noexcept
    {
        return VX_DETAIL_MATH_GCC_COSD(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_TANF)

    static float tan_f(float x) noexcept
    {
        return VX_DETAIL_MATH_GCC_TANF(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_TAND)

    static double tan_d(double x) noexcept
    {
        return VX_DETAIL_MATH_GCC_TAND(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_ASINF)

    static float asin_f(float x) noexcept
    {
        return VX_DETAIL_MATH_GCC_ASINF(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_ASIND)

    static double asin_d(double x) noexcept
    {
        return VX_DETAIL_MATH_GCC_ASIND(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_ACOSF)

    static float acos_f(float x) noexcept
    {
        return VX_DETAIL_MATH_GCC_ACOSF(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_ACOSD)

    static double acos_d(double x) noexcept
    {
        return VX_DETAIL_MATH_GCC_ACOSD(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_ATANF)

    static float atan_f(float x) noexcept
    {
        return VX_DETAIL_MATH_GCC_ATANF(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_ATAND)

    static double atan_d(double x) noexcept
    {
        return VX_DETAIL_MATH_GCC_ATAND(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_ATAN2F)

    static float atan2_f(float x, float y) noexcept
    {
        return VX_DETAIL_MATH_GCC_ATAN2F(x, y);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_ATAN2D)

    static double atan2_d(double x, double y) noexcept
    {
        return VX_DETAIL_MATH_GCC_ATAN2D(x, y);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_SINCOSF)

    static void sincos_f(float x, float* s, float* c) noexcept
    {
        VX_DETAIL_MATH_GCC_SINCOSF(x, s, c);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_SINCOSD)

    static void sincos_d(double x, double* s, double* c) noexcept
    {
        VX_DETAIL_MATH_GCC_SINCOSD(x, s, c);
    }

#endif

    //=========================================================================
    // Hyperbolic
    //=========================================================================

#if defined(VX_DETAIL_MATH_GCC_SINHF)

    static float sinh_f(float x) noexcept
    {
        return VX_DETAIL_MATH_GCC_SINHF(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_SINHD)

    static double sinh_d(double x) noexcept
    {
        return VX_DETAIL_MATH_GCC_SINHD(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_COSHF)

    static float cosh_f(float x) noexcept
    {
        return VX_DETAIL_MATH_GCC_COSHF(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_COSHD)

    static double cosh_d(double x) noexcept
    {
        return VX_DETAIL_MATH_GCC_COSHD(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_TANHF)

    static float tanh_f(float x) noexcept
    {
        return VX_DETAIL_MATH_GCC_TANHF(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_TANHD)

    static double tanh_d(double x) noexcept
    {
        return VX_DETAIL_MATH_GCC_TANHD(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_ASINHF)

    static float asinh_f(float x) noexcept
    {
        return VX_DETAIL_MATH_GCC_ASINHF(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_ASINHD)

    static double asinh_d(double x) noexcept
    {
        return VX_DETAIL_MATH_GCC_ASINHD(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_ACOSHF)

    static float acosh_f(float x) noexcept
    {
        return VX_DETAIL_MATH_GCC_ACOSHF(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_ACOSHD)

    static double acosh_d(double x) noexcept
    {
        return VX_DETAIL_MATH_GCC_ACOSHD(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_ATANHF)

    static float atanh_f(float x) noexcept
    {
        return VX_DETAIL_MATH_GCC_ATANHF(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_ATANHD)

    static double atanh_d(double x) noexcept
    {
        return VX_DETAIL_MATH_GCC_ATANHD(x);
    }

#endif

    //=========================================================================
    // Rounding
    //=========================================================================

#if defined(VX_DETAIL_MATH_GCC_CEILF)

    static float ceil_f(float x) noexcept
    {
        return VX_DETAIL_MATH_GCC_CEILF(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_CEILD)

    static double ceil_d(double x) noexcept
    {
        return VX_DETAIL_MATH_GCC_CEILD(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_FLOORF)

    static float floor_f(float x) noexcept
    {
        return VX_DETAIL_MATH_GCC_FLOORF(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_FLOORD)

    static double floor_d(double x) noexcept
    {
        return VX_DETAIL_MATH_GCC_FLOORD(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_TRUNCF)

    static float trunc_f(float x) noexcept
    {
        return VX_DETAIL_MATH_GCC_TRUNCF(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_TRUNCD)

    static double trunc_d(double x) noexcept
    {
        return VX_DETAIL_MATH_GCC_TRUNCD(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_ROUNDF)

    static float round_f(float x) noexcept
    {
        return VX_DETAIL_MATH_GCC_ROUNDF(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_ROUNDD)

    static double round_d(double x) noexcept
    {
        return VX_DETAIL_MATH_GCC_ROUNDD(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_RINTF)

    static float rint_f(float x) noexcept
    {
        return VX_DETAIL_MATH_GCC_RINTF(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_RINTD)

    static double rint_d(double x) noexcept
    {
        return VX_DETAIL_MATH_GCC_RINTD(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_NEARBYINTF)

    static float nearbyint_f(float x) noexcept
    {
        return VX_DETAIL_MATH_GCC_NEARBYINTF(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_NEARBYINTD)

    static double nearbyint_d(double x) noexcept
    {
        return VX_DETAIL_MATH_GCC_NEARBYINTD(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_LROUNDF)

    static long lround_f(float x) noexcept
    {
        return VX_DETAIL_MATH_GCC_LROUNDF(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_LROUNDD)

    static long lround_d(double x) noexcept
    {
        return VX_DETAIL_MATH_GCC_LROUNDD(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_LLROUNDF)

    static long long llround_f(float x) noexcept
    {
        return VX_DETAIL_MATH_GCC_LLROUNDF(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_LLROUNDD)

    static long long llround_d(double x) noexcept
    {
        return VX_DETAIL_MATH_GCC_LLROUNDD(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_LRINTF)

    static long lrint_f(float x) noexcept
    {
        return VX_DETAIL_MATH_GCC_LRINTF(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_LRINTD)

    static long lrint_d(double x) noexcept
    {
        return VX_DETAIL_MATH_GCC_LRINTD(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_LLRINTF)

    static long long llrint_f(float x) noexcept
    {
        return VX_DETAIL_MATH_GCC_LLRINTF(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_LLRINTD)

    static long long llrint_d(double x) noexcept
    {
        return VX_DETAIL_MATH_GCC_LLRINTD(x);
    }

#endif

    //=========================================================================
    // Decomposition
    //=========================================================================

#if defined(VX_DETAIL_MATH_GCC_FREXPF)

    static float frexp_f(float x, int* exp) noexcept
    {
        return VX_DETAIL_MATH_GCC_FREXPF(x, exp);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_FREXPD)

    static double frexp_d(double x, int* exp) noexcept
    {
        return VX_DETAIL_MATH_GCC_FREXPD(x, exp);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_LDEXPF)

    static float ldexp_f(float x, int exp) noexcept
    {
        return VX_DETAIL_MATH_GCC_LDEXPF(x, exp);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_LDEXPD)

    static double ldexp_d(double x, int exp) noexcept
    {
        return VX_DETAIL_MATH_GCC_LDEXPD(x, exp);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_MODFF)

    static float modf_f(float x, float* iptr) noexcept
    {
        return VX_DETAIL_MATH_GCC_MODFF(x, iptr);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_MODFD)

    static double modf_d(double x, double* iptr) noexcept
    {
        return VX_DETAIL_MATH_GCC_MODFD(x, iptr);
    }

#endif

    //=========================================================================
    // Classification
    //=========================================================================

#if defined(VX_DETAIL_MATH_GCC_ISINFF)

    static bool isinf_f(float x) noexcept
    {
        return VX_DETAIL_MATH_GCC_ISINFF(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_ISINFD)

    static bool isinf_d(double x) noexcept
    {
        return VX_DETAIL_MATH_GCC_ISINFD(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_ISFINITEF)

    static bool isfinite_f(float x) noexcept
    {
        return VX_DETAIL_MATH_GCC_ISFINITEF(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_ISFINITED)

    static bool isfinite_d(double x) noexcept
    {
        return VX_DETAIL_MATH_GCC_ISFINITED(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_ISNANF)

    static bool isnan_f(float x) noexcept
    {
        return VX_DETAIL_MATH_GCC_ISNANF(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_ISNAND)

    static bool isnan_d(double x) noexcept
    {
        return VX_DETAIL_MATH_GCC_ISNAND(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_SIGNBITF)

    static bool signbit_f(float x) noexcept
    {
        return VX_DETAIL_MATH_GCC_SIGNBITF(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_SIGNBITD)

    static bool signbit_d(double x) noexcept
    {
        return VX_DETAIL_MATH_GCC_SIGNBITD(x);
    }

#endif

    //=========================================================================
    // Comparison
    //=========================================================================

#if defined(VX_DETAIL_MATH_GCC_ISGREATERF)

    static bool isgreater_f(float x, float y) noexcept
    {
        return VX_DETAIL_MATH_GCC_ISGREATERF(x, y);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_ISGREATERD)

    static bool isgreater_d(double x, double y) noexcept
    {
        return VX_DETAIL_MATH_GCC_ISGREATERD(x, y);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_ISGREATEREQUALF)

    static bool isgreaterequal_f(float x, float y) noexcept
    {
        return VX_DETAIL_MATH_GCC_ISGREATEREQUALF(x, y);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_ISGREATEREQUALD)

    static bool isgreaterequal_d(double x, double y) noexcept
    {
        return VX_DETAIL_MATH_GCC_ISGREATEREQUALD(x, y);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_ISLESSF)

    static bool isless_f(float x, float y) noexcept
    {
        return VX_DETAIL_MATH_GCC_ISLESSF(x, y);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_ISLESSD)

    static bool isless_d(double x, double y) noexcept
    {
        return VX_DETAIL_MATH_GCC_ISLESSD(x, y);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_ISLESSEQUALF)

    static bool islessequal_f(float x, float y) noexcept
    {
        return VX_DETAIL_MATH_GCC_ISLESSEQUALF(x, y);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_ISLESSEQUALD)

    static bool islessequal_d(double x, double y) noexcept
    {
        return VX_DETAIL_MATH_GCC_ISLESSEQUALD(x, y);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_ISLESSGREATERF)

    static bool islessgreater_f(float x, float y) noexcept
    {
        return VX_DETAIL_MATH_GCC_ISLESSGREATERF(x, y);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_ISLESSGREATERD)

    static bool islessgreater_d(double x, double y) noexcept
    {
        return VX_DETAIL_MATH_GCC_ISLESSGREATERD(x, y);
    }

#endif
};

template <typename Base>
struct math_compiler_ops : math_ops_gcc<Base>
{};

} // namespace detail
} // namespace math
} // namespace vx
