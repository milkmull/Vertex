#--------------------------------------------------------------------
# vertex_impl/os/windows
#--------------------------------------------------------------------

target_sources(Vertex PRIVATE
    windows.hpp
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
    time_helpers.hpp
    time.cpp
    filesystem.cpp
    mutex.cpp
    condition_variable.cpp
    thread.cpp
    this_process.cpp
    this_thread.cpp
    system_info.cpp
    locale.cpp
)
