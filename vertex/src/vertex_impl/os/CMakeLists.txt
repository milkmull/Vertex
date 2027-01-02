#--------------------------------------------------------------------
# vertex_impl/os
#--------------------------------------------------------------------

target_sources(Vertex PRIVATE
    failure.hpp
    filesystem.cpp
    locale_helpers.hpp
    scoped.hpp
)

#--------------------------------------------------------------------
# Platform
#--------------------------------------------------------------------

#add_subdirectory(dummy)

if(VX_CMAKE_OS_WINDOWS)

    add_subdirectory(windows)

elseif(VX_CMAKE_OS_UNIX)

    add_subdirectory(unix)

endif()
