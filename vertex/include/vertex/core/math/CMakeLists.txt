#--------------------------------------------------------------------
# General files
#--------------------------------------------------------------------

# Source files for vertex/include/vertex/core/_math
file(GLOB VX_CORE_MATH_HEADER_FILES
    "${CMAKE_CURRENT_SOURCE_DIR}/_config/platform.hpp"

    "${CMAKE_CURRENT_SOURCE_DIR}/_common/math_compiler_ops.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/_common/math_ops.hpp"

    "${CMAKE_CURRENT_SOURCE_DIR}/_backends/gcc/caps.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/_backends/gcc/intrinsics.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/_backends/gcc/math_ops.hpp"

    "${CMAKE_CURRENT_SOURCE_DIR}/_backends/msvc/caps.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/_backends/msvc/intrinsics.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/_backends/msvc/math_ops.hpp"

    "${CMAKE_CURRENT_SOURCE_DIR}/_backends/generic/math_ops.hpp"

    "${CMAKE_CURRENT_SOURCE_DIR}/traits.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/constants.hpp"


    # basic
    "${CMAKE_CURRENT_SOURCE_DIR}/abs.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/fmod.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/remainder.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/fma.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/fmax.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/fmin.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/copy_sign.hpp"

    # exponential
    "${CMAKE_CURRENT_SOURCE_DIR}/exp.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/exp2.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/expm1.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/log.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/log2.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/log10.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/log1p.hpp"

    # power
    "${CMAKE_CURRENT_SOURCE_DIR}/pow.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/sqrt.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/cbrt.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/hypot.hpp"

    # trigonometric
    "${CMAKE_CURRENT_SOURCE_DIR}/sin.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/cos.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/sincos.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/tan.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/asin.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/acos.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/atan.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/atan2.hpp"

    # hyperbolic
    "${CMAKE_CURRENT_SOURCE_DIR}/sinh.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/cosh.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/tanh.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/asinh.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/acosh.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/atanh.hpp"

    # rounding
    "${CMAKE_CURRENT_SOURCE_DIR}/ceil.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/floor.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/trunc.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/round.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/rint.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/nearbyint.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/lround.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/llround.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/lrint.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/llrint.hpp"

    # float_manip
    "${CMAKE_CURRENT_SOURCE_DIR}/frexp.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/ldexp.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/modf.hpp"

    # classification
    "${CMAKE_CURRENT_SOURCE_DIR}/is_inf.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/is_finite.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/is_nan.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/signbit.hpp"

    # comparison
    "${CMAKE_CURRENT_SOURCE_DIR}/is_greater.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/is_greater_equal.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/is_less.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/is_less_equal.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/is_less_greater.hpp"

    # utility
    "${CMAKE_CURRENT_SOURCE_DIR}/min.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/max.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/clamp.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/sign.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/square.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/pow2.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/is_pow2.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/gcd.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/lcm.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/radians.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/degrees.hpp"
)

target_sources(Vertex PRIVATE ${VX_CORE_MATH_HEADER_FILES})
