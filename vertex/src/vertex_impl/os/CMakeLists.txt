
#--------------------------------------------------------------------
# General files
#--------------------------------------------------------------------

# Source files for vertex/src/vertex_impl/os
file(GLOB VX_OS_SOURCE_FILES
    "${CMAKE_CURRENT_SOURCE_DIR}/failure.hpp"
)

target_sources(Vertex PRIVATE ${VX_OS_SOURCE_FILES})

#--------------------------------------------------------------------
# Platform specific files
#--------------------------------------------------------------------

# Header files for dummy modules
#add_subdirectory("${CMAKE_CURRENT_SOURCE_DIR}/dummy")

if(VX_CMAKE_OS_WINDOWS)

    add_subdirectory("${CMAKE_CURRENT_SOURCE_DIR}/windows")

#elseif(VX_CMAKE_OS_UNIX)

    add_subdirectory("${CMAKE_CURRENT_SOURCE_DIR}/unix")

endif()
