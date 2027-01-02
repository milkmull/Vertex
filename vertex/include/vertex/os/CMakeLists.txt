#--------------------------------------------------------------------
# vertex/os
#--------------------------------------------------------------------

target_sources(Vertex PRIVATE
    condition_variable.hpp
    heap.hpp
    native_error.hpp
    error_code.hpp
    error_info.hpp
    error_format.hpp
    exit_code.hpp
    handle.hpp
    stream.hpp
    io.hpp
    pipe.hpp
    native_string.hpp
    environment.hpp
    filesystem.hpp
    locale.hpp
    mutex.hpp
    path.hpp
    process_id.hpp
    process.hpp
    entropy.hpp
    shared_library.hpp
    system_info.hpp
    thread_id.hpp
    thread.hpp
    this_process.hpp
    this_thread.hpp
    time.hpp
)
