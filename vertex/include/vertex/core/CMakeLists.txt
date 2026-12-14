# Source files for vertex/include/vertex/core
file(GLOB_RECURSE VX_CORE_HEADER_FILES CONFIGURE_DEPENDS

    # Base utilities
    "${CMAKE_CURRENT_SOURCE_DIR}/type_traits.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/limits.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/util.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/pair.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/termination.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/memory.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/cstring.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/bit.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/integral_conversions.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/float.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/math.hpp"
)

target_sources(Vertex PRIVATE ${VX_CORE_HEADER_FILES})

add_subdirectory("${CMAKE_CURRENT_SOURCE_DIR}/_term")
add_subdirectory("${CMAKE_CURRENT_SOURCE_DIR}/_mem")
add_subdirectory("${CMAKE_CURRENT_SOURCE_DIR}/_cstr")
add_subdirectory("${CMAKE_CURRENT_SOURCE_DIR}/_bit")
add_subdirectory("${CMAKE_CURRENT_SOURCE_DIR}/_float")
add_subdirectory("${CMAKE_CURRENT_SOURCE_DIR}/_math")
