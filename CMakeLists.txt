#--------------------------------------------------------------------
# Vertex
#--------------------------------------------------------------------

cmake_minimum_required(VERSION 3.15)

include(cmake/Version.cmake)

# C is only needed for the feature checks
project(Vertex VERSION ${VX_PROJECT_VERSION} LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Group targets into folders in IDEs
set_property(GLOBAL PROPERTY USE_FOLDERS ON)

#--------------------------------------------------------------------
# Modules
#--------------------------------------------------------------------

include(GNUInstallDirs)

include(cmake/Options.cmake)
include(cmake/Platform.cmake)
include(cmake/Compiler.cmake)
include(cmake/Checks.cmake)
include(cmake/Helpers.cmake)

#--------------------------------------------------------------------
# Targets
#--------------------------------------------------------------------

add_subdirectory(vertex)

if(VX_BUILD_TESTS)
    add_subdirectory(test)
endif()

if(VX_BUILD_SANDBOX)
    add_subdirectory(sandbox)
endif()

include(cmake/Uninstall.cmake)

vx_print_options()
