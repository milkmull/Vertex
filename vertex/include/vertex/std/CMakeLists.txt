#--------------------------------------------------------------------
# vertex/std
#--------------------------------------------------------------------

target_sources(Vertex PRIVATE
    algorithm.hpp
    file.hpp
    filesystem.hpp
    handle.hpp
    initializer_list.hpp
    iterator.hpp
    shared_library.hpp
    utf.hpp
)

add_subdirectory(algorithm)
add_subdirectory(atomic)
add_subdirectory(bit)
add_subdirectory(filesystem)
add_subdirectory(format)
add_subdirectory(functional)
add_subdirectory(memory)
add_subdirectory(path)
add_subdirectory(string)
add_subdirectory(time)
add_subdirectory(traits)
add_subdirectory(string_convert)
add_subdirectory(random)
add_subdirectory(container)
