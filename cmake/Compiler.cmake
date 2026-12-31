#--------------------------------------------------------------------
# Compiler
#
# Compiler settings shared by every Vertex target.
#--------------------------------------------------------------------

# Hides every symbol that is not explicitly exported with VX_API. This keeps the
# export table of a shared library small. No effect on static libraries.
function(vx_hide_symbols TARGET)

    set_target_properties(${TARGET} PROPERTIES
        CXX_VISIBILITY_PRESET hidden
        VISIBILITY_INLINES_HIDDEN YES
    )

endfunction()

# Stops math functions from setting errno, so calls like sqrt can compile to a
# single instruction. Results don't change. MSVC has no equivalent.
#
# PRIVATE: code outside of this project may rely on errno. Vertex math is header
# only, so projects that want the benefit should set the flag themselves.
function(vx_disable_math_errno TARGET)

    if(VX_NO_MATH_ERRNO AND (VX_CMAKE_COMPILER_GCC OR VX_CMAKE_COMPILER_CLANG))
        target_compile_options(${TARGET} PRIVATE -fno-math-errno)
    endif()

endfunction()

#--------------------------------------------------------------------
# AddressSanitizer
#--------------------------------------------------------------------

if(VX_ENABLE_ASAN AND VX_CMAKE_COMPILER_MSVC)

    # MSVC can't combine /RTC, which CMake adds to debug builds, with ASan
    string(REGEX REPLACE "/RTC[1csu]+" "" CMAKE_C_FLAGS_DEBUG "${CMAKE_C_FLAGS_DEBUG}")
    string(REGEX REPLACE "/RTC[1csu]+" "" CMAKE_CXX_FLAGS_DEBUG "${CMAKE_CXX_FLAGS_DEBUG}")

endif()

# Most of Vertex is header only, so the code that uses it must be instrumented
# too. The flags are PUBLIC to reach everything that links the target in this
# build, and BUILD_INTERFACE to keep them out of the installed package.
function(vx_enable_asan TARGET)

    if(NOT VX_ENABLE_ASAN)
        return()
    endif()

    if(VX_CMAKE_COMPILER_MSVC)

        target_compile_options(${TARGET} PUBLIC "$<BUILD_INTERFACE:/fsanitize=address>")
        target_link_options(${TARGET} PUBLIC "$<BUILD_INTERFACE:/INCREMENTAL:NO>")

    elseif(VX_CMAKE_COMPILER_GCC OR VX_CMAKE_COMPILER_CLANG)

        target_compile_options(${TARGET} PUBLIC "$<BUILD_INTERFACE:-fsanitize=address;-fno-omit-frame-pointer>")
        target_link_options(${TARGET} PUBLIC "$<BUILD_INTERFACE:-fsanitize=address>")

    else()

        message(WARNING "VX_ENABLE_ASAN is not supported with this compiler.")

    endif()

endfunction()

#--------------------------------------------------------------------
# Warnings
#--------------------------------------------------------------------

# https://learn.microsoft.com/en-us/cpp/error-messages/compiler-warnings/compiler-warnings-c4000-c5999
# https://gcc.gnu.org/onlinedocs/gcc/Warning-Options.html
function(vx_enable_warnings TARGET)

    if(VX_CMAKE_COMPILER_MSVC)

        target_compile_options(${TARGET} PRIVATE
            $<$<BOOL:${VX_WARNINGS_AS_ERRORS}>:/WX>
            /W4                         # High warning level
            /w14242                     # Conversion, possible loss of data
            /w14254                     # Conversion between bit fields, possible loss of data
            /w14263                     # Member function does not override any base class virtual function
            /w14265                     # Class has virtual functions, but its destructor is not virtual
            /w14287                     # Unsigned value compared with a negative constant
            /we4289                     # Loop variable used outside of the loop (always an error)
            /w14296                     # Expression is always true or always false
            /w14311                     # Pointer truncated to a smaller type
            /w14545                     # Expression before comma is a function missing its argument list
            /w14546                     # Function call before comma is missing its argument list
            /w14547                     # Operator before comma has no effect
            /w14549                     # Operator before comma has no effect, a different one was likely meant
            /w14555                     # Expression has no effect
            /w14619                     # Unknown warning number in a warning pragma
            /w14640                     # Construction of a local static object is not thread safe
            /w14826                     # Conversion is sign extended, which may be unexpected
            /w14905                     # Wide string literal cast to LPSTR
            /w14906                     # String literal cast to LPWSTR
            /w14928                     # Illegal copy initialization, more than one user defined conversion
            /wd4100                     # Disabled: unreferenced formal parameter
            /permissive-                # Strict standard conformance
        )

    endif()

    if(VX_CMAKE_COMPILER_GCC OR VX_CMAKE_COMPILER_CLANG)

        target_compile_options(${TARGET} PRIVATE
            $<$<BOOL:${VX_WARNINGS_AS_ERRORS}>:-Werror>
            -Wall                       # Enable commonly-used warning flags
            -Wextra                     # Enable additional warning flags not covered by -Wall
            -Wshadow                    # Warn when a variable declaration shadows one in an outer scope
            -Wnon-virtual-dtor          # Warn when a class with virtual functions does not have a virtual destructor
            -Wcast-align                # Warn on potential data loss when casting between types of different alignment
            -Wunused                    # Warn on unused variables, parameters, or functions
            -Woverloaded-virtual        # Warn when a function overload hides a virtual function from a base class
            -Wconversion                # Warn when a conversion could result in data loss
            -Wsign-conversion           # Warn on implicit conversions that change the sign of an integer
            -Wdouble-promotion          # Warn when a float is implicitly promoted to a double
            -Wformat=2                  # Enable stricter format string checking
            -Wimplicit-fallthrough      # Warn on missing break statements in switch cases
            -Wsuggest-override          # Suggest adding 'override' specifier to overridden virtual functions
            -Wnull-dereference          # Warn when a null pointer dereference is detected
            #-Wold-style-cast            # Warn when using C-style casts instead of C++ casts
            -Wpedantic                  # Enforce strict compliance with the language standard, emitting all the warnings demanded by the standard
        )

    endif()

    if(VX_CMAKE_COMPILER_GCC)

        target_compile_options(${TARGET} PRIVATE
            -Wmisleading-indentation    # Warn if indentation implies blocks where blocks do not exist
            -Wduplicated-cond           # Warn if if / else chain has duplicated conditions
            -Wlogical-op                # Warn about logical operations being used where bitwise were probably wanted
            -Wno-trigraphs              # Disable warnings for trigraphs
        )

    endif()

    # Don't warn about standard C and POSIX functions
    if(MSVC)
        target_compile_definitions(${TARGET} PRIVATE
            _CRT_SECURE_NO_DEPRECATE
            _CRT_NONSTDC_NO_DEPRECATE
            _CRT_SECURE_NO_WARNINGS
        )
    endif()

endfunction()
