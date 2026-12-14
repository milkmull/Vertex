#pragma once

#include <cmath>

#include "vertex/core/_math/constants.hpp"
#include "vertex/core/_float/float_bits.hpp"
#include "vertex/core/_float/float_traits.hpp"
#include "vertex/core/_math/traits.hpp"
#include "vertex/core/bit.hpp"

namespace vx {
namespace math {

//==============================================================================
// signbit
//==============================================================================

template <typename F, VX_REQUIRES(detail::is_fp<F>::value)>
VX_DETAIL_BIT_CAST_CONSTEXPR bool signbit(F x) noexcept
{
    if (VX_IS_CONSTANT_EVALUATED())
    {
        return float_bits<F>{ x }.sign();
    }
    else
    {
        return std::signbit(x);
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
// isnan
//==============================================================================

template <typename F, VX_REQUIRES(detail::is_fp<F>::value)>
VX_DETAIL_BIT_CAST_CONSTEXPR bool isnan(F x) noexcept
{
    if (VX_IS_CONSTANT_EVALUATED())
    {
        return float_bits<F>{ x }.is_nan();
    }
    else
    {
        return std::isnan(x);
    }
}

template <typename I, VX_REQUIRES(traits::is_integral<I>::value)>
constexpr bool isnan(I) noexcept
{
    return false;
}

//==============================================================================
// isinf
//==============================================================================

template <typename F, VX_REQUIRES(detail::is_fp<F>::value)>
VX_DETAIL_BIT_CAST_CONSTEXPR bool isinf(F x) noexcept
{
    if (VX_IS_CONSTANT_EVALUATED())
    {
        return float_bits<F>{ x }.is_inf();
    }
    else
    {
        return std::isinf(x);
    }
}

template <typename I, VX_REQUIRES(traits::is_integral<I>::value)>
constexpr bool isinf(I) noexcept
{
    return false;
}

//==============================================================================
// isfinite
//==============================================================================

template <typename F, VX_REQUIRES(detail::is_fp<F>::value)>
VX_DETAIL_BIT_CAST_CONSTEXPR bool isfinite(F x) noexcept
{
    if (VX_IS_CONSTANT_EVALUATED())
    {
        return float_bits<F>{ x }.is_finite();
    }
    else
    {
        return std::isfinite(x);
    }
}

template <typename I, VX_REQUIRES(traits::is_integral<I>::value)>
constexpr bool isfinite(I) noexcept
{
    return true;
}

//==============================================================================
// abs
//==============================================================================

template <typename F, VX_REQUIRES(detail::is_fp<F>::value)>
VX_DETAIL_BIT_CAST_CONSTEXPR F abs(F x) noexcept
{
    if (VX_IS_CONSTANT_EVALUATED())
    {
        using fb = float_bits<F>;
        using uint_type = typename fb::uint_type;
        return bit::bit_cast<F>(static_cast<uint_type>(fb{ x }.bits & ~float_traits<F>::sign_bit_mask));
    }
    else
    {
        return std::fabs(x);
    }
}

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

//==============================================================================
// copysign
//==============================================================================

template <typename F, VX_REQUIRES(detail::is_fp<F>::value)>
VX_DETAIL_BIT_CAST_CONSTEXPR F copysign(F mag, F sgn) noexcept
{
    if (VX_IS_CONSTANT_EVALUATED())
    {
        using fb = float_bits<F>;
        using uint_type = typename fb::uint_type;
        return bit::bit_cast<F>(static_cast<uint_type>(
            (fb{ mag }.bits & ~float_traits<F>::sign_bit_mask) | (fb{ sgn }.bits & float_traits<F>::sign_bit_mask)));
    }
    else
    {
        return std::copysign(mag, sgn);
    }
}

template <typename A, typename B, VX_REQUIRES(detail::is_mixed<A, B>::value)>
constexpr detail::promote_t<A, B> copysign(A x, B y) noexcept
{
    using R = detail::promote_t<A, B>;
    return math::copysign(static_cast<R>(x), static_cast<R>(y));
}

//==============================================================================
// min
//==============================================================================

template <typename A, typename B, VX_REQUIRES(detail::is_num<A>::value&& detail::is_num<B>::value)>
constexpr typename traits::common_type<A, B>::type min(A a, B b) noexcept
{
    using R = typename traits::common_type<A, B>::type;
    return (static_cast<R>(b) < static_cast<R>(a)) ? static_cast<R>(b) : static_cast<R>(a);
}

//==============================================================================
// max
//==============================================================================

template <typename A, typename B, VX_REQUIRES(detail::is_num<A>::value&& detail::is_num<B>::value)>
constexpr typename traits::common_type<A, B>::type max(A a, B b) noexcept
{
    using R = typename traits::common_type<A, B>::type;
    return (static_cast<R>(a) < static_cast<R>(b)) ? static_cast<R>(b) : static_cast<R>(a);
}

//==============================================================================
// fmod
//==============================================================================

inline float fmod(float x, float y) noexcept
{
    return std::fmod(x, y);
}

inline double fmod(double x, double y) noexcept
{
    return std::fmod(x, y);
}

template <typename A, typename B, VX_REQUIRES(detail::is_mixed<A, B>::value)>
inline detail::promote_t<A, B> fmod(A x, B y) noexcept
{
    using R = detail::promote_t<A, B>;
    return math::fmod(static_cast<R>(x), static_cast<R>(y));
}

//==============================================================================
// remainder
//==============================================================================

inline float remainder(float x, float y) noexcept
{
    return std::remainder(x, y);
}

inline double remainder(double x, double y) noexcept
{
    return std::remainder(x, y);
}

template <typename A, typename B, VX_REQUIRES(detail::is_mixed<A, B>::value)>
inline detail::promote_t<A, B> remainder(A x, B y) noexcept
{
    using R = detail::promote_t<A, B>;
    return math::remainder(static_cast<R>(x), static_cast<R>(y));
}

//==============================================================================
// fma
//==============================================================================

inline float fma(float x, float y, float z) noexcept
{
    return std::fma(x, y, z);
}

inline double fma(double x, double y, double z) noexcept
{
    return std::fma(x, y, z);
}

template <typename A,
    typename B,
    typename C,
    VX_REQUIRES(detail::is_num<A>::value&& detail::is_num<B>::value&& detail::is_num<C>::value &&
        !(traits::is_same<A, B>::value && traits::is_same<B, C>::value && detail::is_fp<A>::value))>
inline detail::promote3_t<A, B, C> fma(A x, B y, C z) noexcept
{
    using R = detail::promote3_t<A, B, C>;
    return math::fma(static_cast<R>(x), static_cast<R>(y), static_cast<R>(z));
}

//==============================================================================
// exp
//==============================================================================

inline float exp(float x) noexcept
{
    return std::exp(x);
}

inline double exp(double x) noexcept
{
    return std::exp(x);
}

template <typename I, VX_REQUIRES(traits::is_integral<I>::value)>
inline double exp(I x) noexcept
{
    return std::exp(static_cast<double>(x));
}

//==============================================================================
// exp2
//==============================================================================

inline float exp2(float x) noexcept
{
    return std::exp2(x);
}

inline double exp2(double x) noexcept
{
    return std::exp2(x);
}

template <typename I, VX_REQUIRES(traits::is_integral<I>::value)>
inline double exp2(I x) noexcept
{
    return std::exp2(static_cast<double>(x));
}

//==============================================================================
// log
//==============================================================================

inline float log(float x) noexcept
{
    return std::log(x);
}

inline double log(double x) noexcept
{
    return std::log(x);
}

template <typename I, VX_REQUIRES(traits::is_integral<I>::value)>
inline double log(I x) noexcept
{
    return std::log(static_cast<double>(x));
}

//==============================================================================
// log10
//==============================================================================

inline float log10(float x) noexcept
{
    return std::log10(x);
}

inline double log10(double x) noexcept
{
    return std::log10(x);
}

template <typename I, VX_REQUIRES(traits::is_integral<I>::value)>
inline double log10(I x) noexcept
{
    return std::log10(static_cast<double>(x));
}

//==============================================================================
// log2
//==============================================================================

inline float log2(float x) noexcept
{
    return std::log2(x);
}

inline double log2(double x) noexcept
{
    return std::log2(x);
}

template <typename I, VX_REQUIRES(traits::is_integral<I>::value)>
inline double log2(I x) noexcept
{
    return std::log2(static_cast<double>(x));
}

//==============================================================================
// sqrt
//==============================================================================

inline float sqrt(float x) noexcept
{
    return std::sqrt(x);
}

inline double sqrt(double x) noexcept
{
    return std::sqrt(x);
}

template <typename I, VX_REQUIRES(traits::is_integral<I>::value)>
inline double sqrt(I x) noexcept
{
    return std::sqrt(static_cast<double>(x));
}

//==============================================================================
// pow
//==============================================================================

inline float pow(float x, float y) noexcept
{
    return std::pow(x, y);
}

inline double pow(double x, double y) noexcept
{
    return std::pow(x, y);
}

template <typename A, typename B, VX_REQUIRES(detail::is_mixed<A, B>::value)>
inline detail::promote_t<A, B> pow(A x, B y) noexcept
{
    using R = detail::promote_t<A, B>;
    return math::pow(static_cast<R>(x), static_cast<R>(y));
}

//==============================================================================
// hypot
//==============================================================================

inline float hypot(float x, float y) noexcept
{
    return std::hypot(x, y);
}

inline double hypot(double x, double y) noexcept
{
    return std::hypot(x, y);
}

template <typename A, typename B, VX_REQUIRES(detail::is_mixed<A, B>::value)>
inline detail::promote_t<A, B> hypot(A x, B y) noexcept
{
    using R = detail::promote_t<A, B>;
    return math::hypot(static_cast<R>(x), static_cast<R>(y));
}

//==============================================================================
// sin
//==============================================================================

inline float sin(float x) noexcept
{
    return std::sin(x);
}

inline double sin(double x) noexcept
{
    return std::sin(x);
}

template <typename I, VX_REQUIRES(traits::is_integral<I>::value)>
inline double sin(I x) noexcept
{
    return std::sin(static_cast<double>(x));
}

//==============================================================================
// cos
//==============================================================================

inline float cos(float x) noexcept
{
    return std::cos(x);
}

inline double cos(double x) noexcept
{
    return std::cos(x);
}

template <typename I, VX_REQUIRES(traits::is_integral<I>::value)>
inline double cos(I x) noexcept
{
    return std::cos(static_cast<double>(x));
}

//==============================================================================
// tan
//==============================================================================

inline float tan(float x) noexcept
{
    return std::tan(x);
}

inline double tan(double x) noexcept
{
    return std::tan(x);
}

template <typename I, VX_REQUIRES(traits::is_integral<I>::value)>
inline double tan(I x) noexcept
{
    return std::tan(static_cast<double>(x));
}

//==============================================================================
// asin
//==============================================================================

inline float asin(float x) noexcept
{
    return std::asin(x);
}

inline double asin(double x) noexcept
{
    return std::asin(x);
}

template <typename I, VX_REQUIRES(traits::is_integral<I>::value)>
inline double asin(I x) noexcept
{
    return std::asin(static_cast<double>(x));
}

//==============================================================================
// acos
//==============================================================================

inline float acos(float x) noexcept
{
    return std::acos(x);
}

inline double acos(double x) noexcept
{
    return std::acos(x);
}

template <typename I, VX_REQUIRES(traits::is_integral<I>::value)>
inline double acos(I x) noexcept
{
    return std::acos(static_cast<double>(x));
}

//==============================================================================
// atan
//==============================================================================

inline float atan(float x) noexcept
{
    return std::atan(x);
}

inline double atan(double x) noexcept
{
    return std::atan(x);
}

template <typename I, VX_REQUIRES(traits::is_integral<I>::value)>
inline double atan(I x) noexcept
{
    return std::atan(static_cast<double>(x));
}

//==============================================================================
// atan2
//==============================================================================

inline float atan2(float x, float y) noexcept
{
    return std::atan2(x, y);
}

inline double atan2(double x, double y) noexcept
{
    return std::atan2(x, y);
}

template <typename A, typename B, VX_REQUIRES(detail::is_mixed<A, B>::value)>
inline detail::promote_t<A, B> atan2(A x, B y) noexcept
{
    using R = detail::promote_t<A, B>;
    return math::atan2(static_cast<R>(x), static_cast<R>(y));
}

//==============================================================================
// sinh
//==============================================================================

inline float sinh(float x) noexcept
{
    return std::sinh(x);
}

inline double sinh(double x) noexcept
{
    return std::sinh(x);
}

template <typename I, VX_REQUIRES(traits::is_integral<I>::value)>
inline double sinh(I x) noexcept
{
    return std::sinh(static_cast<double>(x));
}

//==============================================================================
// cosh
//==============================================================================

inline float cosh(float x) noexcept
{
    return std::cosh(x);
}

inline double cosh(double x) noexcept
{
    return std::cosh(x);
}

template <typename I, VX_REQUIRES(traits::is_integral<I>::value)>
inline double cosh(I x) noexcept
{
    return std::cosh(static_cast<double>(x));
}

//==============================================================================
// tanh
//==============================================================================

inline float tanh(float x) noexcept
{
    return std::tanh(x);
}

inline double tanh(double x) noexcept
{
    return std::tanh(x);
}

template <typename I, VX_REQUIRES(traits::is_integral<I>::value)>
inline double tanh(I x) noexcept
{
    return std::tanh(static_cast<double>(x));
}

//==============================================================================
// asinh
//==============================================================================

inline float asinh(float x) noexcept
{
    return std::asinh(x);
}

inline double asinh(double x) noexcept
{
    return std::asinh(x);
}

template <typename I, VX_REQUIRES(traits::is_integral<I>::value)>
inline double asinh(I x) noexcept
{
    return std::asinh(static_cast<double>(x));
}

//==============================================================================
// acosh
//==============================================================================

inline float acosh(float x) noexcept
{
    return std::acosh(x);
}

inline double acosh(double x) noexcept
{
    return std::acosh(x);
}

template <typename I, VX_REQUIRES(traits::is_integral<I>::value)>
inline double acosh(I x) noexcept
{
    return std::acosh(static_cast<double>(x));
}

//==============================================================================
// atanh
//==============================================================================

inline float atanh(float x) noexcept
{
    return std::atanh(x);
}

inline double atanh(double x) noexcept
{
    return std::atanh(x);
}

template <typename I, VX_REQUIRES(traits::is_integral<I>::value)>
inline double atanh(I x) noexcept
{
    return std::atanh(static_cast<double>(x));
}

//==============================================================================
// ceil
//==============================================================================

inline float ceil(float x) noexcept
{
    return std::ceil(x);
}

inline double ceil(double x) noexcept
{
    return std::ceil(x);
}

template <typename I, VX_REQUIRES(traits::is_integral<I>::value)>
inline double ceil(I x) noexcept
{
    return std::ceil(static_cast<double>(x));
}

//==============================================================================
// floor
//==============================================================================

inline float floor(float x) noexcept
{
    return std::floor(x);
}

inline double floor(double x) noexcept
{
    return std::floor(x);
}

template <typename I, VX_REQUIRES(traits::is_integral<I>::value)>
inline double floor(I x) noexcept
{
    return std::floor(static_cast<double>(x));
}

//==============================================================================
// trunc
//==============================================================================

inline float trunc(float x) noexcept
{
    return std::trunc(x);
}

inline double trunc(double x) noexcept
{
    return std::trunc(x);
}

template <typename I, VX_REQUIRES(traits::is_integral<I>::value)>
inline double trunc(I x) noexcept
{
    return std::trunc(static_cast<double>(x));
}

//==============================================================================
// round
//==============================================================================

inline float round(float x) noexcept
{
    return std::round(x);
}

inline double round(double x) noexcept
{
    return std::round(x);
}

template <typename I, VX_REQUIRES(traits::is_integral<I>::value)>
inline double round(I x) noexcept
{
    return std::round(static_cast<double>(x));
}

//==============================================================================
// frexp
//==============================================================================

inline float frexp(float x, int* exp) noexcept
{
    return std::frexp(x, exp);
}

inline double frexp(double x, int* exp) noexcept
{
    return std::frexp(x, exp);
}

template <typename I, VX_REQUIRES(traits::is_integral<I>::value)>
inline double frexp(I x, int* exp) noexcept
{
    return std::frexp(static_cast<double>(x), exp);
}

//==============================================================================
// ldexp
//==============================================================================

inline float ldexp(float x, int exp) noexcept
{
    return std::ldexp(x, exp);
}
inline double ldexp(double x, int exp) noexcept
{
    return std::ldexp(x, exp);
}

template <typename I, VX_REQUIRES(traits::is_integral<I>::value)>
inline double ldexp(I x, int exp) noexcept
{
    return std::ldexp(static_cast<double>(x), exp);
}

//==============================================================================
// modf
//==============================================================================

inline float modf(float x, float* iptr) noexcept
{
    return std::modf(x, iptr);
}

inline double modf(double x, double* iptr) noexcept
{
    return std::modf(x, iptr);
}

//==============================================================================
// clamp
//==============================================================================

// clamp: precondition lo <= hi (not checked). A NaN value is returned unchanged (propagates).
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

//==============================================================================
// sign
//==============================================================================

// sign: -1, 0 or +1 in the type of the argument. sign(+-0.0) == 0 and sign(NaN) == 0.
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

//==============================================================================
// square
//==============================================================================

// square: same type in, same type out (no promotion to double).
template <typename T, VX_REQUIRES(detail::is_num<T>::value)>
constexpr T square(T x) noexcept
{
    return static_cast<T>(x * x);
}

//==============================================================================
// radians
//==============================================================================

template <typename T, VX_REQUIRES(detail::is_num<T>::value)>
constexpr typename detail::promote_one<T>::type radians(T deg) noexcept
{
    using R = typename detail::promote_one<T>::type;
    return static_cast<R>(deg) * constants<R>::deg_to_rad();
}

//==============================================================================
// degrees
//==============================================================================

template <typename T, VX_REQUIRES(detail::is_num<T>::value)>
constexpr typename detail::promote_one<T>::type degrees(T rad) noexcept
{
    using R = typename detail::promote_one<T>::type;
    return static_cast<R>(rad) * constants<R>::rad_to_deg();
}

} // namespace math
} // namespace vx
