#--------------------------------------------------------------------
# vertex_impl/os/unix
#--------------------------------------------------------------------

target_sources(Vertex PRIVATE
    unix.hpp
    line_reader.hpp
    error_code.cpp
    error_format.cpp
    handle.cpp
    stream.cpp
    io.cpp
    pipe.cpp
    environment.cpp
    process.cpp
    shared_library.cpp
    entropy.cpp
    time.cpp
    filesystem.cpp
    mutex.cpp
    condition_variable.cpp
    thread_id.hpp
    thread.cpp
    this_process.cpp
    this_thread.cpp
    system_info.cpp
    locale.cpp
)

# Use 64-bit file offsets (off_t), including on 32-bit systems, so files over
# 2 GB work with lseek, ftruncate, fstat and friends. No effect on 64-bit.
#
# Must be set before any system header is included, so it is defined here
# rather than in a source file. unix.hpp has a static_assert that checks it.
#
# Old 32-bit Android versions only partly support this: check those builds
# if Android becomes a target.
target_compile_definitions(Vertex PRIVATE _FILE_OFFSET_BITS=64)
