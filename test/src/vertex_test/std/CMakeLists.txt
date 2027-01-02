#--------------------------------------------------------------------
# vertex_test/std
#--------------------------------------------------------------------

# Type support
#vx_add_test(test_std_invoke "std" invoke.cpp)
#vx_add_test(test_std_reference "std" reference.cpp)

# Utilities
#vx_add_test(test_std_algorithm "std" algorithm.cpp)
#vx_add_test(test_std_algorithm_mem_paths "std" algorithm_mem_paths.cpp)
#vx_add_test(test_std_algorithm_mixed_types "std" algorithm_mixed_types.cpp)
#vx_add_test(test_std_functional "std" functional.cpp)
#vx_add_test(test_std_iterator "std" iterator.cpp)

# Unicode
#vx_add_test(test_std_utf "std" utf.cpp)

# Memory & object lifetime
#vx_add_test(test_std_object_lifetime "std" object_lifetime.cpp)
#vx_add_test(test_std_default_allocator "std" default_allocator.cpp)
#vx_add_test(test_std_to_address "std" to_address.cpp)
#vx_add_test(test_std_aligned_allocator "std" aligned_allocator.cpp)
#vx_add_test(test_std_allocator_traits "std" allocator_traits.cpp)
vx_add_test(test_std_allocation_failure "std" allocation_failure.cpp)

# Profiles
#vx_add_test(test_std_profile_algorithm "std" profile_algorithm.cpp)
#vx_add_test(test_std_profile_utf "std" profile_utf.cpp)
#vx_add_test(test_std_profile_vector "std" profile_vector.cpp)
#vx_add_test(test_std_profile_string "std" profile_string.cpp)
#vx_add_test(test_std_profile_bitset "std" profile_bitset.cpp)
#vx_add_test(test_std_profile_list "std" profile_list.cpp)
vx_add_test(test_std_profile_hash "std" profile_hash.cpp)
#vx_add_test(test_std_profile_random "std" profile_random.cpp)
vx_add_test(test_std_profile_time "std" profile_time.cpp)

# Arguments for the system
vx_add_test(test_std_string_arg "std/string" string/string_arg.cpp)

# Paths. Both sets of rules are tested on every platform.
vx_add_test(test_std_path_posix "std" path.cpp)
target_compile_definitions(test_std_path_posix PRIVATE VX_DETAIL_TESTING_PATH)
vx_add_test(test_std_path_windows "std" path.cpp)
target_compile_definitions(test_std_path_windows PRIVATE VX_DETAIL_TESTING_PATH VX_DETAIL_TESTING_WINDOWS_PATH)

# Filesystem
vx_add_test(test_std_filesystem "std" filesystem.cpp)

# Owners of system resources
vx_add_test(test_std_handle "std" handle.cpp)
vx_add_test(test_std_file "std" file.cpp)
vx_add_test(test_std_shared_library "std" shared_library.cpp)
target_compile_definitions(test_std_shared_library PRIVATE "VX_TEST_LIBRARY=\"$<TARGET_FILE:os_shared_library>\"")
add_dependencies(test_std_shared_library os_shared_library)

# Time
vx_add_test(test_std_time "std" time.cpp)

# Atomic
vx_add_test(test_std_atomic "std/atomic" atomic/atomic.cpp)

# Containers
#vx_add_test(test_std_vector "std" vector.cpp)
#vx_add_test(test_std_static_vector "std" static_vector.cpp)
vx_add_test(test_std_static_map "std" static_map.cpp)
##vx_add_test(test_std_array "std" array.cpp)
#vx_add_test(test_std_bitset "std" bitset.cpp)
#vx_add_test(test_std_list "std" list.cpp)
#vx_add_test(test_std_forward_list "std" forward_list.cpp)
vx_add_test(test_std_hash_table "std" hash_table.cpp)
vx_add_test(test_std_hash_types "std" hash_types.cpp)
vx_add_test(test_std_hash_set "std" hash_set.cpp)
vx_add_test(test_std_hash_map "std" hash_map.cpp)
##vx_add_test(test_std_span "std" span.cpp)
#
## Random
#vx_add_test(test_std_random "std" random.cpp)
#vx_add_test(test_std_random_reproducibility "std" random_reproducibility.cpp)
#
## String & character
#add_subdirectory(string)

# String conversion
add_subdirectory(string_convert)

# Format & scan
add_subdirectory(format)
