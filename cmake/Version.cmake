#--------------------------------------------------------------------
# Version
#
# The version header is the single source of truth. Sets
# VX_PROJECT_VERSION to "major.minor.patch". Requires Functions.cmake.
#--------------------------------------------------------------------

vx_parse_version_from_header(
    "${CMAKE_CURRENT_SOURCE_DIR}/vertex/include/vertex/config/version.hpp"
    VX_MAJOR_VERSION
    VX_MINOR_VERSION
    VX_PATCH_VERSION
)

set(VX_PROJECT_VERSION "${VX_MAJOR_VERSION}.${VX_MINOR_VERSION}.${VX_PATCH_VERSION}")
