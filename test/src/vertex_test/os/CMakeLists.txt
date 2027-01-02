#--------------------------------------------------------------------
# vertex_test/os
#--------------------------------------------------------------------

vx_add_test(test_os_heap "os" heap.cpp)
vx_add_test(test_os_native_filesystem "os" native_filesystem.cpp)

add_library(os_shared_library SHARED shared_library_lib.cpp)
set_target_properties(os_shared_library PROPERTIES FOLDER "Tests/os")
vx_enable_warnings(os_shared_library)
vx_hide_symbols(os_shared_library)

vx_add_test(test_os_smoke "os" smoke.cpp)
target_compile_definitions(test_os_smoke PRIVATE "VX_TEST_LIBRARY=\"$<TARGET_FILE:os_shared_library>\"")
add_dependencies(test_os_smoke os_shared_library)

# The tests below were written for the old class based API and need porting

#vx_add_test(test_os_io "os" io.cpp)
#vx_add_test(test_os_system_info "os" system_info.cpp)
#vx_add_test(test_os_locale "os" locale.cpp)

#vx_add_test(test_os_path "os"
#    path.hpp
#    path.cpp
#)

#vx_add_test(test_os_file "os" file.cpp)
#vx_add_test(test_os_filesystem "os" filesystem.cpp)
#vx_add_test(test_os_time "os" time.cpp)

#vx_add_test(os_child_process "os" child_process.cpp)
#vx_add_test(test_os_process "os" process.cpp)
#add_dependencies(test_os_process os_child_process)
#vx_add_test(test_os_thread "os" thread.cpp)
#vx_add_test(test_os_mutex "os" mutex.cpp)

#vx_add_test(test_os_random "os" random.cpp)

# Shared library

#vx_add_test(test_os_shared_library "os" shared_library.cpp)
#add_dependencies(test_os_shared_library os_shared_library)
