#--------------------------------------------------------------------
# vertex/math
#--------------------------------------------------------------------

if(VX_MATH_SIMD_ENABLED)
    target_compile_definitions(Vertex PUBLIC VX_MATH_SIMD_ENABLED)
endif()

target_sources(Vertex PRIVATE
    config.hpp
    math.hpp
    color.hpp
    rect.hpp
    half.hpp

    # Core files
    core/constants.hpp
    core/types.hpp
    core/util.hpp

    core/types/base.hpp
    core/types/traits.hpp
    core/types/vec2.hpp
    core/types/vec3.hpp
    core/types/vec4.hpp
    core/types/mat2x2.hpp
    core/types/mat2x3.hpp
    core/types/mat2x4.hpp
    core/types/mat3x2.hpp
    core/types/mat3x3.hpp
    core/types/mat3x4.hpp
    core/types/mat4x2.hpp
    core/types/mat4x3.hpp
    core/types/mat4x4.hpp
    core/types/quat.hpp

    core/functions/common.hpp
    core/functions/comparison.hpp
    core/functions/exponential.hpp
    core/functions/geometric.hpp
    core/functions/interpolation.hpp
    core/functions/trigonometric.hpp
    core/functions/matrix.hpp
    core/functions/quaternion.hpp
    core/functions/quaternion_exponential.hpp
    core/functions/rotation_cast.hpp
    core/functions/euler_angles.hpp
    core/functions/swizzle.hpp

    core/transform/transform2d.hpp
    core/transform/transform3d.hpp
    core/transform/projection.hpp

    core/util/hash.hpp
    core/util/to_string.hpp
    core/util/iter.hpp

    core/easing.hpp

    # Color files
    color/types.hpp
    color/util.hpp

    color/types/base.hpp
    color/types/traits.hpp
    color/types/color.hpp
    color/types/color8.hpp

    color/functions/color.hpp
    color/functions/common.hpp
    color/functions/comparison.hpp
    color/functions/interpolation.hpp

    color/space/srgb.hpp
    color/space/hsl.hpp
    color/space/hsv.hpp

    color/util/hash.hpp
    color/util/to_string.hpp
    color/util/iter.hpp

    color/blend.hpp

    # Procedural files
    procedural/wrap.hpp
    procedural/sdf2d.hpp

    procedural/noise/noise_helpers.hpp
    procedural/noise/cellular_noise.hpp
    procedural/noise/perlin_noise.hpp
    procedural/noise/simplex_noise.hpp
    procedural/noise/noise_sampler.hpp

    # 2D Geometry files
    geometry/2d/types.hpp

    geometry/2d/types/base.hpp
    geometry/2d/types/traits.hpp

    geometry/2d/types/point.hpp
    geometry/2d/types/line.hpp
    geometry/2d/types/rect.hpp
    geometry/2d/types/circle.hpp
    geometry/2d/types/triangle.hpp
    geometry/2d/types/ray.hpp

    geometry/2d/functions/collision.hpp
    geometry/2d/functions/comparison.hpp
)

#--------------------------------------------------------------------
# simd
#--------------------------------------------------------------------

add_subdirectory(simd)
