# Source files for vertex/include/vertex/core
file(GLOB_RECURSE VX_CORE_HEADER_FILES CONFIGURE_DEPENDS

    # Base utilities
    "${CMAKE_CURRENT_SOURCE_DIR}/type_traits.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/limits.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/util.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/memory.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/_detail/bit_intrinsics.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/bit.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/integral_conversions.hpp"
)

target_sources(Vertex PRIVATE ${VX_CORE_HEADER_FILES})

add_subdirectory("${CMAKE_CURRENT_SOURCE_DIR}/_bit")
