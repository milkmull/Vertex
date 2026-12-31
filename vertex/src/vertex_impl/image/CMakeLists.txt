#--------------------------------------------------------------------
# vertex_impl/image
#--------------------------------------------------------------------

# stb_image
target_include_directories(Vertex PRIVATE "${VX_THIRD_PARTY_DIR}/stb_image/include")

target_sources(Vertex PRIVATE
    "${VX_THIRD_PARTY_DIR}/stb_image/include/stb_image/stb_image.h"
    "${VX_THIRD_PARTY_DIR}/stb_image/include/stb_image/stb_image_write.h"
)

target_sources(Vertex PRIVATE
    util.hpp
    load.cpp
    write.cpp
)
