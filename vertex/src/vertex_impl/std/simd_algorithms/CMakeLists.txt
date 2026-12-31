#--------------------------------------------------------------------
# vertex_impl/std/simd_algorithms
#--------------------------------------------------------------------

target_sources(Vertex PRIVATE
    simd_common.hpp
    simd_bitset_string.hpp
    simd_count.hpp
    simd_find.hpp
    simd_find_meow_of.hpp
    simd_find_seq.hpp
    simd_mismatch.hpp
    simd_remove.hpp
    simd_replace.hpp
    simd_reverse.hpp
    simd_rotate.hpp
    simd_sort.hpp
    simd_algorithms.cpp
)
