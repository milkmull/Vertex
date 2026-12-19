
#--------------------------------------------------------------------
# core Tests
#--------------------------------------------------------------------

# Type support
vx_add_test(test_core_addressof "core" "${CMAKE_CURRENT_SOURCE_DIR}/addressof.cpp")
vx_add_test(test_core_invoke "core" "${CMAKE_CURRENT_SOURCE_DIR}/invoke.cpp")
vx_add_test(test_core_reference "core" "${CMAKE_CURRENT_SOURCE_DIR}/reference.cpp")
vx_add_test(test_core_type_traits "core" "${CMAKE_CURRENT_SOURCE_DIR}/type_traits.cpp")

# Core utilities
vx_add_test(test_core_utility "core" "${CMAKE_CURRENT_SOURCE_DIR}/utility.cpp")
vx_add_test(test_core_algorithm "core" "${CMAKE_CURRENT_SOURCE_DIR}/algorithm.cpp")
vx_add_test(test_core_functional "core" "${CMAKE_CURRENT_SOURCE_DIR}/functional.cpp")
vx_add_test(test_core_iterator "core" "${CMAKE_CURRENT_SOURCE_DIR}/iterator.cpp")

# Enums & flags
vx_add_test(test_core_flags "core" "${CMAKE_CURRENT_SOURCE_DIR}/flags.cpp")
vx_add_test(test_core_scoped_enum "core" "${CMAKE_CURRENT_SOURCE_DIR}/scoped_enum.cpp")

# String & character
vx_add_test(test_core_string "core" "${CMAKE_CURRENT_SOURCE_DIR}/string.cpp")
vx_add_test(test_ccore_haracter "core" "${CMAKE_CURRENT_SOURCE_DIR}/character.cpp")

# Memory & object lifetime
vx_add_test(test_core_memory "core" "${CMAKE_CURRENT_SOURCE_DIR}/memory.cpp")
vx_add_test(test_core_object_lifetime "core" "${CMAKE_CURRENT_SOURCE_DIR}/object_lifetime.cpp")
vx_add_test(test_core_launder "core" "${CMAKE_CURRENT_SOURCE_DIR}/launder.cpp")
vx_add_test(test_core_aligned_storage "core" "${CMAKE_CURRENT_SOURCE_DIR}/aligned_storage.cpp")
vx_add_test(test_core_variant_storage "core" "${CMAKE_CURRENT_SOURCE_DIR}/variant_storage.cpp")

# Error handling
vx_add_test(test_core_error_code "core" "${CMAKE_CURRENT_SOURCE_DIR}/error_code.cpp")
vx_add_test(test_core_expected "core" "${CMAKE_CURRENT_SOURCE_DIR}/expected.cpp")


vx_add_test(test_core_bit "core" "${CMAKE_CURRENT_SOURCE_DIR}/bit.cpp")
#vx_add_test(test_core_bit_exp "core" "${CMAKE_CURRENT_SOURCE_DIR}/bit_exp.cpp")

