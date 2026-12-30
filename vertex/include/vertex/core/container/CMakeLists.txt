#--------------------------------------------------------------------
# General files
#--------------------------------------------------------------------

file(GLOB VX_CORE_CONTAINER_HEADER_FILES
    "${CMAKE_CURRENT_SOURCE_DIR}/_common/pointer_iterator.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/_common/compressed_pair.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/_common/dynamic_array_base.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/array.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/bitset.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/span.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/growth_policy.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/vector.hpp"
)

target_sources(Vertex PRIVATE ${VX_CORE_CONTAINER_HEADER_FILES})
