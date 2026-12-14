#pragma once

#include <cmath> // FP_* constants used by fpclassify

#include "vertex/core/_math/_backends/gcc/caps.hpp"

//=========================================================================
// Rounding
//=========================================================================

#if defined(VX_DETAIL_MATH_GCC_HAVE_CEILF)
    #define VX_DETAIL_MATH_GCC_CEILF(x) __builtin_ceilf((x))
#endif

#if defined(VX_DETAIL_MATH_GCC_HAVE_CEILD)
    #define VX_DETAIL_MATH_GCC_CEILD(x) __builtin_ceil((x))
#endif

#if defined(VX_DETAIL_MATH_GCC_HAVE_FLOORF)
    #define VX_DETAIL_MATH_GCC_FLOORF(x) __builtin_floorf((x))
#endif

#if defined(VX_DETAIL_MATH_GCC_HAVE_FLOORD)
    #define VX_DETAIL_MATH_GCC_FLOORD(x) __builtin_floor((x))
#endif

#if defined(VX_DETAIL_MATH_GCC_HAVE_TRUNCF)
    #define VX_DETAIL_MATH_GCC_TRUNCF(x) __builtin_truncf((x))
#endif

#if defined(VX_DETAIL_MATH_GCC_HAVE_TRUNCD)
    #define VX_DETAIL_MATH_GCC_TRUNCD(x) __builtin_trunc((x))
#endif

#if defined(VX_DETAIL_MATH_GCC_HAVE_ROUNDF)
    #define VX_DETAIL_MATH_GCC_ROUNDF(x) __builtin_roundf((x))
#endif

#if defined(VX_DETAIL_MATH_GCC_HAVE_ROUNDD)
    #define VX_DETAIL_MATH_GCC_ROUNDD(x) __builtin_round((x))
#endif

#if defined(VX_DETAIL_MATH_GCC_HAVE_RINTF)
    #define VX_DETAIL_MATH_GCC_RINTF(x) __builtin_rintf((x))
#endif

#if defined(VX_DETAIL_MATH_GCC_HAVE_RINTD)
    #define VX_DETAIL_MATH_GCC_RINTD(x) __builtin_rint((x))
#endif

#if defined(VX_DETAIL_MATH_GCC_HAVE_NEARBYINTF)
    #define VX_DETAIL_MATH_GCC_NEARBYINTF(x) __builtin_nearbyintf((x))
#endif

#if defined(VX_DETAIL_MATH_GCC_HAVE_NEARBYINTD)
    #define VX_DETAIL_MATH_GCC_NEARBYINTD(x) __builtin_nearbyint((x))
#endif

#if defined(VX_DETAIL_MATH_GCC_HAVE_LROUNDF)
    #define VX_DETAIL_MATH_GCC_LROUNDF(x) __builtin_lroundf((x))
#endif

#if defined(VX_DETAIL_MATH_GCC_HAVE_LROUNDD)
    #define VX_DETAIL_MATH_GCC_LROUNDD(x) __builtin_lround((x))
#endif

#if defined(VX_DETAIL_MATH_GCC_HAVE_LLROUNDF)
    #define VX_DETAIL_MATH_GCC_LLROUNDF(x) __builtin_llroundf((x))
#endif

#if defined(VX_DETAIL_MATH_GCC_HAVE_LLROUNDD)
    #define VX_DETAIL_MATH_GCC_LLROUNDD(x) __builtin_llround((x))
#endif

#if defined(VX_DETAIL_MATH_GCC_HAVE_LRINTF)
    #define VX_DETAIL_MATH_GCC_LRINTF(x) __builtin_lrintf((x))
#endif

#if defined(VX_DETAIL_MATH_GCC_HAVE_LRINTD)
    #define VX_DETAIL_MATH_GCC_LRINTD(x) __builtin_lrint((x))
#endif

#if defined(VX_DETAIL_MATH_GCC_HAVE_LLRINTF)
    #define VX_DETAIL_MATH_GCC_LLRINTF(x) __builtin_llrintf((x))
#endif

#if defined(VX_DETAIL_MATH_GCC_HAVE_LLRINTD)
    #define VX_DETAIL_MATH_GCC_LLRINTD(x) __builtin_llrint((x))
#endif

//=========================================================================
// Basic
//=========================================================================

#if defined(VX_DETAIL_MATH_GCC_HAVE_FABSF)
    #define VX_DETAIL_MATH_GCC_FABSF(x) __builtin_fabsf((x))
#endif

#if defined(VX_DETAIL_MATH_GCC_HAVE_FABSD)
    #define VX_DETAIL_MATH_GCC_FABSD(x) __builtin_fabs((x))
#endif

#if defined(VX_DETAIL_MATH_GCC_HAVE_FMODF)
    #define VX_DETAIL_MATH_GCC_FMODF(x, y) __builtin_fmodf((x), (y))
#endif

#if defined(VX_DETAIL_MATH_GCC_HAVE_FMODD)
    #define VX_DETAIL_MATH_GCC_FMODD(x, y) __builtin_fmod((x), (y))
#endif

#if defined(VX_DETAIL_MATH_GCC_HAVE_REMAINDERF)
    #define VX_DETAIL_MATH_GCC_REMAINDERF(x, y) __builtin_remainderf((x), (y))
#endif

#if defined(VX_DETAIL_MATH_GCC_HAVE_REMAINDERD)
    #define VX_DETAIL_MATH_GCC_REMAINDERD(x, y) __builtin_remainder((x), (y))
#endif

#if defined(VX_DETAIL_MATH_GCC_HAVE_REMQUOF)
    #define VX_DETAIL_MATH_GCC_REMQUOF(x, y, quo) __builtin_remquof((x), (y), (quo))
#endif

#if defined(VX_DETAIL_MATH_GCC_HAVE_REMQUOD)
    #define VX_DETAIL_MATH_GCC_REMQUOD(x, y, quo) __builtin_remquo((x), (y), (quo))
#endif

#if defined(VX_DETAIL_MATH_GCC_HAVE_FMAF)
    #define VX_DETAIL_MATH_GCC_FMAF(x, y, z) __builtin_fmaf((x), (y), (z))
#endif

#if defined(VX_DETAIL_MATH_GCC_HAVE_FMAD)
    #define VX_DETAIL_MATH_GCC_FMAD(x, y, z) __builtin_fma((x), (y), (z))
#endif

#if defined(VX_DETAIL_MATH_GCC_HAVE_FMINF)
    #define VX_DETAIL_MATH_GCC_FMINF(x, y) __builtin_fminf((x), (y))
#endif

#if defined(VX_DETAIL_MATH_GCC_HAVE_FMIND)
    #define VX_DETAIL_MATH_GCC_FMIND(x, y) __builtin_fmin((x), (y))
#endif

#if defined(VX_DETAIL_MATH_GCC_HAVE_FMAXF)
    #define VX_DETAIL_MATH_GCC_FMAXF(x, y) __builtin_fmaxf((x), (y))
#endif

#if defined(VX_DETAIL_MATH_GCC_HAVE_FMAXD)
    #define VX_DETAIL_MATH_GCC_FMAXD(x, y) __builtin_fmax((x), (y))
#endif

#if defined(VX_DETAIL_MATH_GCC_HAVE_FDIMF)
    #define VX_DETAIL_MATH_GCC_FDIMF(x, y) __builtin_fdimf((x), (y))
#endif

#if defined(VX_DETAIL_MATH_GCC_HAVE_FDIMD)
    #define VX_DETAIL_MATH_GCC_FDIMD(x, y) __builtin_fdim((x), (y))
#endif

#if defined(VX_DETAIL_MATH_GCC_HAVE_COPYSIGNF)
    #define VX_DETAIL_MATH_GCC_COPYSIGNF(x, y) __builtin_copysignf((x), (y))
#endif

#if defined(VX_DETAIL_MATH_GCC_HAVE_COPYSIGND)
    #define VX_DETAIL_MATH_GCC_COPYSIGND(x, y) __builtin_copysign((x), (y))
#endif

#if defined(VX_DETAIL_MATH_GCC_HAVE_NEXTAFTERF)
    #define VX_DETAIL_MATH_GCC_NEXTAFTERF(x, y) __builtin_nextafterf((x), (y))
#endif

#if defined(VX_DETAIL_MATH_GCC_HAVE_NEXTAFTERD)
    #define VX_DETAIL_MATH_GCC_NEXTAFTERD(x, y) __builtin_nextafter((x), (y))
#endif

//=========================================================================
// Exponential and logarithmic
//=========================================================================

#if defined(VX_DETAIL_MATH_GCC_HAVE_EXPF)
    #define VX_DETAIL_MATH_GCC_EXPF(x) __builtin_expf((x))
#endif

#if defined(VX_DETAIL_MATH_GCC_HAVE_EXPD)
    #define VX_DETAIL_MATH_GCC_EXPD(x) __builtin_exp((x))
#endif

#if defined(VX_DETAIL_MATH_GCC_HAVE_EXP2F)
    #define VX_DETAIL_MATH_GCC_EXP2F(x) __builtin_exp2f((x))
#endif

#if defined(VX_DETAIL_MATH_GCC_HAVE_EXP2D)
    #define VX_DETAIL_MATH_GCC_EXP2D(x) __builtin_exp2((x))
#endif

#if defined(VX_DETAIL_MATH_GCC_HAVE_EXPM1F)
    #define VX_DETAIL_MATH_GCC_EXPM1F(x) __builtin_expm1f((x))
#endif

#if defined(VX_DETAIL_MATH_GCC_HAVE_EXPM1D)
    #define VX_DETAIL_MATH_GCC_EXPM1D(x) __builtin_expm1((x))
#endif

#if defined(VX_DETAIL_MATH_GCC_HAVE_LOGF)
    #define VX_DETAIL_MATH_GCC_LOGF(x) __builtin_logf((x))
#endif

#if defined(VX_DETAIL_MATH_GCC_HAVE_LOGD)
    #define VX_DETAIL_MATH_GCC_LOGD(x) __builtin_log((x))
#endif

#if defined(VX_DETAIL_MATH_GCC_HAVE_LOG2F)
    #define VX_DETAIL_MATH_GCC_LOG2F(x) __builtin_log2f((x))
#endif

#if defined(VX_DETAIL_MATH_GCC_HAVE_LOG2D)
    #define VX_DETAIL_MATH_GCC_LOG2D(x) __builtin_log2((x))
#endif

#if defined(VX_DETAIL_MATH_GCC_HAVE_LOG10F)
    #define VX_DETAIL_MATH_GCC_LOG10F(x) __builtin_log10f((x))
#endif

#if defined(VX_DETAIL_MATH_GCC_HAVE_LOG10D)
    #define VX_DETAIL_MATH_GCC_LOG10D(x) __builtin_log10((x))
#endif

#if defined(VX_DETAIL_MATH_GCC_HAVE_LOG1PF)
    #define VX_DETAIL_MATH_GCC_LOG1PF(x) __builtin_log1pf((x))
#endif

#if defined(VX_DETAIL_MATH_GCC_HAVE_LOG1PD)
    #define VX_DETAIL_MATH_GCC_LOG1PD(x) __builtin_log1p((x))
#endif

#if defined(VX_DETAIL_MATH_GCC_HAVE_LOGBF)
    #define VX_DETAIL_MATH_GCC_LOGBF(x) __builtin_logbf((x))
#endif

#if defined(VX_DETAIL_MATH_GCC_HAVE_LOGBD)
    #define VX_DETAIL_MATH_GCC_LOGBD(x) __builtin_logb((x))
#endif

#if defined(VX_DETAIL_MATH_GCC_HAVE_ILOGBF)
    #define VX_DETAIL_MATH_GCC_ILOGBF(x) __builtin_ilogbf((x))
#endif

#if defined(VX_DETAIL_MATH_GCC_HAVE_ILOGBD)
    #define VX_DETAIL_MATH_GCC_ILOGBD(x) __builtin_ilogb((x))
#endif

//=========================================================================
// Power
//=========================================================================

#if defined(VX_DETAIL_MATH_GCC_HAVE_POWF)
    #define VX_DETAIL_MATH_GCC_POWF(x, y) __builtin_powf((x), (y))
#endif

#if defined(VX_DETAIL_MATH_GCC_HAVE_POWD)
    #define VX_DETAIL_MATH_GCC_POWD(x, y) __builtin_pow((x), (y))
#endif

#if defined(VX_DETAIL_MATH_GCC_HAVE_SQRTF)
    #define VX_DETAIL_MATH_GCC_SQRTF(x) __builtin_sqrtf((x))
#endif

#if defined(VX_DETAIL_MATH_GCC_HAVE_SQRTD)
    #define VX_DETAIL_MATH_GCC_SQRTD(x) __builtin_sqrt((x))
#endif

#if defined(VX_DETAIL_MATH_GCC_HAVE_CBRTF)
    #define VX_DETAIL_MATH_GCC_CBRTF(x) __builtin_cbrtf((x))
#endif

#if defined(VX_DETAIL_MATH_GCC_HAVE_CBRTD)
    #define VX_DETAIL_MATH_GCC_CBRTD(x) __builtin_cbrt((x))
#endif

#if defined(VX_DETAIL_MATH_GCC_HAVE_HYPOTF)
    #define VX_DETAIL_MATH_GCC_HYPOTF(x, y) __builtin_hypotf((x), (y))
#endif

#if defined(VX_DETAIL_MATH_GCC_HAVE_HYPOTD)
    #define VX_DETAIL_MATH_GCC_HYPOTD(x, y) __builtin_hypot((x), (y))
#endif

//=========================================================================
// Trigonometric
//=========================================================================

#if defined(VX_DETAIL_MATH_GCC_HAVE_SINF)
    #define VX_DETAIL_MATH_GCC_SINF(x) __builtin_sinf((x))
#endif

#if defined(VX_DETAIL_MATH_GCC_HAVE_SIND)
    #define VX_DETAIL_MATH_GCC_SIND(x) __builtin_sin((x))
#endif

#if defined(VX_DETAIL_MATH_GCC_HAVE_COSF)
    #define VX_DETAIL_MATH_GCC_COSF(x) __builtin_cosf((x))
#endif

#if defined(VX_DETAIL_MATH_GCC_HAVE_COSD)
    #define VX_DETAIL_MATH_GCC_COSD(x) __builtin_cos((x))
#endif

#if defined(VX_DETAIL_MATH_GCC_HAVE_TANF)
    #define VX_DETAIL_MATH_GCC_TANF(x) __builtin_tanf((x))
#endif

#if defined(VX_DETAIL_MATH_GCC_HAVE_TAND)
    #define VX_DETAIL_MATH_GCC_TAND(x) __builtin_tan((x))
#endif

#if defined(VX_DETAIL_MATH_GCC_HAVE_ASINF)
    #define VX_DETAIL_MATH_GCC_ASINF(x) __builtin_asinf((x))
#endif

#if defined(VX_DETAIL_MATH_GCC_HAVE_ASIND)
    #define VX_DETAIL_MATH_GCC_ASIND(x) __builtin_asin((x))
#endif

#if defined(VX_DETAIL_MATH_GCC_HAVE_ACOSF)
    #define VX_DETAIL_MATH_GCC_ACOSF(x) __builtin_acosf((x))
#endif

#if defined(VX_DETAIL_MATH_GCC_HAVE_ACOSD)
    #define VX_DETAIL_MATH_GCC_ACOSD(x) __builtin_acos((x))
#endif

#if defined(VX_DETAIL_MATH_GCC_HAVE_ATANF)
    #define VX_DETAIL_MATH_GCC_ATANF(x) __builtin_atanf((x))
#endif

#if defined(VX_DETAIL_MATH_GCC_HAVE_ATAND)
    #define VX_DETAIL_MATH_GCC_ATAND(x) __builtin_atan((x))
#endif

#if defined(VX_DETAIL_MATH_GCC_HAVE_ATAN2F)
    #define VX_DETAIL_MATH_GCC_ATAN2F(x, y) __builtin_atan2f((x), (y))
#endif

#if defined(VX_DETAIL_MATH_GCC_HAVE_ATAN2D)
    #define VX_DETAIL_MATH_GCC_ATAN2D(x, y) __builtin_atan2((x), (y))
#endif

//=========================================================================
// Hyperbolic
//=========================================================================

#if defined(VX_DETAIL_MATH_GCC_HAVE_SINHF)
    #define VX_DETAIL_MATH_GCC_SINHF(x) __builtin_sinhf((x))
#endif

#if defined(VX_DETAIL_MATH_GCC_HAVE_SINHD)
    #define VX_DETAIL_MATH_GCC_SINHD(x) __builtin_sinh((x))
#endif

#if defined(VX_DETAIL_MATH_GCC_HAVE_COSHF)
    #define VX_DETAIL_MATH_GCC_COSHF(x) __builtin_coshf((x))
#endif

#if defined(VX_DETAIL_MATH_GCC_HAVE_COSHD)
    #define VX_DETAIL_MATH_GCC_COSHD(x) __builtin_cosh((x))
#endif

#if defined(VX_DETAIL_MATH_GCC_HAVE_TANHF)
    #define VX_DETAIL_MATH_GCC_TANHF(x) __builtin_tanhf((x))
#endif

#if defined(VX_DETAIL_MATH_GCC_HAVE_TANHD)
    #define VX_DETAIL_MATH_GCC_TANHD(x) __builtin_tanh((x))
#endif

#if defined(VX_DETAIL_MATH_GCC_HAVE_ASINHF)
    #define VX_DETAIL_MATH_GCC_ASINHF(x) __builtin_asinhf((x))
#endif

#if defined(VX_DETAIL_MATH_GCC_HAVE_ASINHD)
    #define VX_DETAIL_MATH_GCC_ASINHD(x) __builtin_asinh((x))
#endif

#if defined(VX_DETAIL_MATH_GCC_HAVE_ACOSHF)
    #define VX_DETAIL_MATH_GCC_ACOSHF(x) __builtin_acoshf((x))
#endif

#if defined(VX_DETAIL_MATH_GCC_HAVE_ACOSHD)
    #define VX_DETAIL_MATH_GCC_ACOSHD(x) __builtin_acosh((x))
#endif

#if defined(VX_DETAIL_MATH_GCC_HAVE_ATANHF)
    #define VX_DETAIL_MATH_GCC_ATANHF(x) __builtin_atanhf((x))
#endif

#if defined(VX_DETAIL_MATH_GCC_HAVE_ATANHD)
    #define VX_DETAIL_MATH_GCC_ATANHD(x) __builtin_atanh((x))
#endif

//=========================================================================
// Error and gamma
//=========================================================================

#if defined(VX_DETAIL_MATH_GCC_HAVE_ERFF)
    #define VX_DETAIL_MATH_GCC_ERFF(x) __builtin_erff((x))
#endif

#if defined(VX_DETAIL_MATH_GCC_HAVE_ERFD)
    #define VX_DETAIL_MATH_GCC_ERFD(x) __builtin_erf((x))
#endif

#if defined(VX_DETAIL_MATH_GCC_HAVE_ERFCF)
    #define VX_DETAIL_MATH_GCC_ERFCF(x) __builtin_erfcf((x))
#endif

#if defined(VX_DETAIL_MATH_GCC_HAVE_ERFCD)
    #define VX_DETAIL_MATH_GCC_ERFCD(x) __builtin_erfc((x))
#endif

#if defined(VX_DETAIL_MATH_GCC_HAVE_TGAMMAF)
    #define VX_DETAIL_MATH_GCC_TGAMMAF(x) __builtin_tgammaf((x))
#endif

#if defined(VX_DETAIL_MATH_GCC_HAVE_TGAMMAD)
    #define VX_DETAIL_MATH_GCC_TGAMMAD(x) __builtin_tgamma((x))
#endif

#if defined(VX_DETAIL_MATH_GCC_HAVE_LGAMMAF)
    #define VX_DETAIL_MATH_GCC_LGAMMAF(x) __builtin_lgammaf((x))
#endif

#if defined(VX_DETAIL_MATH_GCC_HAVE_LGAMMAD)
    #define VX_DETAIL_MATH_GCC_LGAMMAD(x) __builtin_lgamma((x))
#endif

//=========================================================================
// Decomposition
//=========================================================================

#if defined(VX_DETAIL_MATH_GCC_HAVE_FREXPF)
    #define VX_DETAIL_MATH_GCC_FREXPF(x, exp) __builtin_frexpf((x), (exp))
#endif

#if defined(VX_DETAIL_MATH_GCC_HAVE_FREXPD)
    #define VX_DETAIL_MATH_GCC_FREXPD(x, exp) __builtin_frexp((x), (exp))
#endif

#if defined(VX_DETAIL_MATH_GCC_HAVE_LDEXPF)
    #define VX_DETAIL_MATH_GCC_LDEXPF(x, exp) __builtin_ldexpf((x), (exp))
#endif

#if defined(VX_DETAIL_MATH_GCC_HAVE_LDEXPD)
    #define VX_DETAIL_MATH_GCC_LDEXPD(x, exp) __builtin_ldexp((x), (exp))
#endif

#if defined(VX_DETAIL_MATH_GCC_HAVE_MODFF)
    #define VX_DETAIL_MATH_GCC_MODFF(x, iptr) __builtin_modff((x), (iptr))
#endif

#if defined(VX_DETAIL_MATH_GCC_HAVE_MODFD)
    #define VX_DETAIL_MATH_GCC_MODFD(x, iptr) __builtin_modf((x), (iptr))
#endif

#if defined(VX_DETAIL_MATH_GCC_HAVE_SCALBNF)
    #define VX_DETAIL_MATH_GCC_SCALBNF(x, exp) __builtin_scalbnf((x), (exp))
#endif

#if defined(VX_DETAIL_MATH_GCC_HAVE_SCALBND)
    #define VX_DETAIL_MATH_GCC_SCALBND(x, exp) __builtin_scalbn((x), (exp))
#endif

#if defined(VX_DETAIL_MATH_GCC_HAVE_SCALBLNF)
    #define VX_DETAIL_MATH_GCC_SCALBLNF(x, exp) __builtin_scalblnf((x), (exp))
#endif

#if defined(VX_DETAIL_MATH_GCC_HAVE_SCALBLND)
    #define VX_DETAIL_MATH_GCC_SCALBLND(x, exp) __builtin_scalbln((x), (exp))
#endif

//=========================================================================
// Classification
//=========================================================================

#if defined(VX_DETAIL_MATH_GCC_HAVE_FPCLASSIFYF)
    #define VX_DETAIL_MATH_GCC_FPCLASSIFYF(x) __builtin_fpclassify(FP_NAN, FP_INFINITE, FP_NORMAL, FP_SUBNORMAL, FP_ZERO, (x))
#endif

#if defined(VX_DETAIL_MATH_GCC_HAVE_FPCLASSIFYD)
    #define VX_DETAIL_MATH_GCC_FPCLASSIFYD(x) __builtin_fpclassify(FP_NAN, FP_INFINITE, FP_NORMAL, FP_SUBNORMAL, FP_ZERO, (x))
#endif

#if defined(VX_DETAIL_MATH_GCC_HAVE_ISNANF)
    #define VX_DETAIL_MATH_GCC_ISNANF(x) __builtin_isnan((x))
#endif

#if defined(VX_DETAIL_MATH_GCC_HAVE_ISNAND)
    #define VX_DETAIL_MATH_GCC_ISNAND(x) __builtin_isnan((x))
#endif

#if defined(VX_DETAIL_MATH_GCC_HAVE_ISINFF)
    #define VX_DETAIL_MATH_GCC_ISINFF(x) __builtin_isinf((x))
#endif

#if defined(VX_DETAIL_MATH_GCC_HAVE_ISINFD)
    #define VX_DETAIL_MATH_GCC_ISINFD(x) __builtin_isinf((x))
#endif

#if defined(VX_DETAIL_MATH_GCC_HAVE_ISFINITEF)
    #define VX_DETAIL_MATH_GCC_ISFINITEF(x) __builtin_isfinite((x))
#endif

#if defined(VX_DETAIL_MATH_GCC_HAVE_ISFINITED)
    #define VX_DETAIL_MATH_GCC_ISFINITED(x) __builtin_isfinite((x))
#endif

#if defined(VX_DETAIL_MATH_GCC_HAVE_ISNORMALF)
    #define VX_DETAIL_MATH_GCC_ISNORMALF(x) __builtin_isnormal((x))
#endif

#if defined(VX_DETAIL_MATH_GCC_HAVE_ISNORMALD)
    #define VX_DETAIL_MATH_GCC_ISNORMALD(x) __builtin_isnormal((x))
#endif

#if defined(VX_DETAIL_MATH_GCC_HAVE_SIGNBITF)
    #define VX_DETAIL_MATH_GCC_SIGNBITF(x) __builtin_signbitf((x))
#endif

#if defined(VX_DETAIL_MATH_GCC_HAVE_SIGNBITD)
    #define VX_DETAIL_MATH_GCC_SIGNBITD(x) __builtin_signbit((x))
#endif

//=========================================================================
// Comparison
//=========================================================================

#if defined(VX_DETAIL_MATH_GCC_HAVE_ISGREATERF)
    #define VX_DETAIL_MATH_GCC_ISGREATERF(x, y) __builtin_isgreater((x), (y))
#endif

#if defined(VX_DETAIL_MATH_GCC_HAVE_ISGREATERD)
    #define VX_DETAIL_MATH_GCC_ISGREATERD(x, y) __builtin_isgreater((x), (y))
#endif

#if defined(VX_DETAIL_MATH_GCC_HAVE_ISGREATEREQUALF)
    #define VX_DETAIL_MATH_GCC_ISGREATEREQUALF(x, y) __builtin_isgreaterequal((x), (y))
#endif

#if defined(VX_DETAIL_MATH_GCC_HAVE_ISGREATEREQUALD)
    #define VX_DETAIL_MATH_GCC_ISGREATEREQUALD(x, y) __builtin_isgreaterequal((x), (y))
#endif

#if defined(VX_DETAIL_MATH_GCC_HAVE_ISLESSF)
    #define VX_DETAIL_MATH_GCC_ISLESSF(x, y) __builtin_isless((x), (y))
#endif

#if defined(VX_DETAIL_MATH_GCC_HAVE_ISLESSD)
    #define VX_DETAIL_MATH_GCC_ISLESSD(x, y) __builtin_isless((x), (y))
#endif

#if defined(VX_DETAIL_MATH_GCC_HAVE_ISLESSEQUALF)
    #define VX_DETAIL_MATH_GCC_ISLESSEQUALF(x, y) __builtin_islessequal((x), (y))
#endif

#if defined(VX_DETAIL_MATH_GCC_HAVE_ISLESSEQUALD)
    #define VX_DETAIL_MATH_GCC_ISLESSEQUALD(x, y) __builtin_islessequal((x), (y))
#endif

#if defined(VX_DETAIL_MATH_GCC_HAVE_ISLESSGREATERF)
    #define VX_DETAIL_MATH_GCC_ISLESSGREATERF(x, y) __builtin_islessgreater((x), (y))
#endif

#if defined(VX_DETAIL_MATH_GCC_HAVE_ISLESSGREATERD)
    #define VX_DETAIL_MATH_GCC_ISLESSGREATERD(x, y) __builtin_islessgreater((x), (y))
#endif

#if defined(VX_DETAIL_MATH_GCC_HAVE_ISUNORDEREDF)
    #define VX_DETAIL_MATH_GCC_ISUNORDEREDF(x, y) __builtin_isunordered((x), (y))
#endif

#if defined(VX_DETAIL_MATH_GCC_HAVE_ISUNORDEREDD)
    #define VX_DETAIL_MATH_GCC_ISUNORDEREDD(x, y) __builtin_isunordered((x), (y))
#endif
