#--------------------------------------------------------------------
# General files
#--------------------------------------------------------------------

# Source files for vertex/include/vertex/core/_math
file(GLOB VX_CORE_MATH_HEADER_FILES
    "${CMAKE_CURRENT_SOURCE_DIR}/traits.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/constants.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/math.hpp"
)

target_sources(Vertex PRIVATE ${VX_CORE_MATH_HEADER_FILES})
