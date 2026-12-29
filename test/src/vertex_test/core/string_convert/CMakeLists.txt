
#--------------------------------------------------------------------
# string convert Tests
#--------------------------------------------------------------------

# String conversion
file(GLOB VX_TEST_STRING_CONVERT_FILES
    "${CMAKE_CURRENT_SOURCE_DIR}/test_base.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/integer_to_string_test_data.hpp"

    "${CMAKE_CURRENT_SOURCE_DIR}/float_fixed_to_string_test_cases.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/float_scientific_to_string_test_cases.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/float_hex_to_string_test_cases.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/float_to_string_test_cases.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/float_from_string_test_cases.hpp"

    "${CMAKE_CURRENT_SOURCE_DIR}/double_fixed_to_string_test_cases_1.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/double_fixed_to_string_test_cases_2.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/double_fixed_to_string_test_cases_3.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/double_fixed_to_string_test_cases_4.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/double_scientific_to_string_test_cases_1.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/double_scientific_to_string_test_cases_2.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/double_scientific_to_string_test_cases_3.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/double_scientific_to_string_test_cases_4.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/double_hex_to_string_test_cases.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/double_to_string_test_cases.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/double_from_string_test_cases.hpp"

    "${CMAKE_CURRENT_SOURCE_DIR}/string_convert.cpp"
)

vx_add_test(test_core_string_convert "core/string_convert" "${VX_TEST_STRING_CONVERT_FILES}")
vx_add_test(test_core_profile_string_convert "core/string_convert" "${CMAKE_CURRENT_SOURCE_DIR}/profile_string_convert.cpp")
