#--------------------------------------------------------------------
# General files
#--------------------------------------------------------------------

# Source files for vertex/include/vertex/core/memory
file(GLOB VX_CORE_MEM_HEADER_FILES
    "${CMAKE_CURRENT_SOURCE_DIR}/addressof.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/to_address.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/launder.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/object_lifetime.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/aligned_storage.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/variant_storage.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/allocator_traits.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/default_allocator.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/aligned_allocator.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/offsetof.hpp"

    # Configuration
    "${CMAKE_CURRENT_SOURCE_DIR}/_config/platform.hpp"

    # Common building blocks
    "${CMAKE_CURRENT_SOURCE_DIR}/_common/mem_compiler_ops.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/_common/mem_ops.hpp"

    # GCC backend
    "${CMAKE_CURRENT_SOURCE_DIR}/_backends/gcc/caps.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/_backends/gcc/intrinsics.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/_backends/gcc/mem_ops.hpp"

    # MSVC backend
    "${CMAKE_CURRENT_SOURCE_DIR}/_backends/msvc/caps.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/_backends/msvc/intrinsics.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/_backends/msvc/mem_ops.hpp"

    # Generic backend
    "${CMAKE_CURRENT_SOURCE_DIR}/_backends/generic/mem_ops.hpp"
)

target_sources(Vertex PRIVATE ${VX_CORE_MEM_HEADER_FILES})
