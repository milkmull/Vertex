#--------------------------------------------------------------------
# General files
#--------------------------------------------------------------------

# Source files for vertex/include/vertex/core/bit
file(GLOB VX_CORE_BIT_HEADER_FILES
    # Configuration
    "${CMAKE_CURRENT_SOURCE_DIR}/_config/platform.hpp"

    # Common building blocks
    "${CMAKE_CURRENT_SOURCE_DIR}/_common/bit_ops_log2_based.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/_common/bit_compiler_ops.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/_common/bit_arch_ops.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/_common/bit_ops.hpp"

    # GCC backend
    "${CMAKE_CURRENT_SOURCE_DIR}/_backends/gcc/caps.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/_backends/gcc/bit_ops.hpp"

    # MSVC x86 backend
    "${CMAKE_CURRENT_SOURCE_DIR}/_backends/msvc_x86/caps.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/_backends/msvc_x86/bit_ops.hpp"

    # MSVC ARM backend
    "${CMAKE_CURRENT_SOURCE_DIR}/_backends/msvc_arm/caps.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/_backends/msvc_arm/bit_ops.hpp"

    # Windows backend
    "${CMAKE_CURRENT_SOURCE_DIR}/_backends/msvc/caps.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/_backends/msvc/bit_ops.hpp"

    # Generic backend
    "${CMAKE_CURRENT_SOURCE_DIR}/_backends/generic/caps.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/_backends/generic/bit_ops.hpp"
)

target_sources(Vertex PRIVATE ${VX_CORE_BIT_HEADER_FILES})
