#--------------------------------------------------------------------
# Version
#
# The version header is the single source of truth. Sets
# VX_PROJECT_VERSION to "major.minor.patch".
#--------------------------------------------------------------------

file(READ "${CMAKE_CURRENT_LIST_DIR}/../vertex/include/vertex/config/version.hpp" VX_VERSION_HEADER)

foreach(VX_PART IN ITEMS MAJOR MINOR PATCH)

    if(NOT VX_VERSION_HEADER MATCHES "#define[ \t]+VX_VERSION_${VX_PART}[ \t]+([0-9]+)")
        message(FATAL_ERROR "VX_VERSION_${VX_PART} not found in version.hpp")
    endif()

    set(VX_VERSION_${VX_PART} "${CMAKE_MATCH_1}")

endforeach()

set(VX_PROJECT_VERSION "${VX_VERSION_MAJOR}.${VX_VERSION_MINOR}.${VX_VERSION_PATCH}")
