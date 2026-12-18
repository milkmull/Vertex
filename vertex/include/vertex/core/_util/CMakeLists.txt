#--------------------------------------------------------------------
# General files
#--------------------------------------------------------------------

# Source files for vertex/include/vertex/core/_util
file(GLOB VX_CORE_UTIL_HEADER_FILES
    "${CMAKE_CURRENT_SOURCE_DIR}/invoke_helpers.hpp"
)

target_sources(Vertex PRIVATE ${VX_CORE_UTIL_HEADER_FILES})
