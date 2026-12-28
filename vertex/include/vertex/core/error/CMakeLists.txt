# Header files for vertex/include/vertex/core/error
file(GLOB VX_CORE_ERROR_HEADER_FILES
    "${CMAKE_CURRENT_SOURCE_DIR}/assert.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/error_code.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/expected.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/fail_fast.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/verify.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/return_macros.hpp"
)

target_sources(Vertex PRIVATE ${VX_CORE_ERROR_HEADER_FILES})

add_subdirectory("${CMAKE_CURRENT_SOURCE_DIR}/_fail_fast")
