#--------------------------------------------------------------------
# General files
#--------------------------------------------------------------------

# Source files for vertex/include/vertex/core/error/_fail_fast
file(GLOB VX_CORE_FAIL_FAST_HEADER_FILES
    # Configuration
    "${CMAKE_CURRENT_SOURCE_DIR}/_config/platform.hpp"

    # Common building blocks
    "${CMAKE_CURRENT_SOURCE_DIR}/_common/types.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/_common/fail_fast_ops.hpp"

    # GCC backend
    "${CMAKE_CURRENT_SOURCE_DIR}/_backends/gcc/fail_fast_ops.hpp"

    # MSVC backend
    "${CMAKE_CURRENT_SOURCE_DIR}/_backends/msvc/fail_fast_ops.hpp"
)

target_sources(Vertex PRIVATE ${VX_CORE_FAIL_FAST_HEADER_FILES})
