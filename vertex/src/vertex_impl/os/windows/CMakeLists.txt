
#--------------------------------------------------------------------
# General files
#--------------------------------------------------------------------

# Source files for windows
file(GLOB VX_OS_PLATFORM_SOURCE_FILES
    "${CMAKE_CURRENT_SOURCE_DIR}/windows.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/error_code.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/error_format.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/handle.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/stream.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/io.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/shared_library.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/entropy.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/time_helpers.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/time.cpp"
)

target_sources(Vertex PRIVATE ${VX_OS_PLATFORM_SOURCE_FILES})
