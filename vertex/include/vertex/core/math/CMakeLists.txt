#--------------------------------------------------------------------
# vertex/core/math
#--------------------------------------------------------------------

target_sources(Vertex PRIVATE
    _config/platform.hpp

    _common/math_compiler_ops.hpp
    _common/math_ops.hpp

    _backends/gcc/caps.hpp
    _backends/gcc/intrinsics.hpp
    _backends/gcc/math_ops.hpp

    _backends/msvc/caps.hpp
    _backends/msvc/intrinsics.hpp
    _backends/msvc/math_ops.hpp

    _backends/generic/math_ops.hpp

    traits.hpp
    constants.hpp

    # basic
    abs.hpp
    fmod.hpp
    remainder.hpp
    fma.hpp
    fmax.hpp
    fmin.hpp
    copy_sign.hpp

    # exponential
    exp.hpp
    exp2.hpp
    expm1.hpp
    log.hpp
    log2.hpp
    log10.hpp
    log1p.hpp

    # power
    pow.hpp
    sqrt.hpp
    cbrt.hpp
    hypot.hpp

    # trigonometric
    sin.hpp
    cos.hpp
    sincos.hpp
    tan.hpp
    asin.hpp
    acos.hpp
    atan.hpp
    atan2.hpp

    # hyperbolic
    sinh.hpp
    cosh.hpp
    tanh.hpp
    asinh.hpp
    acosh.hpp
    atanh.hpp

    # rounding
    ceil.hpp
    floor.hpp
    trunc.hpp
    round.hpp
    rint.hpp
    nearbyint.hpp
    lround.hpp
    llround.hpp
    lrint.hpp
    llrint.hpp

    # float_manip
    frexp.hpp
    ldexp.hpp
    modf.hpp

    # classification
    is_inf.hpp
    is_finite.hpp
    is_nan.hpp
    signbit.hpp

    # comparison
    is_greater.hpp
    is_greater_equal.hpp
    is_less.hpp
    is_less_equal.hpp
    is_less_greater.hpp

    # utility
    min.hpp
    max.hpp
    clamp.hpp
    sign.hpp
    square.hpp
    pow2.hpp
    is_pow2.hpp
    gcd.hpp
    lcm.hpp
    radians.hpp
    degrees.hpp
)
