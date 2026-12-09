#pragma once
#include "IncludeHelper.hpp"
#include "Transition.hpp"
#include <chrono>

namespace RetroFuturaGUI
{
    /// @brief How a text's glyphs jitter: each one moves, scales and turns around its own middle by itself, within the
    ///        ranges, taking a new random pose every interval, like hand-drawn "boiling" captions. A letter keeps its marks,
    ///        and its outline, shadow and glows move with it. Off while no mode is set, the default. Only drawn: the caret,
    ///        selections and hit tests keep the laid-out places. label.GetText().SetGlyphJitter(GlyphJitter { … }, ColorState::Hover)
    RFG_EXPORT struct GlyphJitter
    {
        JitterModes _Modes { JitterModes::None };
        Axis
            _AxisMovement { Axis::X | Axis::Y }, //the axes a glyph moves along
            _AxisScale { Axis::X | Axis::Y }; //the axes it scales along

        /// @brief With both scale axes, each takes its own random factor, squashing and stretching the glyph. Without it one
        ///        factor scales both, so the glyph keeps its shape
        bool _ScaleXYIndividually { false };
        f32
            _MoveRange { 2.0f }, //how far a glyph moves either way along each of its axes, in pixels
            _ScaleRange { 0.05f }, //how much larger or smaller it gets, as a fraction of its size
            _RotateRange { 4.0f }; //how far it turns either way, in degrees
        std::chrono::milliseconds _Interval { 166 }; //from one pose to the next

        /// @brief Glides from pose to pose along _Easing over the whole interval, for every mode. Without it each pose holds for
        ///        the interval and the next one snaps in
        /// @bechaml name Smooth
        bool _IsSmooth { false };
        Easing _Easing { Easing::EaseInOut }; //the glide's curve, smooth only
    };
}