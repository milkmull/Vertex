
#--------------------------------------------------------------------
# Platform specific files
#--------------------------------------------------------------------

if(VX_CMAKE_PLATFORM_WINDOWS)

    # Source files for windows
    file(GLOB VX_PLATFORM_SOURCE_FILES
        "${CMAKE_CURRENT_SOURCE_DIR}/windows.hpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/windows_tools.hpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/windows_tools.cpp"
    )

    target_sources(Vertex PRIVATE ${VX_PLATFORM_SOURCE_FILES})

elseif(VX_CMAKE_PLATFORM_UNIX)

    # Source files for linux
    file(GLOB VX_PLATFORM_SOURCE_FILES
        "${CMAKE_CURRENT_SOURCE_DIR}/unix.hpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/unix_tools.hpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/unix_tools.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/pthreads.hpp"
    )

    target_sources(Vertex PRIVATE ${VX_PLATFORM_SOURCE_FILES})

endif()
