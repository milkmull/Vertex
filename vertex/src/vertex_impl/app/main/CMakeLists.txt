#--------------------------------------------------------------------
# vertex_impl/app/main
#--------------------------------------------------------------------

target_sources(Vertex PRIVATE
    main_internal.hpp
    main.cpp
)

#--------------------------------------------------------------------
# Platform
#--------------------------------------------------------------------

if(VX_CMAKE_OS_WINDOWS)

    target_sources(Vertex PRIVATE
        _platform/generic/generic_main.cpp
        _platform/windows/windows_run_app.cpp
    )

else()

    target_sources(Vertex PRIVATE
        _platform/generic/generic_main.cpp
        _platform/generic/generic_run_app.cpp
    )

endif()
