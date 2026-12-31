#--------------------------------------------------------------------
# vertex/math/simd
#--------------------------------------------------------------------

target_sources(Vertex PRIVATE
    arch/config.hpp
    arch/vec_default.hpp
    arch/mat_default.hpp
    arch/quat_default.hpp

    vec4f.hpp
    mat4f.hpp
    quatf.hpp

    # x86
    arch/x86/vec4f.hpp
    arch/x86/mat4f.hpp
    arch/x86/quatf.hpp

    # neon (not written yet)
    #arch/neon/vec4f.hpp
    #arch/neon/mat4f.hpp
    #arch/neon/quatf.hpp
)
