#--------------------------------------------------------------------
# vertex_test/core
#--------------------------------------------------------------------

# Type support
#vx_add_test(test_core_invoke "core" invoke.cpp)
#vx_add_test(test_core_reference "core" reference.cpp)

# Core utilities
#vx_add_test(test_core_algorithm "core" algorithm.cpp)
#vx_add_test(test_core_algorithm_mem_paths "core" algorithm_mem_paths.cpp)
#vx_add_test(test_core_algorithm_mixed_types "core" algorithm_mixed_types.cpp)
#vx_add_test(test_core_functional "core" functional.cpp)
#vx_add_test(test_core_iterator "core" iterator.cpp)

# Numerics
#vx_add_test(test_core_hash "core" hash.cpp)

# Unicode
#vx_add_test(test_core_utf "core" utf.cpp)

# Memory & object lifetime
#vx_add_test(test_core_memory "core" memory.cpp)
#vx_add_test(test_core_object_lifetime "core" object_lifetime.cpp)
#vx_add_test(test_core_default_allocator "core" default_allocator.cpp)
#vx_add_test(test_core_to_address "core" to_address.cpp)
#vx_add_test(test_core_aligned_allocator "core" aligned_allocator.cpp)
#vx_add_test(test_core_allocator_traits "core" allocator_traits.cpp)
vx_add_test(test_core_allocation_failure "core" allocation_failure.cpp)

# Time
#vx_add_test(test_core_duration "core" duration.cpp)
#vx_add_test(test_core_time_point "core" time_point.cpp)
#vx_add_test(test_core_datetime "core" datetime.cpp)

# Profiles
#vx_add_test(test_core_profile_algorithm "core" profile_algorithm.cpp)
#vx_add_test(test_core_profile_datetime "core" profile_datetime.cpp)
#vx_add_test(test_core_profile_utf "core" profile_utf.cpp)
#vx_add_test(test_core_profile_vector "core" profile_vector.cpp)
#vx_add_test(test_core_profile_string "core" profile_string.cpp)
#vx_add_test(test_core_profile_bitset "core" profile_bitset.cpp)
#vx_add_test(test_core_profile_list "core" profile_list.cpp)
vx_add_test(test_core_profile_hash "core" profile_hash.cpp)
#vx_add_test(test_core_profile_random "core" profile_random.cpp)

# Containers
#vx_add_test(test_core_vector "core" vector.cpp)
#vx_add_test(test_core_static_vector "core" static_vector.cpp)
##vx_add_test(test_core_array "core" array.cpp)
#vx_add_test(test_core_bitset "core" bitset.cpp)
#vx_add_test(test_core_list "core" list.cpp)
#vx_add_test(test_core_forward_list "core" forward_list.cpp)
vx_add_test(test_core_hash_table "core" hash_table.cpp)
vx_add_test(test_core_hash_types "core" hash_types.cpp)
vx_add_test(test_core_hash_set "core" hash_set.cpp)
vx_add_test(test_core_hash_map "core" hash_map.cpp)
##vx_add_test(test_core_span "core" span.cpp)
#
## Random
#vx_add_test(test_core_random "core" random.cpp)
#vx_add_test(test_core_random_reproducibility "core" random_reproducibility.cpp)
#
## String & character
#add_subdirectory(string)

# String conversion
add_subdirectory(string_convert)

# Format & scan
add_subdirectory(format)
