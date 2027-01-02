#--------------------------------------------------------------------
# vertex_test/std/string_convert
#--------------------------------------------------------------------

vx_add_test(test_std_string_convert "std/string_convert"
    test_base.hpp
    integer_to_string_test_data.hpp

    float_fixed_to_string_test_cases.hpp
    float_scientific_to_string_test_cases.hpp
    float_hex_to_string_test_cases.hpp
    float_to_string_test_cases.hpp
    float_from_string_test_cases.hpp

    double_fixed_to_string_test_cases_1.hpp
    double_fixed_to_string_test_cases_2.hpp
    double_fixed_to_string_test_cases_3.hpp
    double_fixed_to_string_test_cases_4.hpp
    double_scientific_to_string_test_cases_1.hpp
    double_scientific_to_string_test_cases_2.hpp
    double_scientific_to_string_test_cases_3.hpp
    double_scientific_to_string_test_cases_4.hpp
    double_hex_to_string_test_cases.hpp
    double_to_string_test_cases.hpp
    double_from_string_test_cases.hpp

    string_convert.cpp
)

vx_add_test(test_std_profile_string_convert "std/string_convert" profile_string_convert.cpp)
