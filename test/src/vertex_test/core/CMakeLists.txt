
#--------------------------------------------------------------------
# core Tests
#--------------------------------------------------------------------

# Type support
#vx_add_test(test_core_addressof "core" "${CMAKE_CURRENT_SOURCE_DIR}/addressof.cpp")
#vx_add_test(test_core_invoke "core" "${CMAKE_CURRENT_SOURCE_DIR}/invoke.cpp")
#vx_add_test(test_core_reference "core" "${CMAKE_CURRENT_SOURCE_DIR}/reference.cpp")
#vx_add_test(test_core_type_traits "core" "${CMAKE_CURRENT_SOURCE_DIR}/type_traits.cpp")
#
## Core utilities
#vx_add_test(test_core_utility "core" "${CMAKE_CURRENT_SOURCE_DIR}/utility.cpp")
#vx_add_test(test_core_algorithm "core" "${CMAKE_CURRENT_SOURCE_DIR}/algorithm.cpp")
#vx_add_test(test_core_functional "core" "${CMAKE_CURRENT_SOURCE_DIR}/functional.cpp")
#vx_add_test(test_core_iterator "core" "${CMAKE_CURRENT_SOURCE_DIR}/iterator.cpp")
#
## Enums & flags
#vx_add_test(test_core_flags "core" "${CMAKE_CURRENT_SOURCE_DIR}/flags.cpp")
#vx_add_test(test_core_scoped_enum "core" "${CMAKE_CURRENT_SOURCE_DIR}/scoped_enum.cpp")
#
## Numerics
#vx_add_test(test_core_bit "core" "${CMAKE_CURRENT_SOURCE_DIR}/bit.cpp")
##vx_add_test(test_core_bit_exp "core" "${CMAKE_CURRENT_SOURCE_DIR}/bit_exp.cpp")
#vx_add_test(test_core_float "core" "${CMAKE_CURRENT_SOURCE_DIR}/float.cpp")
#vx_add_test(test_core_math "core" "${CMAKE_CURRENT_SOURCE_DIR}/math.cpp")
#vx_add_test(test_core_hash "core" "${CMAKE_CURRENT_SOURCE_DIR}/hash.cpp")
#
## String & character
#vx_add_test(test_core_string "core" "${CMAKE_CURRENT_SOURCE_DIR}/string.cpp")
#vx_add_test(test_core_character "core" "${CMAKE_CURRENT_SOURCE_DIR}/character.cpp")
#vx_add_test(test_core_utf "core" "${CMAKE_CURRENT_SOURCE_DIR}/utf.cpp")
#
## Memory & object lifetime
#vx_add_test(test_core_memory "core" "${CMAKE_CURRENT_SOURCE_DIR}/memory.cpp")
#vx_add_test(test_core_object_lifetime "core" "${CMAKE_CURRENT_SOURCE_DIR}/object_lifetime.cpp")
#vx_add_test(test_core_launder "core" "${CMAKE_CURRENT_SOURCE_DIR}/launder.cpp")
#vx_add_test(test_core_aligned_storage "core" "${CMAKE_CURRENT_SOURCE_DIR}/aligned_storage.cpp")
#vx_add_test(test_core_variant_storage "core" "${CMAKE_CURRENT_SOURCE_DIR}/variant_storage.cpp")
#vx_add_test(test_core_byte "core" "${CMAKE_CURRENT_SOURCE_DIR}/byte.cpp")
#vx_add_test(test_core_default_allocator "core" "${CMAKE_CURRENT_SOURCE_DIR}/default_allocator.cpp")
#vx_add_test(test_core_to_address "core" "${CMAKE_CURRENT_SOURCE_DIR}/to_address.cpp")
#vx_add_test(test_core_aligned_allocator "core" "${CMAKE_CURRENT_SOURCE_DIR}/aligned_allocator.cpp")
#vx_add_test(test_core_allocator_traits "core" "${CMAKE_CURRENT_SOURCE_DIR}/allocator_traits.cpp")
#
## Error handling
#vx_add_test(test_core_error_code "core" "${CMAKE_CURRENT_SOURCE_DIR}/error_code.cpp")
#vx_add_test(test_core_expected "core" "${CMAKE_CURRENT_SOURCE_DIR}/expected.cpp")
#
## Time
#vx_add_test(test_core_duration "core" "${CMAKE_CURRENT_SOURCE_DIR}/duration.cpp")
#vx_add_test(test_core_time_point "core" "${CMAKE_CURRENT_SOURCE_DIR}/time_point.cpp")

# String conversion
file(GLOB VX_TEST_STRING_CONVERT_FILES
    "${CMAKE_CURRENT_SOURCE_DIR}/string_convert/test_base.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/string_convert/integer_to_string_test_data.hpp"

    "${CMAKE_CURRENT_SOURCE_DIR}/string_convert/float_fixed_to_string_test_cases.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/string_convert/float_scientific_to_string_test_cases.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/string_convert/float_hex_to_string_test_cases.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/string_convert/float_to_string_test_cases.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/string_convert/float_from_string_test_cases.hpp"

    "${CMAKE_CURRENT_SOURCE_DIR}/string_convert/double_fixed_to_string_test_cases_1.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/string_convert/double_fixed_to_string_test_cases_2.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/string_convert/double_fixed_to_string_test_cases_3.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/string_convert/double_fixed_to_string_test_cases_4.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/string_convert/double_scientific_to_string_test_cases_1.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/string_convert/double_scientific_to_string_test_cases_2.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/string_convert/double_scientific_to_string_test_cases_3.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/string_convert/double_scientific_to_string_test_cases_4.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/string_convert/double_hex_to_string_test_cases.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/string_convert/double_to_string_test_cases.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/string_convert/double_from_string_test_cases.hpp"

    "${CMAKE_CURRENT_SOURCE_DIR}/string_convert/string_convert.cpp"
)
vx_add_test(test_core_string_convert "core" "${VX_TEST_STRING_CONVERT_FILES}")

vx_add_test(test_core_profile_string_convert "core" "${CMAKE_CURRENT_SOURCE_DIR}/string_convert/profile_string_convert.cpp")
