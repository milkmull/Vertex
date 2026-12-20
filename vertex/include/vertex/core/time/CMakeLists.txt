#--------------------------------------------------------------------
# General files
#--------------------------------------------------------------------

# Source files for vertex/include/vertex/core/time
file(GLOB VX_CORE_TIME_HEADER_FILES
    "${CMAKE_CURRENT_SOURCE_DIR}/duration.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/time_point.hpp"
)

target_sources(Vertex PRIVATE ${VX_CORE_TIME_HEADER_FILES})
