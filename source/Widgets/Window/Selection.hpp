#pragma once
#include "IncludeHelper.hpp"
#include "Vector2.hpp"

namespace RetroFuturaGUI
{
    /// @brief A direction the selection moves in. From the arrow keys, a controller's directional pad or its left stick
    enum class SelectionDirection : u32
    {
        None,
        Up,
        Down,
        Left,
        Right
    };

    /// @brief The kind of device that took the last input. With the mouse in the foreground, hover follows the pointer and the
    ///        selection hides. With the keyboard or a controller, the selected widget shows as hovered and the pointer hovers nothing
    enum class InputDevice : u32
    {
        Mouse,
        Keyboard,
        Controller
    };

    /// @brief This frame's changes of the confirm button (Enter, Space, the controller button labelled A) for one widget. Pressed
    ///        down while the widget is selected, or let go after the widget took the press
    struct SelectionPress
    {
        bool
            _IsStart { false },
            _IsRelease { false };
    };

    /// @brief Two opposite corners of the upright rectangle something covers
    struct SelectionArea
    {
        Vector2
            _Min { 0.0f },
            _Max { 0.0f };
    };
}