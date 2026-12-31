#--------------------------------------------------------------------
# vertex_impl/app/video
#--------------------------------------------------------------------

target_sources(Vertex PRIVATE
    _platform/platform_features.hpp

    _platform/platform_video.hpp
    video_internal.hpp
    video.cpp

    _platform/platform_window.hpp
    window_internal.hpp
    window.cpp
)

#--------------------------------------------------------------------
# Platform
#--------------------------------------------------------------------

target_sources(Vertex PRIVATE
    _platform/dummy/dummy_features.hpp
    _platform/dummy/dummy_video.hpp
    _platform/dummy/dummy_window.hpp
)

if(VX_CMAKE_OS_WINDOWS)

    target_sources(Vertex PRIVATE
        _platform/windows/windows_features.hpp

        _platform/windows/windows_video.hpp
        _platform/windows/windows_video.cpp

        _platform/windows/windows_window.hpp
        _platform/windows/windows_window.cpp
        _platform/windows/windows_events.cpp
    )

endif()
