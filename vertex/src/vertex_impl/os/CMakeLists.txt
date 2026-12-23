
#--------------------------------------------------------------------
# General files
#--------------------------------------------------------------------

# Source files for vertex/src/vertex_impl/os
file(GLOB VX_OS_SOURCE_FILES
    "${CMAKE_CURRENT_SOURCE_DIR}/failure.hpp"

    #"${CMAKE_CURRENT_SOURCE_DIR}/_platform/platform_handle.hpp"
    #"${CMAKE_CURRENT_SOURCE_DIR}/handle.cpp"
    #
    #"${CMAKE_CURRENT_SOURCE_DIR}/_platform/platform_filesystem.hpp"
    #"${CMAKE_CURRENT_SOURCE_DIR}/filesystem.cpp"
    #
    #"${CMAKE_CURRENT_SOURCE_DIR}/_platform/platform_locale.hpp"
    #"${CMAKE_CURRENT_SOURCE_DIR}/locale.cpp"
    #
    #"${CMAKE_CURRENT_SOURCE_DIR}/_platform/platform_mutex.hpp"
    #"${CMAKE_CURRENT_SOURCE_DIR}/mutex.cpp"
    #
    #"${CMAKE_CURRENT_SOURCE_DIR}/_platform/platform_process.hpp"
    #"${CMAKE_CURRENT_SOURCE_DIR}/process.cpp"
    #
    #"${CMAKE_CURRENT_SOURCE_DIR}/_platform/platform_random.hpp"
    #"${CMAKE_CURRENT_SOURCE_DIR}/random.cpp"
    #
    #"${CMAKE_CURRENT_SOURCE_DIR}/_platform/platform_shared_library.hpp"
    #"${CMAKE_CURRENT_SOURCE_DIR}/shared_library.cpp"
    #
    #"${CMAKE_CURRENT_SOURCE_DIR}/_platform/platform_system_info.hpp"
    #"${CMAKE_CURRENT_SOURCE_DIR}/system_info.cpp"
    #
    #"${CMAKE_CURRENT_SOURCE_DIR}/_platform/platform_thread.hpp"
    #"${CMAKE_CURRENT_SOURCE_DIR}/thread.cpp"
    #
    #"${CMAKE_CURRENT_SOURCE_DIR}/_platform/platform_time.hpp"
    #"${CMAKE_CURRENT_SOURCE_DIR}/time.cpp"
)

target_sources(Vertex PRIVATE ${VX_OS_SOURCE_FILES})

#--------------------------------------------------------------------
# Platform specific files
#--------------------------------------------------------------------

# Header files for dummy modules
#add_subdirectory("${CMAKE_CURRENT_SOURCE_DIR}/dummy")

if(VX_CMAKE_PLATFORM_WINDOWS)

    add_subdirectory("${CMAKE_CURRENT_SOURCE_DIR}/windows")

elseif(VX_CMAKE_PLATFORM_UNIX)

    add_subdirectory("${CMAKE_CURRENT_SOURCE_DIR}/unix")

endif()
