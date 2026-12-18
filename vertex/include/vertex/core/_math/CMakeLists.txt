#--------------------------------------------------------------------
# General files
#--------------------------------------------------------------------

# Source files for vertex/include/vertex/core/_math
file(GLOB VX_CORE_MATH_HEADER_FILES
    "${CMAKE_CURRENT_SOURCE_DIR}/_config/platform.hpp"

    "${CMAKE_CURRENT_SOURCE_DIR}/_common/math_compiler_ops.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/_common/math_ops.hpp"

    "${CMAKE_CURRENT_SOURCE_DIR}/_backends/gcc/caps.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/_backends/gcc/intrinsics.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/_backends/gcc/math_ops.hpp"

    "${CMAKE_CURRENT_SOURCE_DIR}/_backends/msvc/caps.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/_backends/msvc/intrinsics.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/_backends/msvc/math_ops.hpp"

    "${CMAKE_CURRENT_SOURCE_DIR}/_backends/generic/math_ops.hpp"

    "${CMAKE_CURRENT_SOURCE_DIR}/traits.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/constants.hpp"
)

target_sources(Vertex PRIVATE ${VX_CORE_MATH_HEADER_FILES})
