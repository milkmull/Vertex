# Header files for vertex/include/vertex/core
file(GLOB VX_CORE_HEADER_FILES
    "${CMAKE_CURRENT_SOURCE_DIR}/algorithm.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/bit.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/byte.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/flags.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/float.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/initializer_list.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/iterator.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/limits.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/math.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/memory.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/requires.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/scoped_enum.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/string.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/type_traits.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/types.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/utf.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/utility.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/hex.hpp"
)

target_sources(Vertex PRIVATE ${VX_CORE_HEADER_FILES})

add_subdirectory("${CMAKE_CURRENT_SOURCE_DIR}/algorithm")
add_subdirectory("${CMAKE_CURRENT_SOURCE_DIR}/bit")
add_subdirectory("${CMAKE_CURRENT_SOURCE_DIR}/error")
add_subdirectory("${CMAKE_CURRENT_SOURCE_DIR}/float")
add_subdirectory("${CMAKE_CURRENT_SOURCE_DIR}/functional")
add_subdirectory("${CMAKE_CURRENT_SOURCE_DIR}/math")
add_subdirectory("${CMAKE_CURRENT_SOURCE_DIR}/memory")
add_subdirectory("${CMAKE_CURRENT_SOURCE_DIR}/string")
add_subdirectory("${CMAKE_CURRENT_SOURCE_DIR}/time")
add_subdirectory("${CMAKE_CURRENT_SOURCE_DIR}/traits")
add_subdirectory("${CMAKE_CURRENT_SOURCE_DIR}/string_convert")
add_subdirectory("${CMAKE_CURRENT_SOURCE_DIR}/random")
add_subdirectory("${CMAKE_CURRENT_SOURCE_DIR}/container")
