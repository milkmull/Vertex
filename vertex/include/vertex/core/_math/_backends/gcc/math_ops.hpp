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
    // Rounding
    //=========================================================================

#if defined(VX_DETAIL_MATH_GCC_CEILF)

    static inline float ceilf(float x) noexcept
    {
        return VX_DETAIL_MATH_GCC_CEILF(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_CEILD)

    static inline double ceild(double x) noexcept
    {
        return VX_DETAIL_MATH_GCC_CEILD(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_FLOORF)

    static inline float floorf(float x) noexcept
    {
        return VX_DETAIL_MATH_GCC_FLOORF(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_FLOORD)

    static inline double floord(double x) noexcept
    {
        return VX_DETAIL_MATH_GCC_FLOORD(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_TRUNCF)

    static inline float truncf(float x) noexcept
    {
        return VX_DETAIL_MATH_GCC_TRUNCF(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_TRUNCD)

    static inline double truncd(double x) noexcept
    {
        return VX_DETAIL_MATH_GCC_TRUNCD(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_ROUNDF)

    static inline float roundf(float x) noexcept
    {
        return VX_DETAIL_MATH_GCC_ROUNDF(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_ROUNDD)

    static inline double roundd(double x) noexcept
    {
        return VX_DETAIL_MATH_GCC_ROUNDD(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_RINTF)

    static inline float rintf(float x) noexcept
    {
        return VX_DETAIL_MATH_GCC_RINTF(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_RINTD)

    static inline double rintd(double x) noexcept
    {
        return VX_DETAIL_MATH_GCC_RINTD(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_NEARBYINTF)

    static inline float nearbyintf(float x) noexcept
    {
        return VX_DETAIL_MATH_GCC_NEARBYINTF(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_NEARBYINTD)

    static inline double nearbyintd(double x) noexcept
    {
        return VX_DETAIL_MATH_GCC_NEARBYINTD(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_LROUNDF)

    static inline long lroundf(float x) noexcept
    {
        return VX_DETAIL_MATH_GCC_LROUNDF(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_LROUNDD)

    static inline long lroundd(double x) noexcept
    {
        return VX_DETAIL_MATH_GCC_LROUNDD(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_LLROUNDF)

    static inline long long llroundf(float x) noexcept
    {
        return VX_DETAIL_MATH_GCC_LLROUNDF(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_LLROUNDD)

    static inline long long llroundd(double x) noexcept
    {
        return VX_DETAIL_MATH_GCC_LLROUNDD(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_LRINTF)

    static inline long lrintf(float x) noexcept
    {
        return VX_DETAIL_MATH_GCC_LRINTF(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_LRINTD)

    static inline long lrintd(double x) noexcept
    {
        return VX_DETAIL_MATH_GCC_LRINTD(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_LLRINTF)

    static inline long long llrintf(float x) noexcept
    {
        return VX_DETAIL_MATH_GCC_LLRINTF(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_LLRINTD)

    static inline long long llrintd(double x) noexcept
    {
        return VX_DETAIL_MATH_GCC_LLRINTD(x);
    }

#endif

    //=========================================================================
    // Basic
    //=========================================================================

#if defined(VX_DETAIL_MATH_GCC_FABSF)

    static inline float fabsf(float x) noexcept
    {
        return VX_DETAIL_MATH_GCC_FABSF(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_FABSD)

    static inline double fabsd(double x) noexcept
    {
        return VX_DETAIL_MATH_GCC_FABSD(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_FMODF)

    static inline float fmodf(float x, float y) noexcept
    {
        return VX_DETAIL_MATH_GCC_FMODF(x, y);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_FMODD)

    static inline double fmodd(double x, double y) noexcept
    {
        return VX_DETAIL_MATH_GCC_FMODD(x, y);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_REMAINDERF)

    static inline float remainderf(float x, float y) noexcept
    {
        return VX_DETAIL_MATH_GCC_REMAINDERF(x, y);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_REMAINDERD)

    static inline double remainderd(double x, double y) noexcept
    {
        return VX_DETAIL_MATH_GCC_REMAINDERD(x, y);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_REMQUOF)

    static inline float remquof(float x, float y, int* quo) noexcept
    {
        return VX_DETAIL_MATH_GCC_REMQUOF(x, y, quo);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_REMQUOD)

    static inline double remquod(double x, double y, int* quo) noexcept
    {
        return VX_DETAIL_MATH_GCC_REMQUOD(x, y, quo);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_FMAF)

    static inline float fmaf(float x, float y, float z) noexcept
    {
        return VX_DETAIL_MATH_GCC_FMAF(x, y, z);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_FMAD)

    static inline double fmad(double x, double y, double z) noexcept
    {
        return VX_DETAIL_MATH_GCC_FMAD(x, y, z);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_FMINF)

    static inline float fminf(float x, float y) noexcept
    {
        return VX_DETAIL_MATH_GCC_FMINF(x, y);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_FMIND)

    static inline double fmind(double x, double y) noexcept
    {
        return VX_DETAIL_MATH_GCC_FMIND(x, y);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_FMAXF)

    static inline float fmaxf(float x, float y) noexcept
    {
        return VX_DETAIL_MATH_GCC_FMAXF(x, y);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_FMAXD)

    static inline double fmaxd(double x, double y) noexcept
    {
        return VX_DETAIL_MATH_GCC_FMAXD(x, y);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_FDIMF)

    static inline float fdimf(float x, float y) noexcept
    {
        return VX_DETAIL_MATH_GCC_FDIMF(x, y);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_FDIMD)

    static inline double fdimd(double x, double y) noexcept
    {
        return VX_DETAIL_MATH_GCC_FDIMD(x, y);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_COPYSIGNF)

    static inline float copysignf(float x, float y) noexcept
    {
        return VX_DETAIL_MATH_GCC_COPYSIGNF(x, y);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_COPYSIGND)

    static inline double copysignd(double x, double y) noexcept
    {
        return VX_DETAIL_MATH_GCC_COPYSIGND(x, y);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_NEXTAFTERF)

    static inline float nextafterf(float x, float y) noexcept
    {
        return VX_DETAIL_MATH_GCC_NEXTAFTERF(x, y);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_NEXTAFTERD)

    static inline double nextafterd(double x, double y) noexcept
    {
        return VX_DETAIL_MATH_GCC_NEXTAFTERD(x, y);
    }

#endif

    //=========================================================================
    // Exponential and logarithmic
    //=========================================================================

#if defined(VX_DETAIL_MATH_GCC_EXPF)

    static inline float expf(float x) noexcept
    {
        return VX_DETAIL_MATH_GCC_EXPF(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_EXPD)

    static inline double expd(double x) noexcept
    {
        return VX_DETAIL_MATH_GCC_EXPD(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_EXP2F)

    static inline float exp2f(float x) noexcept
    {
        return VX_DETAIL_MATH_GCC_EXP2F(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_EXP2D)

    static inline double exp2d(double x) noexcept
    {
        return VX_DETAIL_MATH_GCC_EXP2D(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_EXPM1F)

    static inline float expm1f(float x) noexcept
    {
        return VX_DETAIL_MATH_GCC_EXPM1F(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_EXPM1D)

    static inline double expm1d(double x) noexcept
    {
        return VX_DETAIL_MATH_GCC_EXPM1D(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_LOGF)

    static inline float logf(float x) noexcept
    {
        return VX_DETAIL_MATH_GCC_LOGF(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_LOGD)

    static inline double logd(double x) noexcept
    {
        return VX_DETAIL_MATH_GCC_LOGD(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_LOG2F)

    static inline float log2f(float x) noexcept
    {
        return VX_DETAIL_MATH_GCC_LOG2F(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_LOG2D)

    static inline double log2d(double x) noexcept
    {
        return VX_DETAIL_MATH_GCC_LOG2D(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_LOG10F)

    static inline float log10f(float x) noexcept
    {
        return VX_DETAIL_MATH_GCC_LOG10F(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_LOG10D)

    static inline double log10d(double x) noexcept
    {
        return VX_DETAIL_MATH_GCC_LOG10D(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_LOG1PF)

    static inline float log1pf(float x) noexcept
    {
        return VX_DETAIL_MATH_GCC_LOG1PF(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_LOG1PD)

    static inline double log1pd(double x) noexcept
    {
        return VX_DETAIL_MATH_GCC_LOG1PD(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_LOGBF)

    static inline float logbf(float x) noexcept
    {
        return VX_DETAIL_MATH_GCC_LOGBF(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_LOGBD)

    static inline double logbd(double x) noexcept
    {
        return VX_DETAIL_MATH_GCC_LOGBD(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_ILOGBF)

    static inline int ilogbf(float x) noexcept
    {
        return VX_DETAIL_MATH_GCC_ILOGBF(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_ILOGBD)

    static inline int ilogbd(double x) noexcept
    {
        return VX_DETAIL_MATH_GCC_ILOGBD(x);
    }

#endif

    //=========================================================================
    // Power
    //=========================================================================

#if defined(VX_DETAIL_MATH_GCC_POWF)

    static inline float powf(float x, float y) noexcept
    {
        return VX_DETAIL_MATH_GCC_POWF(x, y);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_POWD)

    static inline double powd(double x, double y) noexcept
    {
        return VX_DETAIL_MATH_GCC_POWD(x, y);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_SQRTF)

    static inline float sqrtf(float x) noexcept
    {
        return VX_DETAIL_MATH_GCC_SQRTF(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_SQRTD)

    static inline double sqrtd(double x) noexcept
    {
        return VX_DETAIL_MATH_GCC_SQRTD(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_CBRTF)

    static inline float cbrtf(float x) noexcept
    {
        return VX_DETAIL_MATH_GCC_CBRTF(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_CBRTD)

    static inline double cbrtd(double x) noexcept
    {
        return VX_DETAIL_MATH_GCC_CBRTD(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_HYPOTF)

    static inline float hypotf(float x, float y) noexcept
    {
        return VX_DETAIL_MATH_GCC_HYPOTF(x, y);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_HYPOTD)

    static inline double hypotd(double x, double y) noexcept
    {
        return VX_DETAIL_MATH_GCC_HYPOTD(x, y);
    }

#endif

    //=========================================================================
    // Trigonometric
    //=========================================================================

#if defined(VX_DETAIL_MATH_GCC_SINF)

    static inline float sinf(float x) noexcept
    {
        return VX_DETAIL_MATH_GCC_SINF(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_SIND)

    static inline double sind(double x) noexcept
    {
        return VX_DETAIL_MATH_GCC_SIND(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_COSF)

    static inline float cosf(float x) noexcept
    {
        return VX_DETAIL_MATH_GCC_COSF(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_COSD)

    static inline double cosd(double x) noexcept
    {
        return VX_DETAIL_MATH_GCC_COSD(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_TANF)

    static inline float tanf(float x) noexcept
    {
        return VX_DETAIL_MATH_GCC_TANF(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_TAND)

    static inline double tand(double x) noexcept
    {
        return VX_DETAIL_MATH_GCC_TAND(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_ASINF)

    static inline float asinf(float x) noexcept
    {
        return VX_DETAIL_MATH_GCC_ASINF(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_ASIND)

    static inline double asind(double x) noexcept
    {
        return VX_DETAIL_MATH_GCC_ASIND(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_ACOSF)

    static inline float acosf(float x) noexcept
    {
        return VX_DETAIL_MATH_GCC_ACOSF(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_ACOSD)

    static inline double acosd(double x) noexcept
    {
        return VX_DETAIL_MATH_GCC_ACOSD(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_ATANF)

    static inline float atanf(float x) noexcept
    {
        return VX_DETAIL_MATH_GCC_ATANF(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_ATAND)

    static inline double atand(double x) noexcept
    {
        return VX_DETAIL_MATH_GCC_ATAND(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_ATAN2F)

    static inline float atan2f(float x, float y) noexcept
    {
        return VX_DETAIL_MATH_GCC_ATAN2F(x, y);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_ATAN2D)

    static inline double atan2d(double x, double y) noexcept
    {
        return VX_DETAIL_MATH_GCC_ATAN2D(x, y);
    }

#endif

    //=========================================================================
    // Hyperbolic
    //=========================================================================

#if defined(VX_DETAIL_MATH_GCC_SINHF)

    static inline float sinhf(float x) noexcept
    {
        return VX_DETAIL_MATH_GCC_SINHF(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_SINHD)

    static inline double sinhd(double x) noexcept
    {
        return VX_DETAIL_MATH_GCC_SINHD(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_COSHF)

    static inline float coshf(float x) noexcept
    {
        return VX_DETAIL_MATH_GCC_COSHF(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_COSHD)

    static inline double coshd(double x) noexcept
    {
        return VX_DETAIL_MATH_GCC_COSHD(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_TANHF)

    static inline float tanhf(float x) noexcept
    {
        return VX_DETAIL_MATH_GCC_TANHF(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_TANHD)

    static inline double tanhd(double x) noexcept
    {
        return VX_DETAIL_MATH_GCC_TANHD(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_ASINHF)

    static inline float asinhf(float x) noexcept
    {
        return VX_DETAIL_MATH_GCC_ASINHF(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_ASINHD)

    static inline double asinhd(double x) noexcept
    {
        return VX_DETAIL_MATH_GCC_ASINHD(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_ACOSHF)

    static inline float acoshf(float x) noexcept
    {
        return VX_DETAIL_MATH_GCC_ACOSHF(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_ACOSHD)

    static inline double acoshd(double x) noexcept
    {
        return VX_DETAIL_MATH_GCC_ACOSHD(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_ATANHF)

    static inline float atanhf(float x) noexcept
    {
        return VX_DETAIL_MATH_GCC_ATANHF(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_ATANHD)

    static inline double atanhd(double x) noexcept
    {
        return VX_DETAIL_MATH_GCC_ATANHD(x);
    }

#endif

    //=========================================================================
    // Error and gamma
    //=========================================================================

#if defined(VX_DETAIL_MATH_GCC_ERFF)

    static inline float erff(float x) noexcept
    {
        return VX_DETAIL_MATH_GCC_ERFF(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_ERFD)

    static inline double erfd(double x) noexcept
    {
        return VX_DETAIL_MATH_GCC_ERFD(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_ERFCF)

    static inline float erfcf(float x) noexcept
    {
        return VX_DETAIL_MATH_GCC_ERFCF(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_ERFCD)

    static inline double erfcd(double x) noexcept
    {
        return VX_DETAIL_MATH_GCC_ERFCD(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_TGAMMAF)

    static inline float tgammaf(float x) noexcept
    {
        return VX_DETAIL_MATH_GCC_TGAMMAF(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_TGAMMAD)

    static inline double tgammad(double x) noexcept
    {
        return VX_DETAIL_MATH_GCC_TGAMMAD(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_LGAMMAF)

    static inline float lgammaf(float x) noexcept
    {
        return VX_DETAIL_MATH_GCC_LGAMMAF(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_LGAMMAD)

    static inline double lgammad(double x) noexcept
    {
        return VX_DETAIL_MATH_GCC_LGAMMAD(x);
    }

#endif

    //=========================================================================
    // Decomposition
    //=========================================================================

#if defined(VX_DETAIL_MATH_GCC_FREXPF)

    static inline float frexpf(float x, int* exp) noexcept
    {
        return VX_DETAIL_MATH_GCC_FREXPF(x, exp);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_FREXPD)

    static inline double frexpd(double x, int* exp) noexcept
    {
        return VX_DETAIL_MATH_GCC_FREXPD(x, exp);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_LDEXPF)

    static inline float ldexpf(float x, int exp) noexcept
    {
        return VX_DETAIL_MATH_GCC_LDEXPF(x, exp);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_LDEXPD)

    static inline double ldexpd(double x, int exp) noexcept
    {
        return VX_DETAIL_MATH_GCC_LDEXPD(x, exp);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_MODFF)

    static inline float modff(float x, float* iptr) noexcept
    {
        return VX_DETAIL_MATH_GCC_MODFF(x, iptr);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_MODFD)

    static inline double modfd(double x, double* iptr) noexcept
    {
        return VX_DETAIL_MATH_GCC_MODFD(x, iptr);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_SCALBNF)

    static inline float scalbnf(float x, int exp) noexcept
    {
        return VX_DETAIL_MATH_GCC_SCALBNF(x, exp);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_SCALBND)

    static inline double scalbnd(double x, int exp) noexcept
    {
        return VX_DETAIL_MATH_GCC_SCALBND(x, exp);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_SCALBLNF)

    static inline float scalblnf(float x, long exp) noexcept
    {
        return VX_DETAIL_MATH_GCC_SCALBLNF(x, exp);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_SCALBLND)

    static inline double scalblnd(double x, long exp) noexcept
    {
        return VX_DETAIL_MATH_GCC_SCALBLND(x, exp);
    }

#endif

    //=========================================================================
    // Classification
    //=========================================================================

#if defined(VX_DETAIL_MATH_GCC_FPCLASSIFYF)

    static inline int fpclassifyf(float x) noexcept
    {
        return VX_DETAIL_MATH_GCC_FPCLASSIFYF(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_FPCLASSIFYD)

    static inline int fpclassifyd(double x) noexcept
    {
        return VX_DETAIL_MATH_GCC_FPCLASSIFYD(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_ISNANF)

    static inline bool isnanf(float x) noexcept
    {
        return VX_DETAIL_MATH_GCC_ISNANF(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_ISNAND)

    static inline bool isnand(double x) noexcept
    {
        return VX_DETAIL_MATH_GCC_ISNAND(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_ISINFF)

    static inline bool isinff(float x) noexcept
    {
        return VX_DETAIL_MATH_GCC_ISINFF(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_ISINFD)

    static inline bool isinfd(double x) noexcept
    {
        return VX_DETAIL_MATH_GCC_ISINFD(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_ISFINITEF)

    static inline bool isfinitef(float x) noexcept
    {
        return VX_DETAIL_MATH_GCC_ISFINITEF(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_ISFINITED)

    static inline bool isfinited(double x) noexcept
    {
        return VX_DETAIL_MATH_GCC_ISFINITED(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_ISNORMALF)

    static inline bool isnormalf(float x) noexcept
    {
        return VX_DETAIL_MATH_GCC_ISNORMALF(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_ISNORMALD)

    static inline bool isnormald(double x) noexcept
    {
        return VX_DETAIL_MATH_GCC_ISNORMALD(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_SIGNBITF)

    static inline bool signbitf(float x) noexcept
    {
        return VX_DETAIL_MATH_GCC_SIGNBITF(x);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_SIGNBITD)

    static inline bool signbitd(double x) noexcept
    {
        return VX_DETAIL_MATH_GCC_SIGNBITD(x);
    }

#endif

    //=========================================================================
    // Comparison
    //=========================================================================

#if defined(VX_DETAIL_MATH_GCC_ISGREATERF)

    static inline bool isgreaterf(float x, float y) noexcept
    {
        return VX_DETAIL_MATH_GCC_ISGREATERF(x, y);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_ISGREATERD)

    static inline bool isgreaterd(double x, double y) noexcept
    {
        return VX_DETAIL_MATH_GCC_ISGREATERD(x, y);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_ISGREATEREQUALF)

    static inline bool isgreaterequalf(float x, float y) noexcept
    {
        return VX_DETAIL_MATH_GCC_ISGREATEREQUALF(x, y);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_ISGREATEREQUALD)

    static inline bool isgreaterequald(double x, double y) noexcept
    {
        return VX_DETAIL_MATH_GCC_ISGREATEREQUALD(x, y);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_ISLESSF)

    static inline bool islessf(float x, float y) noexcept
    {
        return VX_DETAIL_MATH_GCC_ISLESSF(x, y);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_ISLESSD)

    static inline bool islessd(double x, double y) noexcept
    {
        return VX_DETAIL_MATH_GCC_ISLESSD(x, y);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_ISLESSEQUALF)

    static inline bool islessequalf(float x, float y) noexcept
    {
        return VX_DETAIL_MATH_GCC_ISLESSEQUALF(x, y);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_ISLESSEQUALD)

    static inline bool islessequald(double x, double y) noexcept
    {
        return VX_DETAIL_MATH_GCC_ISLESSEQUALD(x, y);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_ISLESSGREATERF)

    static inline bool islessgreaterf(float x, float y) noexcept
    {
        return VX_DETAIL_MATH_GCC_ISLESSGREATERF(x, y);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_ISLESSGREATERD)

    static inline bool islessgreaterd(double x, double y) noexcept
    {
        return VX_DETAIL_MATH_GCC_ISLESSGREATERD(x, y);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_ISUNORDEREDF)

    static inline bool isunorderedf(float x, float y) noexcept
    {
        return VX_DETAIL_MATH_GCC_ISUNORDEREDF(x, y);
    }

#endif

#if defined(VX_DETAIL_MATH_GCC_ISUNORDEREDD)

    static inline bool isunorderedd(double x, double y) noexcept
    {
        return VX_DETAIL_MATH_GCC_ISUNORDEREDD(x, y);
    }

#endif
};

template <typename Base>
struct math_compiler_ops : math_ops_gcc<Base>
{};

} // namespace detail
} // namespace math
} // namespace vx
