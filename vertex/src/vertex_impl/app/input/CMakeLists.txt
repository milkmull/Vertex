#--------------------------------------------------------------------
# vertex_impl/app/input
#--------------------------------------------------------------------

target_sources(Vertex PRIVATE
    usb_ids.hpp

    _platform/platform_clipboard.hpp
    clipboard_internal.hpp
    clipboard.cpp

    _platform/platform_mouse.hpp
    mouse_internal.hpp
    mouse.cpp

    keymap.hpp
    keymap.cpp
    keyboard_internal.hpp
    keyboard.cpp

    touch_internal.hpp
    touch.cpp

    _platform/platform_pen.hpp
    pen_internal.hpp
    pen.cpp
)

#--------------------------------------------------------------------
# Platform
#--------------------------------------------------------------------

target_sources(Vertex PRIVATE
    _platform/dummy/dummy_clipboard.hpp
    _platform/dummy/dummy_mouse.hpp
)

if(VX_CMAKE_OS_WINDOWS)

    target_sources(Vertex PRIVATE
        _platform/windows/windows_raw_input.hpp
        _platform/windows/windows_raw_input.cpp

        #_platform/windows/windows_game_input.hpp
        #_platform/windows/windows_game_input.cpp

        _platform/windows/windows_clipboard.hpp
        _platform/windows/windows_clipboard.cpp

        _platform/windows/windows_mouse.hpp
        _platform/windows/windows_mouse.cpp

        _platform/windows/windows_keyboard.hpp
        _platform/windows/windows_keyboard.cpp

        _platform/windows/windows_pen.hpp
    )

endif()
