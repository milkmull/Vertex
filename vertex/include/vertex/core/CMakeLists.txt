#--------------------------------------------------------------------
# vertex/core
#--------------------------------------------------------------------

target_sources(Vertex PRIVATE
    algorithm.hpp
    bit.hpp
    byte.hpp
    flags.hpp
    float.hpp
    initializer_list.hpp
    iterator.hpp
    limits.hpp
    math.hpp
    memory.hpp
    requires.hpp
    scoped_enum.hpp
    type_traits.hpp
    types.hpp
    utf.hpp
    utility.hpp
    hex.hpp
)

add_subdirectory(algorithm)
add_subdirectory(bit)
add_subdirectory(error)
add_subdirectory(float)
add_subdirectory(format)
add_subdirectory(functional)
add_subdirectory(math)
add_subdirectory(memory)
add_subdirectory(string)
add_subdirectory(time)
add_subdirectory(traits)
add_subdirectory(string_convert)
add_subdirectory(random)
add_subdirectory(container)
