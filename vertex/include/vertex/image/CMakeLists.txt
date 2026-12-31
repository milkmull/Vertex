#--------------------------------------------------------------------
# vertex/image
#--------------------------------------------------------------------

#--------------------------------------------------------------------
# Public options
#--------------------------------------------------------------------

if(VX_IMAGE_ENABLED)
    target_compile_definitions(Vertex PUBLIC VX_IMAGE_ENABLED)
endif()

target_sources(Vertex PRIVATE
    simd.hpp
    defs.hpp
    image.hpp

    load.hpp
    write.hpp
)
