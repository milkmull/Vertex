#--------------------------------------------------------------------
# General files
#--------------------------------------------------------------------

# Source files for vertex/include/vertex/core/float
file(GLOB VX_CORE_FLOAT_HEADER_FILES
    "${CMAKE_CURRENT_SOURCE_DIR}/float_bits.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/float_traits.hpp"
)

target_sources(Vertex PRIVATE ${VX_CORE_FLOAT_HEADER_FILES})
