#pragma once

#include "vertex/core/_math/_backends/gcc/caps.hpp"
#include "vertex/core/_math/_backends/gcc/intrinsics.hpp"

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

    static float absf(float x) noexcept
    {
        return VX_DETAIL_MATH_GCC_ABSF(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_ABSD)

    static double absd(double x) noexcept
    {
        return VX_DETAIL_MATH_GCC_ABSD(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_FMODF)

    static float fmodf(float x, float y) noexcept
    {
        return VX_DETAIL_MATH_GCC_FMODF(x, y);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_FMODD)

    static double fmodd(double x, double y) noexcept
    {
        return VX_DETAIL_MATH_GCC_FMODD(x, y);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_REMAINDERF)

    static float remainderf(float x, float y) noexcept
    {
        return VX_DETAIL_MATH_GCC_REMAINDERF(x, y);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_REMAINDERD)

    static double remainderd(double x, double y) noexcept
    {
        return VX_DETAIL_MATH_GCC_REMAINDERD(x, y);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_FMAF)

    static float fmaf(float x, float y, float z) noexcept
    {
        return VX_DETAIL_MATH_GCC_FMAF(x, y, z);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_FMAD)

    static double fmad(double x, double y, double z) noexcept
    {
        return VX_DETAIL_MATH_GCC_FMAD(x, y, z);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_MAXF)

    static float maxf(float x, float y) noexcept
    {
        return VX_DETAIL_MATH_GCC_MAXF(x, y);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_MAXD)

    static double maxd(double x, double y) noexcept
    {
        return VX_DETAIL_MATH_GCC_MAXD(x, y);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_MINF)

    static float minf(float x, float y) noexcept
    {
        return VX_DETAIL_MATH_GCC_MINF(x, y);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_MIND)

    static double mind(double x, double y) noexcept
    {
        return VX_DETAIL_MATH_GCC_MIND(x, y);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_COPYSIGNF)

    static float copysignf(float x, float y) noexcept
    {
        return VX_DETAIL_MATH_GCC_COPYSIGNF(x, y);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_COPYSIGND)

    static double copysignd(double x, double y) noexcept
    {
        return VX_DETAIL_MATH_GCC_COPYSIGND(x, y);
    }

#endif

    //=========================================================================
    // Exponential and logarithmic
    //=========================================================================

#if defined(VX_DETAIL_MATH_GCC_EXPF)

    static float expf(float x) noexcept
    {
        return VX_DETAIL_MATH_GCC_EXPF(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_EXPD)

    static double expd(double x) noexcept
    {
        return VX_DETAIL_MATH_GCC_EXPD(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_EXP2F)

    static float exp2f(float x) noexcept
    {
        return VX_DETAIL_MATH_GCC_EXP2F(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_EXP2D)

    static double exp2d(double x) noexcept
    {
        return VX_DETAIL_MATH_GCC_EXP2D(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_EXPM1F)

    static float expm1f(float x) noexcept
    {
        return VX_DETAIL_MATH_GCC_EXPM1F(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_EXPM1D)

    static double expm1d(double x) noexcept
    {
        return VX_DETAIL_MATH_GCC_EXPM1D(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_LOGF)

    static float logf(float x) noexcept
    {
        return VX_DETAIL_MATH_GCC_LOGF(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_LOGD)

    static double logd(double x) noexcept
    {
        return VX_DETAIL_MATH_GCC_LOGD(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_LOG2F)

    static float log2f(float x) noexcept
    {
        return VX_DETAIL_MATH_GCC_LOG2F(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_LOG2D)

    static double log2d(double x) noexcept
    {
        return VX_DETAIL_MATH_GCC_LOG2D(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_LOG10F)

    static float log10f(float x) noexcept
    {
        return VX_DETAIL_MATH_GCC_LOG10F(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_LOG10D)

    static double log10d(double x) noexcept
    {
        return VX_DETAIL_MATH_GCC_LOG10D(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_LOG1PF)

    static float log1pf(float x) noexcept
    {
        return VX_DETAIL_MATH_GCC_LOG1PF(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_LOG1PD)

    static double log1pd(double x) noexcept
    {
        return VX_DETAIL_MATH_GCC_LOG1PD(x);
    }

#endif

    //=========================================================================
    // Power
    //=========================================================================

#if defined(VX_DETAIL_MATH_GCC_POWF)

    static float powf(float x, float y) noexcept
    {
        return VX_DETAIL_MATH_GCC_POWF(x, y);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_POWD)

    static double powd(double x, double y) noexcept
    {
        return VX_DETAIL_MATH_GCC_POWD(x, y);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_SQRTF)

    static float sqrtf(float x) noexcept
    {
        return VX_DETAIL_MATH_GCC_SQRTF(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_SQRTD)

    static double sqrtd(double x) noexcept
    {
        return VX_DETAIL_MATH_GCC_SQRTD(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_CBRTF)

    static float cbrtf(float x) noexcept
    {
        return VX_DETAIL_MATH_GCC_CBRTF(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_CBRTD)

    static double cbrtd(double x) noexcept
    {
        return VX_DETAIL_MATH_GCC_CBRTD(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_HYPOTF)

    static float hypotf(float x, float y) noexcept
    {
        return VX_DETAIL_MATH_GCC_HYPOTF(x, y);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_HYPOTD)

    static double hypotd(double x, double y) noexcept
    {
        return VX_DETAIL_MATH_GCC_HYPOTD(x, y);
    }

#endif

    //=========================================================================
    // Trigonometric
    //=========================================================================

#if defined(VX_DETAIL_MATH_GCC_SINF)

    static float sinf(float x) noexcept
    {
        return VX_DETAIL_MATH_GCC_SINF(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_SIND)

    static double sind(double x) noexcept
    {
        return VX_DETAIL_MATH_GCC_SIND(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_COSF)

    static float cosf(float x) noexcept
    {
        return VX_DETAIL_MATH_GCC_COSF(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_COSD)

    static double cosd(double x) noexcept
    {
        return VX_DETAIL_MATH_GCC_COSD(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_TANF)

    static float tanf(float x) noexcept
    {
        return VX_DETAIL_MATH_GCC_TANF(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_TAND)

    static double tand(double x) noexcept
    {
        return VX_DETAIL_MATH_GCC_TAND(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_ASINF)

    static float asinf(float x) noexcept
    {
        return VX_DETAIL_MATH_GCC_ASINF(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_ASIND)

    static double asind(double x) noexcept
    {
        return VX_DETAIL_MATH_GCC_ASIND(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_ACOSF)

    static float acosf(float x) noexcept
    {
        return VX_DETAIL_MATH_GCC_ACOSF(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_ACOSD)

    static double acosd(double x) noexcept
    {
        return VX_DETAIL_MATH_GCC_ACOSD(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_ATANF)

    static float atanf(float x) noexcept
    {
        return VX_DETAIL_MATH_GCC_ATANF(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_ATAND)

    static double atand(double x) noexcept
    {
        return VX_DETAIL_MATH_GCC_ATAND(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_ATAN2F)

    static float atan2f(float x, float y) noexcept
    {
        return VX_DETAIL_MATH_GCC_ATAN2F(x, y);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_ATAN2D)

    static double atan2d(double x, double y) noexcept
    {
        return VX_DETAIL_MATH_GCC_ATAN2D(x, y);
    }

#endif

    //=========================================================================
    // Hyperbolic
    //=========================================================================

#if defined(VX_DETAIL_MATH_GCC_SINHF)

    static float sinhf(float x) noexcept
    {
        return VX_DETAIL_MATH_GCC_SINHF(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_SINHD)

    static double sinhd(double x) noexcept
    {
        return VX_DETAIL_MATH_GCC_SINHD(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_COSHF)

    static float coshf(float x) noexcept
    {
        return VX_DETAIL_MATH_GCC_COSHF(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_COSHD)

    static double coshd(double x) noexcept
    {
        return VX_DETAIL_MATH_GCC_COSHD(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_TANHF)

    static float tanhf(float x) noexcept
    {
        return VX_DETAIL_MATH_GCC_TANHF(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_TANHD)

    static double tanhd(double x) noexcept
    {
        return VX_DETAIL_MATH_GCC_TANHD(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_ASINHF)

    static float asinhf(float x) noexcept
    {
        return VX_DETAIL_MATH_GCC_ASINHF(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_ASINHD)

    static double asinhd(double x) noexcept
    {
        return VX_DETAIL_MATH_GCC_ASINHD(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_ACOSHF)

    static float acoshf(float x) noexcept
    {
        return VX_DETAIL_MATH_GCC_ACOSHF(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_ACOSHD)

    static double acoshd(double x) noexcept
    {
        return VX_DETAIL_MATH_GCC_ACOSHD(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_ATANHF)

    static float atanhf(float x) noexcept
    {
        return VX_DETAIL_MATH_GCC_ATANHF(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_ATANHD)

    static double atanhd(double x) noexcept
    {
        return VX_DETAIL_MATH_GCC_ATANHD(x);
    }

#endif

    //=========================================================================
    // Rounding
    //=========================================================================

#if defined(VX_DETAIL_MATH_GCC_CEILF)

    static float ceilf(float x) noexcept
    {
        return VX_DETAIL_MATH_GCC_CEILF(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_CEILD)

    static double ceild(double x) noexcept
    {
        return VX_DETAIL_MATH_GCC_CEILD(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_FLOORF)

    static float floorf(float x) noexcept
    {
        return VX_DETAIL_MATH_GCC_FLOORF(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_FLOORD)

    static double floord(double x) noexcept
    {
        return VX_DETAIL_MATH_GCC_FLOORD(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_TRUNCF)

    static float truncf(float x) noexcept
    {
        return VX_DETAIL_MATH_GCC_TRUNCF(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_TRUNCD)

    static double truncd(double x) noexcept
    {
        return VX_DETAIL_MATH_GCC_TRUNCD(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_ROUNDF)

    static float roundf(float x) noexcept
    {
        return VX_DETAIL_MATH_GCC_ROUNDF(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_ROUNDD)

    static double roundd(double x) noexcept
    {
        return VX_DETAIL_MATH_GCC_ROUNDD(x);
    }

#endif

    //=========================================================================
    // Decomposition
    //=========================================================================

#if defined(VX_DETAIL_MATH_GCC_FREXPF)

    static float frexpf(float x, int* exp) noexcept
    {
        return VX_DETAIL_MATH_GCC_FREXPF(x, exp);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_FREXPD)

    static double frexpd(double x, int* exp) noexcept
    {
        return VX_DETAIL_MATH_GCC_FREXPD(x, exp);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_LDEXPF)

    static float ldexpf(float x, int exp) noexcept
    {
        return VX_DETAIL_MATH_GCC_LDEXPF(x, exp);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_LDEXPD)

    static double ldexpd(double x, int exp) noexcept
    {
        return VX_DETAIL_MATH_GCC_LDEXPD(x, exp);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_MODFF)

    static float modff(float x, float* iptr) noexcept
    {
        return VX_DETAIL_MATH_GCC_MODFF(x, iptr);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_MODFD)

    static double modfd(double x, double* iptr) noexcept
    {
        return VX_DETAIL_MATH_GCC_MODFD(x, iptr);
    }

#endif

    //=========================================================================
    // Classification
    //=========================================================================

#if defined(VX_DETAIL_MATH_GCC_ISINFF)

    static bool isinff(float x) noexcept
    {
        return VX_DETAIL_MATH_GCC_ISINFF(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_ISINFD)

    static bool isinfd(double x) noexcept
    {
        return VX_DETAIL_MATH_GCC_ISINFD(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_ISFINITEF)

    static bool isfinitef(float x) noexcept
    {
        return VX_DETAIL_MATH_GCC_ISFINITEF(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_ISFINITED)

    static bool isfinited(double x) noexcept
    {
        return VX_DETAIL_MATH_GCC_ISFINITED(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_ISNANF)

    static bool isnanf(float x) noexcept
    {
        return VX_DETAIL_MATH_GCC_ISNANF(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_ISNAND)

    static bool isnand(double x) noexcept
    {
        return VX_DETAIL_MATH_GCC_ISNAND(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_SIGNBITF)

    static bool signbitf(float x) noexcept
    {
        return VX_DETAIL_MATH_GCC_SIGNBITF(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_SIGNBITD)

    static bool signbitd(double x) noexcept
    {
        return VX_DETAIL_MATH_GCC_SIGNBITD(x);
    }

#endif

    //=========================================================================
    // Comparison
    //=========================================================================

#if defined(VX_DETAIL_MATH_GCC_ISGREATERF)

    static bool isgreaterf(float x, float y) noexcept
    {
        return VX_DETAIL_MATH_GCC_ISGREATERF(x, y);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_ISGREATERD)

    static bool isgreaterd(double x, double y) noexcept
    {
        return VX_DETAIL_MATH_GCC_ISGREATERD(x, y);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_ISGREATEREQUALF)

    static bool isgreaterequalf(float x, float y) noexcept
    {
        return VX_DETAIL_MATH_GCC_ISGREATEREQUALF(x, y);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_ISGREATEREQUALD)

    static bool isgreaterequald(double x, double y) noexcept
    {
        return VX_DETAIL_MATH_GCC_ISGREATEREQUALD(x, y);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_ISLESSF)

    static bool islessf(float x, float y) noexcept
    {
        return VX_DETAIL_MATH_GCC_ISLESSF(x, y);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_ISLESSD)

    static bool islessd(double x, double y) noexcept
    {
        return VX_DETAIL_MATH_GCC_ISLESSD(x, y);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_ISLESSEQUALF)

    static bool islessequalf(float x, float y) noexcept
    {
        return VX_DETAIL_MATH_GCC_ISLESSEQUALF(x, y);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_ISLESSEQUALD)

    static bool islessequald(double x, double y) noexcept
    {
        return VX_DETAIL_MATH_GCC_ISLESSEQUALD(x, y);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_ISLESSGREATERF)

    static bool islessgreaterf(float x, float y) noexcept
    {
        return VX_DETAIL_MATH_GCC_ISLESSGREATERF(x, y);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_ISLESSGREATERD)

    static bool islessgreaterd(double x, double y) noexcept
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
