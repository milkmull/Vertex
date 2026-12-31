#--------------------------------------------------------------------
# vertex_impl/app/event
#--------------------------------------------------------------------

target_sources(Vertex PRIVATE
    event_watch.hpp
    event_watch.cpp

    temporary_memory_pool.hpp

    _platform/platform_event.hpp
    event_internal.hpp
    event.cpp
    signal.cpp
)

#--------------------------------------------------------------------
# Platform
#--------------------------------------------------------------------

target_sources(Vertex PRIVATE
    _platform/dummy/dummy_event.hpp
)

if(VX_CMAKE_OS_WINDOWS)

    target_sources(Vertex PRIVATE
        _platform/windows/windows_event.hpp
        _platform/windows/windows_event.cpp
    )

endif()
