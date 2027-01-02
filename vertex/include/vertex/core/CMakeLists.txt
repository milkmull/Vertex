#--------------------------------------------------------------------
# vertex/core
#--------------------------------------------------------------------

target_sources(Vertex PRIVATE
    algorithm.hpp
    initializer_list.hpp
    iterator.hpp
    memory.hpp
    utf.hpp
)

add_subdirectory(algorithm)
add_subdirectory(format)
add_subdirectory(functional)
add_subdirectory(memory)
add_subdirectory(string)
add_subdirectory(time)
add_subdirectory(traits)
add_subdirectory(string_convert)
add_subdirectory(random)
add_subdirectory(container)
