# Header files for vertex/include/vertex/core/functional
file(GLOB VX_CORE_FUNCTIONAL_HEADER_FILES
    "${CMAKE_CURRENT_SOURCE_DIR}/functional.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/hash.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/invoke.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/reference.hpp"
)

target_sources(Vertex PRIVATE ${VX_CORE_FUNCTIONAL_HEADER_FILES})
