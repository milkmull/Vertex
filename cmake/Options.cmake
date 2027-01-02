#--------------------------------------------------------------------
# Options
#
# Every user facing option is declared here.
#--------------------------------------------------------------------

option(VX_BUILD_SHARED_LIBS  "Build Vertex as a shared library."                       OFF)
option(VX_BUILD_TESTS        "Build the test executables."                             OFF)
option(VX_BUILD_SANDBOX      "Build the sandbox application."                          OFF)

option(VX_WARNINGS_AS_ERRORS "Treat compiler warnings as errors."                      OFF)
option(VX_ENABLE_ASAN        "Build with AddressSanitizer to find memory errors."      OFF)
option(VX_NO_MATH_ERRNO      "Don't set errno in math functions (GCC and Clang only). Makes code that uses math smaller and faster." ON)
option(VX_TICKS_FROM_ZERO    "Count get_ticks from its first call. Off returns the clock of the system as it is, and keeps no state." ON)

# These do nothing until their modules are part of the build again
#option(VX_DUMMY_PLATFORM     "Build the dummy OS implementation."                      OFF)
#option(VX_MATH_SIMD_ENABLED  "Enable SIMD optimizations for the math library."         OFF)
#option(VX_IMAGE_ENABLED      "Enable image loading and writing."                       OFF)
#option(VX_APP_ENABLED        "Enable the application features."                        OFF)
#
#if(VX_APP_ENABLED)
#    option(VX_GUI_APP            "Build as a GUI application (no console window)."     OFF)
#    option(VX_APP_VIDEO_ENABLED  "Enable the video backend."                           ON)
#endif()

#--------------------------------------------------------------------
# Summary
#--------------------------------------------------------------------

function(vx_print_options)

    message(STATUS "Vertex ${VX_PROJECT_VERSION} options:")

    foreach(NAME IN ITEMS
        VX_BUILD_SHARED_LIBS
        VX_BUILD_TESTS
        VX_BUILD_SANDBOX
        VX_WARNINGS_AS_ERRORS
        VX_ENABLE_ASAN
        VX_NO_MATH_ERRNO
        VX_TICKS_FROM_ZERO
    )
        message(STATUS "  ${NAME}: ${${NAME}}")
    endforeach()

endfunction()
