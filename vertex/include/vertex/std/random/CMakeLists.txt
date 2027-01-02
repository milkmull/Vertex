#--------------------------------------------------------------------
# vertex/std/random
#--------------------------------------------------------------------

target_sources(Vertex PRIVATE
    bernoulli_distribution.hpp
    discrete_distribution.hpp
    generate_canonical.hpp
    normal_distribution.hpp
    pcg.hpp
    rng.hpp
    sample.hpp
    seed.hpp
    shuffle.hpp
    uniform_int_distribution.hpp
    uniform_real_distribution.hpp
    xoshiro.hpp
)
