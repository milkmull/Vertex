#pragma once

#include "vertex/math/core/functions/geometric.hpp"

namespace vx {
namespace math {

// https://math.stackexchange.com/questions/939229/unit-quaternion-to-a-scalar-power
// https://en.wikipedia.org/wiki/Quaternion#Functions_of_a_quaternion_variable

///////////////////////////////////////////////////////////////////////////////
// pow
///////////////////////////////////////////////////////////////////////////////

// q = a + bi + cj + dk = a + v 
// angle = arccos(a / |q|)
// pow(q, x) = pow(|q|, x) * { cos(x * angle) + (v / |v|) * sin(x * angle) }

template <typename T>
VX_FORCE_INLINE constexpr quat_t<T> pow(const quat_t<T>& q, T x) noexcept
{
    const T zero = static_cast<T>(0);
    const vec<3, T> v = q.xyz();
    const T vmag = length(v);
    const T qmag = length(q);

    // zero and positive reals: follow the scalar pow rules
    if (qmag == zero || (vmag == zero && q.w > zero))
    {
        const T base = qmag == zero ? zero : q.w;
        return quat_t<T>(pow(base, x), zero, zero, zero);
    }

    const T xangle = x * atan2(vmag, q.w);
    const T qmagx = pow(qmag, x);
    const T r = qmagx * cos(xangle);
    const T s = qmagx * sin(xangle);

    // negative real: use the i axis by convention
    if (vmag == zero)
    {
        return quat_t<T>(r, s, zero, zero);
    }

    return quat_t<T>(r, (v / vmag) * s);
}

///////////////////////////////////////////////////////////////////////////////
// exp
///////////////////////////////////////////////////////////////////////////////

// q = a + bi + cj + dk = a + v 
// exp(q) = exp(a) * { cos|v| + (v / |v|) * sin|q| }

template <typename T>
VX_FORCE_INLINE constexpr quat_t<T> exp(const quat_t<T>& q) noexcept
{
    const vec<3, T> v = q.xyz();
    const T vmag = length(v);

    if (vmag <= constants<T>::epsilon)
    {
        // if q only has a positive real part, take the exp like a real number
        return quat_t<T>(
            exp(q.w),
            static_cast<T>(0),
            static_cast<T>(0),
            static_cast<T>(0)
        );
    }

    const T ea = exp(q.w);
    const T r = ea * cos(vmag);
    const vec<3, T> i = ea * v * (static_cast<T>(1) / vmag) * sin(vmag);

    return quat_t<T>(r, i);
}

///////////////////////////////////////////////////////////////////////////////
// log
///////////////////////////////////////////////////////////////////////////////

// q = a + bi + cj + dk = a + v 
// ln(q) = { ln|q| + (v / |v|) * arccos(a / |q|) }

template <typename T>
VX_FORCE_INLINE constexpr quat_t<T> log(const quat_t<T>& q) noexcept
{
    const T zero = static_cast<T>(0);
    const vec<3, T> v = q.xyz();
    const T vmag = length(v);
    const T qmag = length(q);

    // log(0): real part is -inf, vector part is zero
    if (qmag == zero)
    {
        return quat_t<T>(-constants<T>::infinity, zero, zero, zero);
    }

    const T angle = atan2(vmag, q.w);

    // pure real: a negative value uses the i axis by convention
    if (vmag == zero)
    {
        return quat_t<T>(log(qmag), angle, zero, zero);
    }

    return quat_t<T>(log(qmag), (v / vmag) * angle);
}


///////////////////////////////////////////////////////////////////////////////
// sqrt
///////////////////////////////////////////////////////////////////////////////

template <typename T>
VX_FORCE_INLINE constexpr quat_t<T> sqrt(const quat_t<T>& q) noexcept
{
    return pow(q, static_cast<T>(0.5));
}

} // namespace math
} // namespace vx
