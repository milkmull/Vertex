#--------------------------------------------------------------------
# General files
#--------------------------------------------------------------------

file(GLOB VX_CORE_STRING_CONVERT_FILES
    "${CMAKE_CURRENT_SOURCE_DIR}/_common/convert_helpers.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/from_string.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/to_string.hpp"
)

target_sources(Vertex PRIVATE ${VX_CORE_STRING_CONVERT_FILES})
