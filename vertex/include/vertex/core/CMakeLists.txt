# Source files for vertex/include/vertex/core
file(GLOB_RECURSE VX_CORE_HEADER_FILES CONFIGURE_DEPENDS

    # Type support
    "${CMAKE_CURRENT_SOURCE_DIR}/byte.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/types.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/min_max.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/to_address.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/addressof.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/offsetof.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/invoke.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/reference.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/requires.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/type_traits.hpp"

    # Core utilities
    "${CMAKE_CURRENT_SOURCE_DIR}/algorithm.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/functional.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/initializer_list.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/iterator.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/utility.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/hash.hpp"

    # Enums & flags
    "${CMAKE_CURRENT_SOURCE_DIR}/flags.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/scoped_enum.hpp"

    # Numerics
    "${CMAKE_CURRENT_SOURCE_DIR}/bit.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/math.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/float.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/limits.hpp"

    # String & character
    "${CMAKE_CURRENT_SOURCE_DIR}/string.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/character.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/utf.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/transcode.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/string_cast.hpp"

    # Memory & object lifetime
    "${CMAKE_CURRENT_SOURCE_DIR}/aligned_storage.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/allocator_traits.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/default_allocator.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/aligned_allocator.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/launder.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/memory.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/object_lifetime.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/variant_storage.hpp"

    # Error handling
    "${CMAKE_CURRENT_SOURCE_DIR}/assert.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/error_code.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/expected.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/fail_fast.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/verify.hpp"
)

target_sources(Vertex PRIVATE ${VX_CORE_HEADER_FILES})

# Type support
add_subdirectory("${CMAKE_CURRENT_SOURCE_DIR}/traits")

# Core utilities
add_subdirectory("${CMAKE_CURRENT_SOURCE_DIR}/_utility")
add_subdirectory("${CMAKE_CURRENT_SOURCE_DIR}/time")

# Algorithms
add_subdirectory("${CMAKE_CURRENT_SOURCE_DIR}/algorithm")

# Numerics
add_subdirectory("${CMAKE_CURRENT_SOURCE_DIR}/_bit")
add_subdirectory("${CMAKE_CURRENT_SOURCE_DIR}/math")
add_subdirectory("${CMAKE_CURRENT_SOURCE_DIR}/float")

# C library wrappers
add_subdirectory("${CMAKE_CURRENT_SOURCE_DIR}/_str")

# Memory & object lifetime
add_subdirectory("${CMAKE_CURRENT_SOURCE_DIR}/_mem")

# Error handling
add_subdirectory("${CMAKE_CURRENT_SOURCE_DIR}/_fail_fast")
