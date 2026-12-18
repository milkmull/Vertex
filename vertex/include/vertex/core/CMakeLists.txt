# Source files for vertex/include/vertex/core
file(GLOB_RECURSE VX_CORE_HEADER_FILES CONFIGURE_DEPENDS

    # Base utilities
    "${CMAKE_CURRENT_SOURCE_DIR}/type_traits.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/functional.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/initializer_list.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/limits.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/utility.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/algorithm.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/termination.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/memory.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/object_lifetime.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/cstring.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/ctype.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/bit.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/integral_conversions.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/float.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/math.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/error_code.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/verify.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/iterator.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/reference.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/invoke.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/requires.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/aligned_storage.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/variant_storage.hpp"
)

target_sources(Vertex PRIVATE ${VX_CORE_HEADER_FILES})

add_subdirectory("${CMAKE_CURRENT_SOURCE_DIR}/_traits")
add_subdirectory("${CMAKE_CURRENT_SOURCE_DIR}/_term")
add_subdirectory("${CMAKE_CURRENT_SOURCE_DIR}/_mem")
add_subdirectory("${CMAKE_CURRENT_SOURCE_DIR}/_cstr")
add_subdirectory("${CMAKE_CURRENT_SOURCE_DIR}/_bit")
add_subdirectory("${CMAKE_CURRENT_SOURCE_DIR}/_float")
add_subdirectory("${CMAKE_CURRENT_SOURCE_DIR}/_math")
add_subdirectory("${CMAKE_CURRENT_SOURCE_DIR}/_util")
