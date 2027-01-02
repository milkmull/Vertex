#--------------------------------------------------------------------
# vertex_test/os
#--------------------------------------------------------------------

# One test for each header of os

vx_add_test(test_os_condition_variable "os" condition_variable.cpp)
vx_add_test(test_os_entropy "os" entropy.cpp)
vx_add_test(test_os_environment "os" environment.cpp)
vx_add_test(test_os_error "os" error.cpp)
vx_add_test(test_os_filesystem "os" filesystem.cpp)
vx_add_test(test_os_heap "os" heap.cpp)
vx_add_test(test_os_io "os" io.cpp)
vx_add_test(test_os_locale "os" locale.cpp)
vx_add_test(test_os_mutex "os" mutex.cpp)
vx_add_test(test_os_stream "os" stream.cpp) # and handle, pipe
vx_add_test(test_os_system_info "os" system_info.cpp)
vx_add_test(test_os_thread "os" thread.cpp) # and this_thread
vx_add_test(test_os_time "os" time.cpp)

# Paths. Both sets of rules are tested on every platform.
vx_add_test(test_os_path_posix "os" path.cpp)
target_compile_definitions(test_os_path_posix PRIVATE VX_DETAIL_TESTING_PATH)

vx_add_test(test_os_path_windows "os" path.cpp)
target_compile_definitions(test_os_path_windows PRIVATE VX_DETAIL_TESTING_PATH VX_DETAIL_TESTING_WINDOWS_PATH)

# Processes. The tests run os_child_process to see what a child gets.
vx_add_test(os_child_process "os" child_process.cpp)

foreach(NAME IN ITEMS process this_process)
    vx_add_test(test_os_${NAME} "os" process_tools.hpp ${NAME}.cpp)
    target_compile_definitions(test_os_${NAME} PRIVATE "VX_TEST_CHILD=\"$<TARGET_FILE:os_child_process>\"")
    add_dependencies(test_os_${NAME} os_child_process)
endforeach()

# Shared libraries. Also used by the tests of std.
add_library(os_shared_library SHARED shared_library_lib.cpp)
set_target_properties(os_shared_library PROPERTIES FOLDER "Tests/os")
vx_enable_warnings(os_shared_library)
vx_hide_symbols(os_shared_library)

vx_add_test(test_os_shared_library "os" shared_library.cpp)
target_compile_definitions(test_os_shared_library PRIVATE "VX_TEST_LIBRARY=\"$<TARGET_FILE:os_shared_library>\"")
add_dependencies(test_os_shared_library os_shared_library)
