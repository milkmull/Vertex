#pragma once

#include "vertex/config/feature_detection.hpp"

//=========================================================================
// Rounding
//=========================================================================

#if VX_HAS_BUILTIN(__builtin_ceilf)
    #define VX_DETAIL_MATH_GCC_HAVE_CEILF 1
#endif

#if VX_HAS_BUILTIN(__builtin_ceil)
    #define VX_DETAIL_MATH_GCC_HAVE_CEILD 1
#endif

#if VX_HAS_BUILTIN(__builtin_floorf)
    #define VX_DETAIL_MATH_GCC_HAVE_FLOORF 1
#endif

#if VX_HAS_BUILTIN(__builtin_floor)
    #define VX_DETAIL_MATH_GCC_HAVE_FLOORD 1
#endif

#if VX_HAS_BUILTIN(__builtin_truncf)
    #define VX_DETAIL_MATH_GCC_HAVE_TRUNCF 1
#endif

#if VX_HAS_BUILTIN(__builtin_trunc)
    #define VX_DETAIL_MATH_GCC_HAVE_TRUNCD 1
#endif

#if VX_HAS_BUILTIN(__builtin_roundf)
    #define VX_DETAIL_MATH_GCC_HAVE_ROUNDF 1
#endif

#if VX_HAS_BUILTIN(__builtin_round)
    #define VX_DETAIL_MATH_GCC_HAVE_ROUNDD 1
#endif

//=========================================================================
// Basic
//=========================================================================

#if VX_HAS_BUILTIN(__builtin_fabsf)
    #define VX_DETAIL_MATH_GCC_HAVE_FABSF 1
#endif

#if VX_HAS_BUILTIN(__builtin_fabs)
    #define VX_DETAIL_MATH_GCC_HAVE_FABSD 1
#endif

#if VX_HAS_BUILTIN(__builtin_fmodf)
    #define VX_DETAIL_MATH_GCC_HAVE_FMODF 1
#endif

#if VX_HAS_BUILTIN(__builtin_fmod)
    #define VX_DETAIL_MATH_GCC_HAVE_FMODD 1
#endif

#if VX_HAS_BUILTIN(__builtin_remainderf)
    #define VX_DETAIL_MATH_GCC_HAVE_REMAINDERF 1
#endif

#if VX_HAS_BUILTIN(__builtin_remainder)
    #define VX_DETAIL_MATH_GCC_HAVE_REMAINDERD 1
#endif

#if VX_HAS_BUILTIN(__builtin_remquof)
    #define VX_DETAIL_MATH_GCC_HAVE_REMQUOF 1
#endif

#if VX_HAS_BUILTIN(__builtin_remquo)
    #define VX_DETAIL_MATH_GCC_HAVE_REMQUOD 1
#endif

#if VX_HAS_BUILTIN(__builtin_fmaf)
    #define VX_DETAIL_MATH_GCC_HAVE_FMAF 1
#endif

#if VX_HAS_BUILTIN(__builtin_fma)
    #define VX_DETAIL_MATH_GCC_HAVE_FMAD 1
#endif

#if VX_HAS_BUILTIN(__builtin_fminf)
    #define VX_DETAIL_MATH_GCC_HAVE_FMINF 1
#endif

#if VX_HAS_BUILTIN(__builtin_fmin)
    #define VX_DETAIL_MATH_GCC_HAVE_FMIND 1
#endif

#if VX_HAS_BUILTIN(__builtin_fmaxf)
    #define VX_DETAIL_MATH_GCC_HAVE_FMAXF 1
#endif

#if VX_HAS_BUILTIN(__builtin_fmax)
    #define VX_DETAIL_MATH_GCC_HAVE_FMAXD 1
#endif

#if VX_HAS_BUILTIN(__builtin_fdimf)
    #define VX_DETAIL_MATH_GCC_HAVE_FDIMF 1
#endif

#if VX_HAS_BUILTIN(__builtin_fdim)
    #define VX_DETAIL_MATH_GCC_HAVE_FDIMD 1
#endif

#if VX_HAS_BUILTIN(__builtin_copysignf)
    #define VX_DETAIL_MATH_GCC_HAVE_COPYSIGNF 1
#endif

#if VX_HAS_BUILTIN(__builtin_copysign)
    #define VX_DETAIL_MATH_GCC_HAVE_COPYSIGND 1
#endif

#if VX_HAS_BUILTIN(__builtin_nextafterf)
    #define VX_DETAIL_MATH_GCC_HAVE_NEXTAFTERF 1
#endif

#if VX_HAS_BUILTIN(__builtin_nextafter)
    #define VX_DETAIL_MATH_GCC_HAVE_NEXTAFTERD 1
#endif

//=========================================================================
// Exponential and logarithmic
//=========================================================================

#if VX_HAS_BUILTIN(__builtin_expf)
    #define VX_DETAIL_MATH_GCC_HAVE_EXPF 1
#endif

#if VX_HAS_BUILTIN(__builtin_exp)
    #define VX_DETAIL_MATH_GCC_HAVE_EXPD 1
#endif

#if VX_HAS_BUILTIN(__builtin_exp2f)
    #define VX_DETAIL_MATH_GCC_HAVE_EXP2F 1
#endif

#if VX_HAS_BUILTIN(__builtin_exp2)
    #define VX_DETAIL_MATH_GCC_HAVE_EXP2D 1
#endif

#if VX_HAS_BUILTIN(__builtin_expm1f)
    #define VX_DETAIL_MATH_GCC_HAVE_EXPM1F 1
#endif

#if VX_HAS_BUILTIN(__builtin_expm1)
    #define VX_DETAIL_MATH_GCC_HAVE_EXPM1D 1
#endif

#if VX_HAS_BUILTIN(__builtin_logf)
    #define VX_DETAIL_MATH_GCC_HAVE_LOGF 1
#endif

#if VX_HAS_BUILTIN(__builtin_log)
    #define VX_DETAIL_MATH_GCC_HAVE_LOGD 1
#endif

#if VX_HAS_BUILTIN(__builtin_log2f)
    #define VX_DETAIL_MATH_GCC_HAVE_LOG2F 1
#endif

#if VX_HAS_BUILTIN(__builtin_log2)
    #define VX_DETAIL_MATH_GCC_HAVE_LOG2D 1
#endif

#if VX_HAS_BUILTIN(__builtin_log10f)
    #define VX_DETAIL_MATH_GCC_HAVE_LOG10F 1
#endif

#if VX_HAS_BUILTIN(__builtin_log10)
    #define VX_DETAIL_MATH_GCC_HAVE_LOG10D 1
#endif

#if VX_HAS_BUILTIN(__builtin_log1pf)
    #define VX_DETAIL_MATH_GCC_HAVE_LOG1PF 1
#endif

#if VX_HAS_BUILTIN(__builtin_log1p)
    #define VX_DETAIL_MATH_GCC_HAVE_LOG1PD 1
#endif

#if VX_HAS_BUILTIN(__builtin_logbf)
    #define VX_DETAIL_MATH_GCC_HAVE_LOGBF 1
#endif

#if VX_HAS_BUILTIN(__builtin_logb)
    #define VX_DETAIL_MATH_GCC_HAVE_LOGBD 1
#endif

#if VX_HAS_BUILTIN(__builtin_ilogbf)
    #define VX_DETAIL_MATH_GCC_HAVE_ILOGBF 1
#endif

#if VX_HAS_BUILTIN(__builtin_ilogb)
    #define VX_DETAIL_MATH_GCC_HAVE_ILOGBD 1
#endif

//=========================================================================
// Power
//=========================================================================

#if VX_HAS_BUILTIN(__builtin_powf)
    #define VX_DETAIL_MATH_GCC_HAVE_POWF 1
#endif

#if VX_HAS_BUILTIN(__builtin_pow)
    #define VX_DETAIL_MATH_GCC_HAVE_POWD 1
#endif

#if VX_HAS_BUILTIN(__builtin_sqrtf)
    #define VX_DETAIL_MATH_GCC_HAVE_SQRTF 1
#endif

#if VX_HAS_BUILTIN(__builtin_sqrt)
    #define VX_DETAIL_MATH_GCC_HAVE_SQRTD 1
#endif

#if VX_HAS_BUILTIN(__builtin_cbrtf)
    #define VX_DETAIL_MATH_GCC_HAVE_CBRTF 1
#endif

#if VX_HAS_BUILTIN(__builtin_cbrt)
    #define VX_DETAIL_MATH_GCC_HAVE_CBRTD 1
#endif

#if VX_HAS_BUILTIN(__builtin_hypotf)
    #define VX_DETAIL_MATH_GCC_HAVE_HYPOTF 1
#endif

#if VX_HAS_BUILTIN(__builtin_hypot)
    #define VX_DETAIL_MATH_GCC_HAVE_HYPOTD 1
#endif

//=========================================================================
// Trigonometric
//=========================================================================

#if VX_HAS_BUILTIN(__builtin_sinf)
    #define VX_DETAIL_MATH_GCC_HAVE_SINF 1
#endif

#if VX_HAS_BUILTIN(__builtin_sin)
    #define VX_DETAIL_MATH_GCC_HAVE_SIND 1
#endif

#if VX_HAS_BUILTIN(__builtin_cosf)
    #define VX_DETAIL_MATH_GCC_HAVE_COSF 1
#endif

#if VX_HAS_BUILTIN(__builtin_cos)
    #define VX_DETAIL_MATH_GCC_HAVE_COSD 1
#endif

#if VX_HAS_BUILTIN(__builtin_tanf)
    #define VX_DETAIL_MATH_GCC_HAVE_TANF 1
#endif

#if VX_HAS_BUILTIN(__builtin_tan)
    #define VX_DETAIL_MATH_GCC_HAVE_TAND 1
#endif

#if VX_HAS_BUILTIN(__builtin_asinf)
    #define VX_DETAIL_MATH_GCC_HAVE_ASINF 1
#endif

#if VX_HAS_BUILTIN(__builtin_asin)
    #define VX_DETAIL_MATH_GCC_HAVE_ASIND 1
#endif

#if VX_HAS_BUILTIN(__builtin_acosf)
    #define VX_DETAIL_MATH_GCC_HAVE_ACOSF 1
#endif

#if VX_HAS_BUILTIN(__builtin_acos)
    #define VX_DETAIL_MATH_GCC_HAVE_ACOSD 1
#endif

#if VX_HAS_BUILTIN(__builtin_atanf)
    #define VX_DETAIL_MATH_GCC_HAVE_ATANF 1
#endif

#if VX_HAS_BUILTIN(__builtin_atan)
    #define VX_DETAIL_MATH_GCC_HAVE_ATAND 1
#endif

#if VX_HAS_BUILTIN(__builtin_atan2f)
    #define VX_DETAIL_MATH_GCC_HAVE_ATAN2F 1
#endif

#if VX_HAS_BUILTIN(__builtin_atan2)
    #define VX_DETAIL_MATH_GCC_HAVE_ATAN2D 1
#endif

//=========================================================================
// Hyperbolic
//=========================================================================

#if VX_HAS_BUILTIN(__builtin_sinhf)
    #define VX_DETAIL_MATH_GCC_HAVE_SINHF 1
#endif

#if VX_HAS_BUILTIN(__builtin_sinh)
    #define VX_DETAIL_MATH_GCC_HAVE_SINHD 1
#endif

#if VX_HAS_BUILTIN(__builtin_coshf)
    #define VX_DETAIL_MATH_GCC_HAVE_COSHF 1
#endif

#if VX_HAS_BUILTIN(__builtin_cosh)
    #define VX_DETAIL_MATH_GCC_HAVE_COSHD 1
#endif

#if VX_HAS_BUILTIN(__builtin_tanhf)
    #define VX_DETAIL_MATH_GCC_HAVE_TANHF 1
#endif

#if VX_HAS_BUILTIN(__builtin_tanh)
    #define VX_DETAIL_MATH_GCC_HAVE_TANHD 1
#endif

#if VX_HAS_BUILTIN(__builtin_asinhf)
    #define VX_DETAIL_MATH_GCC_HAVE_ASINHF 1
#endif

#if VX_HAS_BUILTIN(__builtin_asinh)
    #define VX_DETAIL_MATH_GCC_HAVE_ASINHD 1
#endif

#if VX_HAS_BUILTIN(__builtin_acoshf)
    #define VX_DETAIL_MATH_GCC_HAVE_ACOSHF 1
#endif

#if VX_HAS_BUILTIN(__builtin_acosh)
    #define VX_DETAIL_MATH_GCC_HAVE_ACOSHD 1
#endif

#if VX_HAS_BUILTIN(__builtin_atanhf)
    #define VX_DETAIL_MATH_GCC_HAVE_ATANHF 1
#endif

#if VX_HAS_BUILTIN(__builtin_atanh)
    #define VX_DETAIL_MATH_GCC_HAVE_ATANHD 1
#endif

//=========================================================================
// Error and gamma
//=========================================================================

#if VX_HAS_BUILTIN(__builtin_erff)
    #define VX_DETAIL_MATH_GCC_HAVE_ERFF 1
#endif

#if VX_HAS_BUILTIN(__builtin_erf)
    #define VX_DETAIL_MATH_GCC_HAVE_ERFD 1
#endif

#if VX_HAS_BUILTIN(__builtin_erfcf)
    #define VX_DETAIL_MATH_GCC_HAVE_ERFCF 1
#endif

#if VX_HAS_BUILTIN(__builtin_erfc)
    #define VX_DETAIL_MATH_GCC_HAVE_ERFCD 1
#endif

#if VX_HAS_BUILTIN(__builtin_tgammaf)
    #define VX_DETAIL_MATH_GCC_HAVE_TGAMMAF 1
#endif

#if VX_HAS_BUILTIN(__builtin_tgamma)
    #define VX_DETAIL_MATH_GCC_HAVE_TGAMMAD 1
#endif

#if VX_HAS_BUILTIN(__builtin_lgammaf)
    #define VX_DETAIL_MATH_GCC_HAVE_LGAMMAF 1
#endif

#if VX_HAS_BUILTIN(__builtin_lgamma)
    #define VX_DETAIL_MATH_GCC_HAVE_LGAMMAD 1
#endif

//=========================================================================
// Decomposition
//=========================================================================

#if VX_HAS_BUILTIN(__builtin_frexpf)
    #define VX_DETAIL_MATH_GCC_HAVE_FREXPF 1
#endif

#if VX_HAS_BUILTIN(__builtin_frexp)
    #define VX_DETAIL_MATH_GCC_HAVE_FREXPD 1
#endif

#if VX_HAS_BUILTIN(__builtin_ldexpf)
    #define VX_DETAIL_MATH_GCC_HAVE_LDEXPF 1
#endif

#if VX_HAS_BUILTIN(__builtin_ldexp)
    #define VX_DETAIL_MATH_GCC_HAVE_LDEXPD 1
#endif

#if VX_HAS_BUILTIN(__builtin_modff)
    #define VX_DETAIL_MATH_GCC_HAVE_MODFF 1
#endif

#if VX_HAS_BUILTIN(__builtin_modf)
    #define VX_DETAIL_MATH_GCC_HAVE_MODFD 1
#endif

#if VX_HAS_BUILTIN(__builtin_scalbnf)
    #define VX_DETAIL_MATH_GCC_HAVE_SCALBNF 1
#endif

#if VX_HAS_BUILTIN(__builtin_scalbn)
    #define VX_DETAIL_MATH_GCC_HAVE_SCALBND 1
#endif

#if VX_HAS_BUILTIN(__builtin_scalblnf)
    #define VX_DETAIL_MATH_GCC_HAVE_SCALBLNF 1
#endif

#if VX_HAS_BUILTIN(__builtin_scalbln)
    #define VX_DETAIL_MATH_GCC_HAVE_SCALBLND 1
#endif

//=========================================================================
// Classification
//=========================================================================

#if VX_HAS_BUILTIN(__builtin_fpclassify)
    #define VX_DETAIL_MATH_GCC_HAVE_FPCLASSIFYF 1
#endif

#if VX_HAS_BUILTIN(__builtin_fpclassify)
    #define VX_DETAIL_MATH_GCC_HAVE_FPCLASSIFYD 1
#endif

#if VX_HAS_BUILTIN(__builtin_isnan)
    #define VX_DETAIL_MATH_GCC_HAVE_ISNANF 1
#endif

#if VX_HAS_BUILTIN(__builtin_isnan)
    #define VX_DETAIL_MATH_GCC_HAVE_ISNAND 1
#endif

#if VX_HAS_BUILTIN(__builtin_isinf)
    #define VX_DETAIL_MATH_GCC_HAVE_ISINFF 1
#endif

#if VX_HAS_BUILTIN(__builtin_isinf)
    #define VX_DETAIL_MATH_GCC_HAVE_ISINFD 1
#endif

#if VX_HAS_BUILTIN(__builtin_isfinite)
    #define VX_DETAIL_MATH_GCC_HAVE_ISFINITEF 1
#endif

#if VX_HAS_BUILTIN(__builtin_isfinite)
    #define VX_DETAIL_MATH_GCC_HAVE_ISFINITED 1
#endif

#if VX_HAS_BUILTIN(__builtin_isnormal)
    #define VX_DETAIL_MATH_GCC_HAVE_ISNORMALF 1
#endif

#if VX_HAS_BUILTIN(__builtin_isnormal)
    #define VX_DETAIL_MATH_GCC_HAVE_ISNORMALD 1
#endif

#if VX_HAS_BUILTIN(__builtin_signbitf)
    #define VX_DETAIL_MATH_GCC_HAVE_SIGNBITF 1
#endif

#if VX_HAS_BUILTIN(__builtin_signbit)
    #define VX_DETAIL_MATH_GCC_HAVE_SIGNBITD 1
#endif

//=========================================================================
// Comparison
//=========================================================================

#if VX_HAS_BUILTIN(__builtin_isgreater)
    #define VX_DETAIL_MATH_GCC_HAVE_ISGREATERF 1
#endif

#if VX_HAS_BUILTIN(__builtin_isgreater)
    #define VX_DETAIL_MATH_GCC_HAVE_ISGREATERD 1
#endif

#if VX_HAS_BUILTIN(__builtin_isgreaterequal)
    #define VX_DETAIL_MATH_GCC_HAVE_ISGREATEREQUALF 1
#endif

#if VX_HAS_BUILTIN(__builtin_isgreaterequal)
    #define VX_DETAIL_MATH_GCC_HAVE_ISGREATEREQUALD 1
#endif

#if VX_HAS_BUILTIN(__builtin_isless)
    #define VX_DETAIL_MATH_GCC_HAVE_ISLESSF 1
#endif

#if VX_HAS_BUILTIN(__builtin_isless)
    #define VX_DETAIL_MATH_GCC_HAVE_ISLESSD 1
#endif

#if VX_HAS_BUILTIN(__builtin_islessequal)
    #define VX_DETAIL_MATH_GCC_HAVE_ISLESSEQUALF 1
#endif

#if VX_HAS_BUILTIN(__builtin_islessequal)
    #define VX_DETAIL_MATH_GCC_HAVE_ISLESSEQUALD 1
#endif

#if VX_HAS_BUILTIN(__builtin_islessgreater)
    #define VX_DETAIL_MATH_GCC_HAVE_ISLESSGREATERF 1
#endif

#if VX_HAS_BUILTIN(__builtin_islessgreater)
    #define VX_DETAIL_MATH_GCC_HAVE_ISLESSGREATERD 1
#endif

#if VX_HAS_BUILTIN(__builtin_isunordered)
    #define VX_DETAIL_MATH_GCC_HAVE_ISUNORDEREDF 1
#endif

#if VX_HAS_BUILTIN(__builtin_isunordered)
    #define VX_DETAIL_MATH_GCC_HAVE_ISUNORDEREDD 1
#endif
