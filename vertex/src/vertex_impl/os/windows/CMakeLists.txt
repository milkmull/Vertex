
#--------------------------------------------------------------------
# General files
#--------------------------------------------------------------------

# Source files for windows
file(GLOB VX_OS_PLATFORM_SOURCE_FILES
    "${CMAKE_CURRENT_SOURCE_DIR}/windows.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/error_code.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/error_format.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/error_helpers.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/handle.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/stream.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/io.cpp"
)

target_sources(Vertex PRIVATE ${VX_OS_PLATFORM_SOURCE_FILES})
