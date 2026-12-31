#--------------------------------------------------------------------
# vertex_impl/_platform
#--------------------------------------------------------------------

if(VX_CMAKE_OS_WINDOWS)

    target_sources(Vertex PRIVATE
        windows_tools.hpp
        windows_tools.cpp
    )

elseif(VX_CMAKE_OS_UNIX)

    target_sources(Vertex PRIVATE
        unix.hpp
        unix_tools.hpp
        unix_tools.cpp
        pthreads.hpp
    )

endif()
