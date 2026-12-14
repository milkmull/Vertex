#--------------------------------------------------------------------
# General files
#--------------------------------------------------------------------

# Source files for vertex/include/vertex/core/_cstr
file(GLOB VX_CORE_CSTR_HEADER_FILES
    # Configuration
    "${CMAKE_CURRENT_SOURCE_DIR}/_config/platform.hpp"

    # Common building blocks
    "${CMAKE_CURRENT_SOURCE_DIR}/_common/cstr_compiler_ops.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/_common/cstr_ops.hpp"

    # GCC backend
    "${CMAKE_CURRENT_SOURCE_DIR}/_backends/gcc/caps.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/_backends/gcc/intrinsics.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/_backends/gcc/cstr_ops.hpp"

    # MSVC backend
    "${CMAKE_CURRENT_SOURCE_DIR}/_backends/msvc/caps.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/_backends/msvc/intrinsics.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/_backends/msvc/cstr_ops.hpp"

    # Generic backend
    "${CMAKE_CURRENT_SOURCE_DIR}/_backends/generic/cstr_ops.hpp"
)

target_sources(Vertex PRIVATE ${VX_CORE_CSTR_HEADER_FILES})
