#--------------------------------------------------------------------
# vertex_test/std/string
#--------------------------------------------------------------------

#vx_add_test(test_std_string "std/string" string.cpp)
#vx_add_test(test_std_static_string "std/string" static_string.cpp)
#vx_add_test(test_std_char_ranges "std/string" char_ranges.cpp)
#vx_add_test(test_std_string_view "std/string" view.cpp)
vx_add_test(test_std_string_algorithms "std/string" algorithms.cpp)
vx_add_test(test_std_string_search "std/string" search.cpp)
vx_add_test(test_std_string_cast "std/string" cast.cpp)

# Profiles
vx_add_test(test_std_profile_search "std/string" profile_search.cpp)
vx_add_test(test_std_profile_transcode "std/string" profile_transcode.cpp)
