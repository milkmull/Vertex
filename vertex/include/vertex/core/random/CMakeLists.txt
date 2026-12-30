#--------------------------------------------------------------------
# General files
#--------------------------------------------------------------------

file(GLOB VX_CORE_RANDOM_HEADER_FILES
    "${CMAKE_CURRENT_SOURCE_DIR}/algorithm.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/bernoulli_distribution.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/discrete_distribution.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/generate_canonical.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/normal_distribution.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/pcg.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/rng.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/uniform_int_distribution.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/uniform_real_distribution.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/xoshiro.hpp"
)

target_sources(Vertex PRIVATE ${VX_CORE_RANDOM_HEADER_FILES})
