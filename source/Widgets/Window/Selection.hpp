#pragma once
#include "IncludeHelper.hpp"
#include "Vector2.hpp"
#include <limits>

namespace RetroFuturaGUI
{
    class IWidget;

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

    /// @brief How the ScrollViews around a widget show it to the selection. The pointers are only compared
    struct SelectionView
    {
        const IWidget
            * _Innermost { nullptr }, //the ScrollView it scrolls in, nullptr for none
            * _HiddenBy { nullptr }; //the outermost one it is scrolled out of, nullptr while it shows
        SelectionArea _Clip { ._Min = Vector2(std::numeric_limits<f32>::lowest()), ._Max = Vector2(std::numeric_limits<f32>::max()) }; //what they leave visible
        bool _IsCovered { false }; //by a cell in front of its own, in a stack along Z

        /// @brief The part of a rectangle that shows, or all of it while the widget is scrolled out of view
        SelectionArea Clip(const SelectionArea& area) const
        {
            if(_HiddenBy)
                return area;

            return SelectionArea { ._Min = Vector2::Maximum(area._Min, _Clip._Min), ._Max = Vector2::Minimum(area._Max, _Clip._Max) };
        }
    };
}