
#--------------------------------------------------------------------
# General files
#--------------------------------------------------------------------

# Source files for vertex/src/vertex_impl/os
file(GLOB VX_OS_SOURCE_FILES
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
file(GLOB VX_OS_DUMMY_SOURCE_FILES
    "${CMAKE_CURRENT_SOURCE_DIR}/_platform/dummy/dummy_error.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/_platform/dummy/dummy_handle.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/_platform/dummy/dummy_io.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/_platform/dummy/dummy_filesystem.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/_platform/dummy/dummy_locale.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/_platform/dummy/dummy_mutex.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/_platform/dummy/dummy_process.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/_platform/dummy/dummy_random.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/_platform/dummy/dummy_shared_library.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/_platform/dummy/dummy_system_info.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/_platform/dummy/dummy_thread.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/_platform/dummy/dummy_time.hpp"
)

target_sources(Vertex PRIVATE ${VX_OS_DUMMY_SOURCE_FILES})

if(VX_CMAKE_PLATFORM_WINDOWS)

    # Source files for windows
    file(GLOB VX_OS_PLATFORM_SOURCE_FILES
        "${CMAKE_CURRENT_SOURCE_DIR}/_platform/windows/windows_header.hpp"
        #"${CMAKE_CURRENT_SOURCE_DIR}/_platform/windows/windows_tools.hpp"
        #"${CMAKE_CURRENT_SOURCE_DIR}/_platform/windows/windows_tools.cpp"

        "${CMAKE_CURRENT_SOURCE_DIR}/_platform/windows/windows_stream.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/_platform/windows/windows_error_code.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/_platform/windows/windows_error_format.cpp"
        #"${CMAKE_CURRENT_SOURCE_DIR}/_platform/windows/windows_time_helpers.hpp"

        #"${CMAKE_CURRENT_SOURCE_DIR}/_platform/windows/windows_error.cpp"
        #"${CMAKE_CURRENT_SOURCE_DIR}/_platform/windows/windows_handle.cpp"
        #"${CMAKE_CURRENT_SOURCE_DIR}/_platform/windows/windows_io.cpp"
        #"${CMAKE_CURRENT_SOURCE_DIR}/_platform/windows/windows_file.cpp"
        #"${CMAKE_CURRENT_SOURCE_DIR}/_platform/windows/windows_filesystem.hpp"
        #"${CMAKE_CURRENT_SOURCE_DIR}/_platform/windows/windows_filesystem.cpp"
        #"${CMAKE_CURRENT_SOURCE_DIR}/_platform/windows/windows_locale.hpp"
        #"${CMAKE_CURRENT_SOURCE_DIR}/_platform/windows/windows_locale.cpp"
        #"${CMAKE_CURRENT_SOURCE_DIR}/_platform/windows/windows_mutex.hpp"
        #"${CMAKE_CURRENT_SOURCE_DIR}/_platform/windows/windows_mutex.cpp"
        #"${CMAKE_CURRENT_SOURCE_DIR}/_platform/windows/windows_process.hpp"
        #"${CMAKE_CURRENT_SOURCE_DIR}/_platform/windows/windows_process.cpp"
        #"${CMAKE_CURRENT_SOURCE_DIR}/_platform/windows/windows_random.hpp"
        #"${CMAKE_CURRENT_SOURCE_DIR}/_platform/windows/windows_random.cpp"
        ##"${CMAKE_CURRENT_SOURCE_DIR}/_platform/windows/windows_shared_library.cpp"
        #"${CMAKE_CURRENT_SOURCE_DIR}/_platform/windows/windows_system_info.hpp"
        #"${CMAKE_CURRENT_SOURCE_DIR}/_platform/windows/windows_system_info.cpp"
        #"${CMAKE_CURRENT_SOURCE_DIR}/_platform/windows/windows_system_memory.hpp"
        #"${CMAKE_CURRENT_SOURCE_DIR}/_platform/windows/windows_thread.hpp"
        #"${CMAKE_CURRENT_SOURCE_DIR}/_platform/windows/windows_time.hpp"
        #"${CMAKE_CURRENT_SOURCE_DIR}/_platform/windows/windows_time.cpp"
    )

    target_sources(Vertex PRIVATE ${VX_OS_PLATFORM_SOURCE_FILES})

elseif(VX_CMAKE_PLATFORM_UNIX)

    # Source files for linux
    file(GLOB VX_OS_PLATFORM_SOURCE_FILES
        "${CMAKE_CURRENT_SOURCE_DIR}/_platform/unix/unix_header.hpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/_platform/unix/unix_tools.hpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/_platform/unix/unix_tools.cpp"

        "${CMAKE_CURRENT_SOURCE_DIR}/_platform/unix/unix_handle.hpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/_platform/unix/unix_error.hpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/_platform/unix/unix_io.hpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/_platform/unix/unix_io.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/_platform/unix/unix_file.hpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/_platform/unix/unix_filesystem.hpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/_platform/unix/unix_filesystem.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/_platform/unix/unix_locale.hpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/_platform/unix/unix_locale.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/_platform/unix/unix_mutex.hpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/_platform/unix/unix_process.hpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/_platform/unix/unix_process.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/_platform/unix/unix_random.hpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/_platform/unix/unix_random.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/_platform/unix/unix_shared_library.hpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/_platform/unix/unix_system_info.hpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/_platform/unix/unix_system_info.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/_platform/unix/unix_system_memory.hpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/_platform/unix/unix_thread.hpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/_platform/unix/unix_time.hpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/_platform/unix/unix_time.cpp"
    )

    target_sources(Vertex PRIVATE ${VX_OS_PLATFORM_SOURCE_FILES})

endif()
