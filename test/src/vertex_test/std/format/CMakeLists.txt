#--------------------------------------------------------------------
# vertex_test/std/format
#--------------------------------------------------------------------

vx_add_test(test_std_format "std/format" test_base.hpp format.cpp)
vx_add_test(test_std_scan "std/format" test_base.hpp scan.cpp)

# Profiles
vx_add_test(test_std_profile_format "std/format" profile_format.cpp)
vx_add_test(test_std_profile_scan "std/format" profile_scan.cpp)
