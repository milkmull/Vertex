#pragma once

#include "vertex/core/_float/float_bits.hpp"
#include "vertex/core/_float/float_traits.hpp"
#include "vertex/core/_math/_common/math_ops.hpp"
#include "vertex/core/_math/constants.hpp"
#include "vertex/core/_math/traits.hpp"
#include "vertex/core/bit.hpp"
#include "vertex/core/requires.hpp"

namespace vx {
namespace math {

//==============================================================================
// basic
//==============================================================================

//------------------------------------------------------------------------------
// abs (fabs)
//------------------------------------------------------------------------------

VX_DETAIL_BIT_CAST_CONSTEXPR float abs(float x) noexcept
{
    if (VX_IS_CONSTANT_EVALUATED())
    {
        return x < 0.0f ? -x : x;
    }

    return detail::math_ops::absf(x);
}

VX_DETAIL_BIT_CAST_CONSTEXPR double abs(double x) noexcept
{
    if (VX_IS_CONSTANT_EVALUATED())
    {
        return x < 0.0 ? -x : x;
    }

    return detail::math_ops::absd(x);
}

// abs of the minimum value of a signed integer type is undefined.
template <typename I, VX_REQUIRES(traits::is_integral<I>::value&& traits::is_signed<I>::value)>
constexpr I abs(I x) noexcept
{
    return x < 0 ? static_cast<I>(-x) : x;
}

template <typename I, VX_REQUIRES(traits::is_integral<I>::value && !traits::is_signed<I>::value)>
constexpr I abs(I x) noexcept
{
    return x;
}

//------------------------------------------------------------------------------
// fmod
//------------------------------------------------------------------------------

inline float fmod(float x, float y) noexcept
{
    return detail::math_ops::fmodf(x, y);
}

inline double fmod(double x, double y) noexcept
{
    return detail::math_ops::fmodd(x, y);
}

template <typename A, typename B, VX_REQUIRES(detail::is_mixed<A, B>::value)>
inline detail::promote_t<A, B> fmod(A x, B y) noexcept
{
    using R = detail::promote_t<A, B>;
    return math::fmod(static_cast<R>(x), static_cast<R>(y));
}

//------------------------------------------------------------------------------
// remainder
//------------------------------------------------------------------------------

inline float remainder(float x, float y) noexcept
{
    return detail::math_ops::remainderf(x, y);
}

inline double remainder(double x, double y) noexcept
{
    return detail::math_ops::remainderd(x, y);
}

template <typename A, typename B, VX_REQUIRES(detail::is_mixed<A, B>::value)>
inline detail::promote_t<A, B> remainder(A x, B y) noexcept
{
    using R = detail::promote_t<A, B>;
    return math::remainder(static_cast<R>(x), static_cast<R>(y));
}

//------------------------------------------------------------------------------
// fma
//------------------------------------------------------------------------------

inline float fma(float x, float y, float z) noexcept
{
    return detail::math_ops::fmaf(x, y, z);
}

inline double fma(double x, double y, double z) noexcept
{
    return detail::math_ops::fmad(x, y, z);
}

template <typename A,
    typename B,
    typename C,
    VX_REQUIRES(detail::is_num<A>::value&& detail::is_num<B>::value&& detail::is_num<C>::value &&
        !(traits::is_same<A, B>::value && traits::is_same<B, C>::value &&
            (traits::is_same<A, float>::value || traits::is_same<A, double>::value)))>
inline detail::promote3_t<A, B, C> fma(A x, B y, C z) noexcept
{
    using R = detail::promote3_t<A, B, C>;
    return math::fma(static_cast<R>(x), static_cast<R>(y), static_cast<R>(z));
}

//------------------------------------------------------------------------------
// fmax
//------------------------------------------------------------------------------

// If exactly one argument is NaN, the other is returned.
constexpr float fmax(float x, float y) noexcept
{
    if (VX_IS_CONSTANT_EVALUATED())
    {
        return (x != x) ? y : ((y != y) ? x : ((x < y) ? y : x));
    }

    return detail::math_ops::maxf(x, y);
}

constexpr double fmax(double x, double y) noexcept
{
    if (VX_IS_CONSTANT_EVALUATED())
    {
        return (x != x) ? y : ((y != y) ? x : ((x < y) ? y : x));
    }

    return detail::math_ops::maxd(x, y);
}

template <typename A, typename B, VX_REQUIRES(detail::is_mixed<A, B>::value)>
constexpr detail::promote_t<A, B> fmax(A x, B y) noexcept
{
    using R = detail::promote_t<A, B>;
    return math::fmax(static_cast<R>(x), static_cast<R>(y));
}

//------------------------------------------------------------------------------
// fmin
//------------------------------------------------------------------------------

// If exactly one argument is NaN, the other is returned.
constexpr float fmin(float x, float y) noexcept
{
    if (VX_IS_CONSTANT_EVALUATED())
    {
        return (x != x) ? y : ((y != y) ? x : ((y < x) ? y : x));
    }

    return detail::math_ops::minf(x, y);
}

constexpr double fmin(double x, double y) noexcept
{
    if (VX_IS_CONSTANT_EVALUATED())
    {
        return (x != x) ? y : ((y != y) ? x : ((y < x) ? y : x));
    }

    return detail::math_ops::mind(x, y);
}

template <typename A, typename B, VX_REQUIRES(detail::is_mixed<A, B>::value)>
constexpr detail::promote_t<A, B> fmin(A x, B y) noexcept
{
    using R = detail::promote_t<A, B>;
    return math::fmin(static_cast<R>(x), static_cast<R>(y));
}

//------------------------------------------------------------------------------
// copysign
//------------------------------------------------------------------------------

VX_DETAIL_BIT_CAST_CONSTEXPR float copy_sign(float mag, float sgn) noexcept
{
    if (VX_IS_CONSTANT_EVALUATED())
    {
        using fb = float_bits<float>;
        using uint_type = typename fb::uint_type;
        return bit::bit_cast<float>(static_cast<uint_type>(
            (fb{ mag }.bits & ~float_traits<float>::sign_bit_mask) |
            (fb{ sgn }.bits & float_traits<float>::sign_bit_mask)));
    }
    else
    {
        return detail::math_ops::copysignf(mag, sgn);
    }
}

VX_DETAIL_BIT_CAST_CONSTEXPR double copy_sign(double mag, double sgn) noexcept
{
    if (VX_IS_CONSTANT_EVALUATED())
    {
        using fb = float_bits<double>;
        using uint_type = typename fb::uint_type;
        return bit::bit_cast<double>(static_cast<uint_type>(
            (fb{ mag }.bits & ~float_traits<double>::sign_bit_mask) |
            (fb{ sgn }.bits & float_traits<double>::sign_bit_mask)));
    }
    else
    {
        return detail::math_ops::copysignd(mag, sgn);
    }
}

template <typename A, typename B, VX_REQUIRES(detail::is_mixed<A, B>::value)>
constexpr detail::promote_t<A, B> copy_sign(A mag, B sgn) noexcept
{
    using R = detail::promote_t<A, B>;
    return math::copysign(static_cast<R>(mag), static_cast<R>(sgn));
}

//==============================================================================
// exponential
//==============================================================================

//------------------------------------------------------------------------------
// exp
//------------------------------------------------------------------------------

inline float exp(float x) noexcept
{
    return detail::math_ops::expf(x);
}

inline double exp(double x) noexcept
{
    return detail::math_ops::expd(x);
}

template <typename I, VX_REQUIRES(traits::is_integral<I>::value)>
inline double exp(I x) noexcept
{
    return detail::math_ops::expd(static_cast<double>(x));
}

//------------------------------------------------------------------------------
// exp2
//------------------------------------------------------------------------------

inline float exp2(float x) noexcept
{
    return detail::math_ops::exp2f(x);
}

inline double exp2(double x) noexcept
{
    return detail::math_ops::exp2d(x);
}

template <typename I, VX_REQUIRES(traits::is_integral<I>::value)>
inline double exp2(I x) noexcept
{
    return detail::math_ops::exp2d(static_cast<double>(x));
}

//------------------------------------------------------------------------------
// expm1
//------------------------------------------------------------------------------

inline float expm1(float x) noexcept
{
    return detail::math_ops::expm1f(x);
}

inline double expm1(double x) noexcept
{
    return detail::math_ops::expm1d(x);
}

template <typename I, VX_REQUIRES(traits::is_integral<I>::value)>
inline double expm1(I x) noexcept
{
    return detail::math_ops::expm1d(static_cast<double>(x));
}

//------------------------------------------------------------------------------
// log
//------------------------------------------------------------------------------

inline float log(float x) noexcept
{
    return detail::math_ops::logf(x);
}

inline double log(double x) noexcept
{
    return detail::math_ops::logd(x);
}

template <typename I, VX_REQUIRES(traits::is_integral<I>::value)>
inline double log(I x) noexcept
{
    return detail::math_ops::logd(static_cast<double>(x));
}

//------------------------------------------------------------------------------
// log2
//------------------------------------------------------------------------------

inline float log2(float x) noexcept
{
    return detail::math_ops::log2f(x);
}

inline double log2(double x) noexcept
{
    return detail::math_ops::log2d(x);
}

template <typename I, VX_REQUIRES(traits::is_integral<I>::value)>
inline double log2(I x) noexcept
{
    return detail::math_ops::log2d(static_cast<double>(x));
}

//------------------------------------------------------------------------------
// log10
//------------------------------------------------------------------------------

inline float log10(float x) noexcept
{
    return detail::math_ops::log10f(x);
}

inline double log10(double x) noexcept
{
    return detail::math_ops::log10d(x);
}

template <typename I, VX_REQUIRES(traits::is_integral<I>::value)>
inline double log10(I x) noexcept
{
    return detail::math_ops::log10d(static_cast<double>(x));
}

//------------------------------------------------------------------------------
// log1p
//------------------------------------------------------------------------------

inline float log1p(float x) noexcept
{
    return detail::math_ops::log1pf(x);
}

inline double log1p(double x) noexcept
{
    return detail::math_ops::log1pd(x);
}

template <typename I, VX_REQUIRES(traits::is_integral<I>::value)>
inline double log1p(I x) noexcept
{
    return detail::math_ops::log1pd(static_cast<double>(x));
}

//==============================================================================
// power
//==============================================================================

//------------------------------------------------------------------------------
// pow
//------------------------------------------------------------------------------

inline float pow(float x, float y) noexcept
{
    return detail::math_ops::powf(x, y);
}

inline double pow(double x, double y) noexcept
{
    return detail::math_ops::powd(x, y);
}

template <typename A, typename B, VX_REQUIRES(detail::is_mixed<A, B>::value)>
inline detail::promote_t<A, B> pow(A x, B y) noexcept
{
    using R = detail::promote_t<A, B>;
    return math::pow(static_cast<R>(x), static_cast<R>(y));
}

//------------------------------------------------------------------------------
// sqrt
//------------------------------------------------------------------------------

inline float sqrt(float x) noexcept
{
    return detail::math_ops::sqrtf(x);
}

inline double sqrt(double x) noexcept
{
    return detail::math_ops::sqrtd(x);
}

template <typename I, VX_REQUIRES(traits::is_integral<I>::value)>
inline double sqrt(I x) noexcept
{
    return detail::math_ops::sqrtd(static_cast<double>(x));
}

//------------------------------------------------------------------------------
// cbrt
//------------------------------------------------------------------------------

inline float cbrt(float x) noexcept
{
    return detail::math_ops::cbrtf(x);
}

inline double cbrt(double x) noexcept
{
    return detail::math_ops::cbrtd(x);
}

template <typename I, VX_REQUIRES(traits::is_integral<I>::value)>
inline double cbrt(I x) noexcept
{
    return detail::math_ops::cbrtd(static_cast<double>(x));
}

//------------------------------------------------------------------------------
// hypot
//------------------------------------------------------------------------------

inline float hypot(float x, float y) noexcept
{
    return detail::math_ops::hypotf(x, y);
}

inline double hypot(double x, double y) noexcept
{
    return detail::math_ops::hypotd(x, y);
}

template <typename A, typename B, VX_REQUIRES(detail::is_mixed<A, B>::value)>
inline detail::promote_t<A, B> hypot(A x, B y) noexcept
{
    using R = detail::promote_t<A, B>;
    return math::hypot(static_cast<R>(x), static_cast<R>(y));
}

//==============================================================================
// trigonometric
//==============================================================================

//------------------------------------------------------------------------------
// sin
//------------------------------------------------------------------------------

inline float sin(float x) noexcept
{
    return detail::math_ops::sinf(x);
}

inline double sin(double x) noexcept
{
    return detail::math_ops::sind(x);
}

template <typename I, VX_REQUIRES(traits::is_integral<I>::value)>
inline double sin(I x) noexcept
{
    return detail::math_ops::sind(static_cast<double>(x));
}

//------------------------------------------------------------------------------
// cos
//------------------------------------------------------------------------------

inline float cos(float x) noexcept
{
    return detail::math_ops::cosf(x);
}

inline double cos(double x) noexcept
{
    return detail::math_ops::cosd(x);
}

template <typename I, VX_REQUIRES(traits::is_integral<I>::value)>
inline double cos(I x) noexcept
{
    return detail::math_ops::cosd(static_cast<double>(x));
}

//------------------------------------------------------------------------------
// tan
//------------------------------------------------------------------------------

inline float tan(float x) noexcept
{
    return detail::math_ops::tanf(x);
}

inline double tan(double x) noexcept
{
    return detail::math_ops::tand(x);
}

template <typename I, VX_REQUIRES(traits::is_integral<I>::value)>
inline double tan(I x) noexcept
{
    return detail::math_ops::tand(static_cast<double>(x));
}

//------------------------------------------------------------------------------
// asin
//------------------------------------------------------------------------------

inline float asin(float x) noexcept
{
    return detail::math_ops::asinf(x);
}

inline double asin(double x) noexcept
{
    return detail::math_ops::asind(x);
}

template <typename I, VX_REQUIRES(traits::is_integral<I>::value)>
inline double asin(I x) noexcept
{
    return detail::math_ops::asind(static_cast<double>(x));
}

//------------------------------------------------------------------------------
// acos
//------------------------------------------------------------------------------

inline float acos(float x) noexcept
{
    return detail::math_ops::acosf(x);
}

inline double acos(double x) noexcept
{
    return detail::math_ops::acosd(x);
}

template <typename I, VX_REQUIRES(traits::is_integral<I>::value)>
inline double acos(I x) noexcept
{
    return detail::math_ops::acosd(static_cast<double>(x));
}

//------------------------------------------------------------------------------
// atan
//------------------------------------------------------------------------------

inline float atan(float x) noexcept
{
    return detail::math_ops::atanf(x);
}

inline double atan(double x) noexcept
{
    return detail::math_ops::atand(x);
}

template <typename I, VX_REQUIRES(traits::is_integral<I>::value)>
inline double atan(I x) noexcept
{
    return detail::math_ops::atand(static_cast<double>(x));
}

//------------------------------------------------------------------------------
// atan2
//------------------------------------------------------------------------------

// atan2(y, x)

inline float atan2(float y, float x) noexcept
{
    return detail::math_ops::atan2f(y, x);
}

inline double atan2(double y, double x) noexcept
{
    return detail::math_ops::atan2d(y, x);
}

template <typename A, typename B, VX_REQUIRES(detail::is_mixed<A, B>::value)>
inline detail::promote_t<A, B> atan2(A y, B x) noexcept
{
    using R = detail::promote_t<A, B>;
    return math::atan2(static_cast<R>(y), static_cast<R>(x));
}

//==============================================================================
// hyperbolic
//==============================================================================

//------------------------------------------------------------------------------
// sinh
//------------------------------------------------------------------------------

inline float sinh(float x) noexcept
{
    return detail::math_ops::sinhf(x);
}

inline double sinh(double x) noexcept
{
    return detail::math_ops::sinhd(x);
}

template <typename I, VX_REQUIRES(traits::is_integral<I>::value)>
inline double sinh(I x) noexcept
{
    return detail::math_ops::sinhd(static_cast<double>(x));
}

//------------------------------------------------------------------------------
// cosh
//------------------------------------------------------------------------------

inline float cosh(float x) noexcept
{
    return detail::math_ops::coshf(x);
}

inline double cosh(double x) noexcept
{
    return detail::math_ops::coshd(x);
}

template <typename I, VX_REQUIRES(traits::is_integral<I>::value)>
inline double cosh(I x) noexcept
{
    return detail::math_ops::coshd(static_cast<double>(x));
}

//------------------------------------------------------------------------------
// tanh
//------------------------------------------------------------------------------

inline float tanh(float x) noexcept
{
    return detail::math_ops::tanhf(x);
}

inline double tanh(double x) noexcept
{
    return detail::math_ops::tanhd(x);
}

template <typename I, VX_REQUIRES(traits::is_integral<I>::value)>
inline double tanh(I x) noexcept
{
    return detail::math_ops::tanhd(static_cast<double>(x));
}

//------------------------------------------------------------------------------
// asinh
//------------------------------------------------------------------------------

inline float asinh(float x) noexcept
{
    return detail::math_ops::asinhf(x);
}

inline double asinh(double x) noexcept
{
    return detail::math_ops::asinhd(x);
}

template <typename I, VX_REQUIRES(traits::is_integral<I>::value)>
inline double asinh(I x) noexcept
{
    return detail::math_ops::asinhd(static_cast<double>(x));
}

//------------------------------------------------------------------------------
// acosh
//------------------------------------------------------------------------------

inline float acosh(float x) noexcept
{
    return detail::math_ops::acoshf(x);
}

inline double acosh(double x) noexcept
{
    return detail::math_ops::acoshd(x);
}

template <typename I, VX_REQUIRES(traits::is_integral<I>::value)>
inline double acosh(I x) noexcept
{
    return detail::math_ops::acoshd(static_cast<double>(x));
}

//------------------------------------------------------------------------------
// atanh
//------------------------------------------------------------------------------

inline float atanh(float x) noexcept
{
    return detail::math_ops::atanhf(x);
}

inline double atanh(double x) noexcept
{
    return detail::math_ops::atanhd(x);
}

template <typename I, VX_REQUIRES(traits::is_integral<I>::value)>
inline double atanh(I x) noexcept
{
    return detail::math_ops::atanhd(static_cast<double>(x));
}

//==============================================================================
// rounding
//==============================================================================

//------------------------------------------------------------------------------
// ceil
//------------------------------------------------------------------------------

inline float ceil(float x) noexcept
{
    return detail::math_ops::ceilf(x);
}

inline double ceil(double x) noexcept
{
    return detail::math_ops::ceild(x);
}

template <typename I, VX_REQUIRES(traits::is_integral<I>::value)>
inline double ceil(I x) noexcept
{
    return detail::math_ops::ceild(static_cast<double>(x));
}

//------------------------------------------------------------------------------
// floor
//------------------------------------------------------------------------------

inline float floor(float x) noexcept
{
    return detail::math_ops::floorf(x);
}

inline double floor(double x) noexcept
{
    return detail::math_ops::floord(x);
}

template <typename I, VX_REQUIRES(traits::is_integral<I>::value)>
inline double floor(I x) noexcept
{
    return detail::math_ops::floord(static_cast<double>(x));
}

//------------------------------------------------------------------------------
// trunc
//------------------------------------------------------------------------------

inline float trunc(float x) noexcept
{
    return detail::math_ops::truncf(x);
}

inline double trunc(double x) noexcept
{
    return detail::math_ops::truncd(x);
}

template <typename I, VX_REQUIRES(traits::is_integral<I>::value)>
inline double trunc(I x) noexcept
{
    return detail::math_ops::truncd(static_cast<double>(x));
}

//------------------------------------------------------------------------------
// round
//------------------------------------------------------------------------------

inline float round(float x) noexcept
{
    return detail::math_ops::roundf(x);
}

inline double round(double x) noexcept
{
    return detail::math_ops::roundd(x);
}

template <typename I, VX_REQUIRES(traits::is_integral<I>::value)>
inline double round(I x) noexcept
{
    return detail::math_ops::roundd(static_cast<double>(x));
}

//==============================================================================
// floating-point manipulation
//==============================================================================

//------------------------------------------------------------------------------
// frexp
//------------------------------------------------------------------------------

inline float frexp(float x, int* exp) noexcept
{
    return detail::math_ops::frexpf(x, exp);
}

inline double frexp(double x, int* exp) noexcept
{
    return detail::math_ops::frexpd(x, exp);
}

template <typename I, VX_REQUIRES(traits::is_integral<I>::value)>
inline double frexp(I x, int* exp) noexcept
{
    return detail::math_ops::frexpd(static_cast<double>(x), exp);
}

//------------------------------------------------------------------------------
// ldexp
//------------------------------------------------------------------------------

inline float ldexp(float x, int exp) noexcept
{
    return detail::math_ops::ldexpf(x, exp);
}

inline double ldexp(double x, int exp) noexcept
{
    return detail::math_ops::ldexpd(x, exp);
}

template <typename I, VX_REQUIRES(traits::is_integral<I>::value)>
inline double ldexp(I x, int exp) noexcept
{
    return detail::math_ops::ldexpd(static_cast<double>(x), exp);
}

//------------------------------------------------------------------------------
// modf
//------------------------------------------------------------------------------

inline float modf(float x, float* iptr) noexcept
{
    return detail::math_ops::modff(x, iptr);
}

inline double modf(double x, double* iptr) noexcept
{
    return detail::math_ops::modfd(x, iptr);
}

template <typename I, VX_REQUIRES(traits::is_integral<I>::value)>
inline double modf(I x, double* iptr) noexcept
{
    return detail::math_ops::modfd(static_cast<double>(x), iptr);
}

//==============================================================================
// classification
//==============================================================================

//------------------------------------------------------------------------------
// is_inf
//------------------------------------------------------------------------------

VX_DETAIL_BIT_CAST_CONSTEXPR bool is_inf(float x) noexcept
{
    if (VX_IS_CONSTANT_EVALUATED())
    {
        return float_bits<float>{ x }.is_inf();
    }
    else
    {
        return detail::math_ops::isinff(x);
    }
}

VX_DETAIL_BIT_CAST_CONSTEXPR bool is_inf(double x) noexcept
{
    if (VX_IS_CONSTANT_EVALUATED())
    {
        return float_bits<double>{ x }.is_inf();
    }
    else
    {
        return detail::math_ops::isinfd(x);
    }
}

template <typename I, VX_REQUIRES(traits::is_integral<I>::value)>
constexpr bool is_inf(I) noexcept
{
    return false;
}

//------------------------------------------------------------------------------
// is_finite
//------------------------------------------------------------------------------

VX_DETAIL_BIT_CAST_CONSTEXPR bool is_finite(float x) noexcept
{
    if (VX_IS_CONSTANT_EVALUATED())
    {
        return float_bits<float>{ x }.is_finite();
    }
    else
    {
        return detail::math_ops::isfinitef(x);
    }
}

VX_DETAIL_BIT_CAST_CONSTEXPR bool is_finite(double x) noexcept
{
    if (VX_IS_CONSTANT_EVALUATED())
    {
        return float_bits<double>{ x }.is_finite();
    }
    else
    {
        return detail::math_ops::isfinited(x);
    }
}

template <typename I, VX_REQUIRES(traits::is_integral<I>::value)>
constexpr bool is_finite(I) noexcept
{
    return true;
}

//------------------------------------------------------------------------------
// is_nan
//------------------------------------------------------------------------------

VX_DETAIL_BIT_CAST_CONSTEXPR bool is_nan(float x) noexcept
{
    if (VX_IS_CONSTANT_EVALUATED())
    {
        return float_bits<float>{ x }.is_nan();
    }
    else
    {
        return detail::math_ops::isnanf(x);
    }
}

VX_DETAIL_BIT_CAST_CONSTEXPR bool is_nan(double x) noexcept
{
    if (VX_IS_CONSTANT_EVALUATED())
    {
        return float_bits<double>{ x }.is_nan();
    }
    else
    {
        return detail::math_ops::isnand(x);
    }
}

template <typename I, VX_REQUIRES(traits::is_integral<I>::value)>
constexpr bool is_nan(I) noexcept
{
    return false;
}

//------------------------------------------------------------------------------
// signbit
//------------------------------------------------------------------------------

VX_DETAIL_BIT_CAST_CONSTEXPR bool signbit(float x) noexcept
{
    if (VX_IS_CONSTANT_EVALUATED())
    {
        return float_bits<float>{ x }.sign();
    }
    else
    {
        return detail::math_ops::signbitf(x);
    }
}

VX_DETAIL_BIT_CAST_CONSTEXPR bool signbit(double x) noexcept
{
    if (VX_IS_CONSTANT_EVALUATED())
    {
        return float_bits<double>{ x }.sign();
    }
    else
    {
        return detail::math_ops::signbitd(x);
    }
}

template <typename I, VX_REQUIRES(traits::is_integral<I>::value&& traits::is_signed<I>::value)>
constexpr bool signbit(I x) noexcept
{
    return x < 0;
}

template <typename I, VX_REQUIRES(traits::is_integral<I>::value && !traits::is_signed<I>::value)>
constexpr bool signbit(I) noexcept
{
    return false;
}

//==============================================================================
// comparison
//==============================================================================

// Quiet comparisons: never raise FE_INVALID at run time, and are false if
// either argument is NaN (except is_less_greater, which is also false for NaN).
// Integer and mixed arguments promote like the other binary functions.

//------------------------------------------------------------------------------
// is_greater
//------------------------------------------------------------------------------

constexpr bool is_greater(float x, float y) noexcept
{
    return VX_IS_CONSTANT_EVALUATED() ? (x > y) : detail::math_ops::isgreaterf(x, y);
}

constexpr bool is_greater(double x, double y) noexcept
{
    return VX_IS_CONSTANT_EVALUATED() ? (x > y) : detail::math_ops::isgreaterd(x, y);
}

template <typename A, typename B, VX_REQUIRES(detail::is_mixed<A, B>::value)>
constexpr bool is_greater(A x, B y) noexcept
{
    using R = detail::promote_t<A, B>;
    return math::is_greater(static_cast<R>(x), static_cast<R>(y));
}

//------------------------------------------------------------------------------
// is_greater_equal
//------------------------------------------------------------------------------

constexpr bool is_greater_equal(float x, float y) noexcept
{
    return VX_IS_CONSTANT_EVALUATED() ? (x >= y) : detail::math_ops::isgreaterequalf(x, y);
}

constexpr bool is_greater_equal(double x, double y) noexcept
{
    return VX_IS_CONSTANT_EVALUATED() ? (x >= y) : detail::math_ops::isgreaterequald(x, y);
}

template <typename A, typename B, VX_REQUIRES(detail::is_mixed<A, B>::value)>
constexpr bool is_greater_equal(A x, B y) noexcept
{
    using R = detail::promote_t<A, B>;
    return math::is_greater_equal(static_cast<R>(x), static_cast<R>(y));
}

//------------------------------------------------------------------------------
// is_less
//------------------------------------------------------------------------------

constexpr bool is_less(float x, float y) noexcept
{
    return VX_IS_CONSTANT_EVALUATED() ? (x < y) : detail::math_ops::islessf(x, y);
}

constexpr bool is_less(double x, double y) noexcept
{
    return VX_IS_CONSTANT_EVALUATED() ? (x < y) : detail::math_ops::islessd(x, y);
}

template <typename A, typename B, VX_REQUIRES(detail::is_mixed<A, B>::value)>
constexpr bool is_less(A x, B y) noexcept
{
    using R = detail::promote_t<A, B>;
    return math::is_less(static_cast<R>(x), static_cast<R>(y));
}

//------------------------------------------------------------------------------
// is_less_equal
//------------------------------------------------------------------------------

constexpr bool is_less_equal(float x, float y) noexcept
{
    return VX_IS_CONSTANT_EVALUATED() ? (x <= y) : detail::math_ops::islessequalf(x, y);
}

constexpr bool is_less_equal(double x, double y) noexcept
{
    return VX_IS_CONSTANT_EVALUATED() ? (x <= y) : detail::math_ops::islessequald(x, y);
}

template <typename A, typename B, VX_REQUIRES(detail::is_mixed<A, B>::value)>
constexpr bool is_less_equal(A x, B y) noexcept
{
    using R = detail::promote_t<A, B>;
    return math::is_less_equal(static_cast<R>(x), static_cast<R>(y));
}

//------------------------------------------------------------------------------
// is_less_greater
//------------------------------------------------------------------------------

constexpr bool is_less_greater(float x, float y) noexcept
{
    return VX_IS_CONSTANT_EVALUATED()
        ? (x < y || x > y)
        : detail::math_ops::islessgreaterf(x, y);
}

constexpr bool is_less_greater(double x, double y) noexcept
{
    return VX_IS_CONSTANT_EVALUATED()
        ? (x < y || x > y)
        : detail::math_ops::islessgreaterd(x, y);
}

template <typename A, typename B, VX_REQUIRES(detail::is_mixed<A, B>::value)>
constexpr bool is_less_greater(A x, B y) noexcept
{
    using R = detail::promote_t<A, B>;
    return math::is_less_greater(static_cast<R>(x), static_cast<R>(y));
}

//==============================================================================
// utility (not backed by math_ops)
//==============================================================================

//------------------------------------------------------------------------------
// min
//------------------------------------------------------------------------------

template <typename A, typename B, VX_REQUIRES(detail::is_num<A>::value&& detail::is_num<B>::value)>
constexpr typename traits::common_type<A, B>::type min(A a, B b) noexcept
{
    using R = typename traits::common_type<A, B>::type;
    return (static_cast<R>(b) < static_cast<R>(a)) ? static_cast<R>(b) : static_cast<R>(a);
}

//------------------------------------------------------------------------------
// max
//------------------------------------------------------------------------------

template <typename A, typename B, VX_REQUIRES(detail::is_num<A>::value&& detail::is_num<B>::value)>
constexpr typename traits::common_type<A, B>::type max(A a, B b) noexcept
{
    using R = typename traits::common_type<A, B>::type;
    return (static_cast<R>(a) < static_cast<R>(b)) ? static_cast<R>(b) : static_cast<R>(a);
}

//------------------------------------------------------------------------------
// clamp
//------------------------------------------------------------------------------

// Precondition: lo <= hi (not checked). A NaN value is returned unchanged.
template <typename A,
    typename B,
    typename C,
    VX_REQUIRES(detail::is_num<A>::value&& detail::is_num<B>::value&& detail::is_num<C>::value)>
constexpr typename traits::common_type<A, B, C>::type clamp(A value, B lo, C hi) noexcept
{
    using R = typename traits::common_type<A, B, C>::type;
    return (static_cast<R>(value) < static_cast<R>(lo))
        ? static_cast<R>(lo)
        : ((static_cast<R>(hi) < static_cast<R>(value)) ? static_cast<R>(hi) : static_cast<R>(value));
}

//------------------------------------------------------------------------------
// sign
//------------------------------------------------------------------------------

// -1, 0 or +1 in the type of the argument. sign(+-0.0) == 0 and sign(NaN) == 0.
template <typename T, VX_REQUIRES(detail::is_num<T>::value&& traits::is_signed<T>::value)>
constexpr T sign(T x) noexcept
{
    return static_cast<T>(static_cast<int>(T(0) < x) - static_cast<int>(x < T(0)));
}

template <typename T, VX_REQUIRES(traits::is_unsigned<T>::value)>
constexpr T sign(T x) noexcept
{
    return static_cast<T>(x != 0);
}

//------------------------------------------------------------------------------
// square
//------------------------------------------------------------------------------

// Same type in, same type out (no promotion to double).
template <typename T, VX_REQUIRES(detail::is_num<T>::value)>
constexpr T square(T x) noexcept
{
    return static_cast<T>(x * x);
}

//------------------------------------------------------------------------------
// pow2
//------------------------------------------------------------------------------

// pow2(n) == 2^n.
// Integral: result has the type of n; n must be smaller than the bit width of
// the type (less one for signed types). Floating point: same as exp2.
template <typename I, VX_REQUIRES(traits::is_integral<I>::value)>
constexpr I pow2(I n) noexcept
{
    return static_cast<I>(static_cast<I>(1) << n);
}

inline float pow2(float x) noexcept
{
    return math::exp2(x);
}

inline double pow2(double x) noexcept
{
    return math::exp2(x);
}

//------------------------------------------------------------------------------
// is_pow2
//------------------------------------------------------------------------------

template <typename I, VX_REQUIRES(traits::is_integral<I>::value)>
constexpr bool is_pow2(I x) noexcept
{
    return x > static_cast<I>(0) && (x & static_cast<I>(x - 1)) == 0;
}

//------------------------------------------------------------------------------
// gcd
//------------------------------------------------------------------------------

namespace detail {

// Recursive so it stays a single-expression constexpr function (C++11 friendly).
template <typename R>
constexpr R gcd_impl(R a, R b) noexcept
{
    return b == 0 ? a : gcd_impl<R>(b, static_cast<R>(a % b));
}

} // namespace detail

// gcd(0, 0) == 0. The result is non-negative. Passing the minimum value of a
// signed type is undefined (see abs).
template <typename A, typename B, VX_REQUIRES(traits::is_integral<A>::value&& traits::is_integral<B>::value)>
constexpr typename traits::common_type<A, B>::type gcd(A a, B b) noexcept
{
    using R = typename traits::common_type<A, B>::type;
    return detail::gcd_impl<R>(math::abs(static_cast<R>(a)), math::abs(static_cast<R>(b)));
}

//------------------------------------------------------------------------------
// lcm
//------------------------------------------------------------------------------

// lcm(x, 0) == 0. The result is non-negative; overflow is not checked.
template <typename A, typename B, VX_REQUIRES(traits::is_integral<A>::value&& traits::is_integral<B>::value)>
constexpr typename traits::common_type<A, B>::type lcm(A a, B b) noexcept
{
    using R = typename traits::common_type<A, B>::type;
    return (a == 0 || b == 0)
        ? static_cast<R>(0)
        : static_cast<R>(math::abs(static_cast<R>(static_cast<R>(a) / math::gcd(a, b))) * math::abs(static_cast<R>(b)));
}

//------------------------------------------------------------------------------
// radians
//------------------------------------------------------------------------------

template <typename T, VX_REQUIRES(detail::is_num<T>::value)>
constexpr typename detail::promote_one<T>::type radians(T deg) noexcept
{
    using R = typename detail::promote_one<T>::type;
    return static_cast<R>(deg) * constants<R>::deg_to_rad();
}

//------------------------------------------------------------------------------
// degrees
//------------------------------------------------------------------------------

template <typename T, VX_REQUIRES(detail::is_num<T>::value)>
constexpr typename detail::promote_one<T>::type degrees(T rad) noexcept
{
    using R = typename detail::promote_one<T>::type;
    return static_cast<R>(rad) * constants<R>::rad_to_deg();
}

} // namespace math
} // namespace vx
