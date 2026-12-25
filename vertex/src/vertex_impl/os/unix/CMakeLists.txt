
#--------------------------------------------------------------------
# General files
#--------------------------------------------------------------------

# Source files for unix
file(GLOB VX_OS_UNIX_SOURCE_FILES
    "${CMAKE_CURRENT_SOURCE_DIR}/unix.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/error_code.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/error_format.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/handle.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/stream.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/io.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/pipe.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/environment.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/process.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/shared_library.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/entropy.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/time_helpers.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/time.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/filesystem.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/mutex.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/thread.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/locale.cpp"
)

target_sources(Vertex PRIVATE ${VX_OS_UNIX_SOURCE_FILES})

# Use 64-bit file offsets (off_t), including on 32-bit systems, so files over
# 2 GB work with lseek, ftruncate, fstat and friends. No effect on 64-bit.
#
# Must be set before any system header is included, so it is defined here
# rather than in a source file. unix.hpp has a static_assert that checks it.
#
# Old 32-bit Android versions only partly support this: check those builds
# if Android becomes a target.
target_compile_definitions(Vertex PRIVATE _FILE_OFFSET_BITS=64)
