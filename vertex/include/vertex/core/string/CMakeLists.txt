#--------------------------------------------------------------------
# General files
#--------------------------------------------------------------------

# Source files for vertex/include/vertex/core/string
file(GLOB VX_CORE_STR_HEADER_FILES
    "${CMAKE_CURRENT_SOURCE_DIR}/character.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/char_traits.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/cstring.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/cstring_view.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/search.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/string_compare.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/string_modify.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/string_utils.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/string_view.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/_common/str_bounds.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/_common/str_access.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/_common/str_common.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/string_cast.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/transcode.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/string.hpp"

    # Configuration
    "${CMAKE_CURRENT_SOURCE_DIR}/_config/platform.hpp"

    # Common building blocks
    "${CMAKE_CURRENT_SOURCE_DIR}/_common/str_compiler_ops.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/_common/str_ops.hpp"

    # GCC backend
    "${CMAKE_CURRENT_SOURCE_DIR}/_backends/gcc/caps.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/_backends/gcc/intrinsics.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/_backends/gcc/str_ops.hpp"

    # MSVC backend
    "${CMAKE_CURRENT_SOURCE_DIR}/_backends/msvc/caps.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/_backends/msvc/intrinsics.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/_backends/msvc/str_ops.hpp"

    # Generic backend
    "${CMAKE_CURRENT_SOURCE_DIR}/_backends/generic/str_ops.hpp"

    #utilities
    "${CMAKE_CURRENT_SOURCE_DIR}/_backends/generic/str_ops.hpp"
)

target_sources(Vertex PRIVATE ${VX_CORE_STR_HEADER_FILES})
