#--------------------------------------------------------------------
# vertex_test/core/format
#--------------------------------------------------------------------

vx_add_test(test_core_format "core/format" test_base.hpp format.cpp)
vx_add_test(test_core_scan "core/format" test_base.hpp scan.cpp)

# Profiles
vx_add_test(test_core_profile_format "core/format" profile_format.cpp)
vx_add_test(test_core_profile_scan "core/format" profile_scan.cpp)
