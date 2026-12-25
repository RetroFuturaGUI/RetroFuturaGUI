#pragma once
#include "config.hpp"
#include "Vector4.hpp"
#include "Vector2.hpp"
#include <optional>
#include <string>
#include <vector>

namespace RetroFuturaGUI
{
    /// @brief Which parts of a shape its fill covers where its outlines cross or nest: nonzero fills every part the outlines wind
    ///        around, even-odd only those inside an odd number of them
    enum class SvgFillRule : u32
    {
        NonZero,
        EvenOdd
    };

    /// @brief How a stroke turns a corner
    enum class SvgLineJoin : u32
    {
        Miter,
        Round,
        Bevel
    };

    /// @brief How a stroke ends where an outline stays open
    enum class SvgLineCap : u32
    {
        Butt,
        Round,
        Square
    };

    /// @brief Whether a segment is a straight line or a cubic curve
    enum class SvgSegmentType : u32
    {
        Line,
        Cubic
    };

    /// @brief A piece of an outline, from where the one before it ended to _End. A line uses _End alone
    struct SvgSegment
    {
        SvgSegmentType _Type { SvgSegmentType::Line };
        Vector2
            _Control1 { 0.0f },
            _Control2 { 0.0f },
            _End { 0.0f };
    };

    /// @brief One outline of a shape: where it starts, its segments, and whether it closes back to its start
    struct SvgContour
    {
        Vector2 _Start { 0.0f };
        std::vector<SvgSegment> _Segments {};
        bool _Closed { false };
    };

    /// @brief How a shape's outlines are stroked. The width is in the drawing's pixels
    struct SvgStroke
    {
        Vector4 _Color { 0.0f };
        f32
            _Width { 1.0f },
            _MiterLimit { 4.0f };
        SvgLineJoin _Join { SvgLineJoin::Miter };
        SvgLineCap _Cap { SvgLineCap::Butt };
    };

    /// @brief A path or basic shape of an SVG, its outlines in the drawing's pixels with every transform applied, y pointing down.
    ///        Colors are straight RGBA with the shape's opacities multiplied into their alpha
    struct SvgShape
    {
        std::string _Name {}; //empty when it has none
        std::vector<SvgContour> _Contours {};
        std::optional<Vector4> _Fill {};
        SvgFillRule _FillRule { SvgFillRule::NonZero };
        std::optional<SvgStroke> _Stroke {};
    };

    /// @brief What SvgReader read from an SVG: its size and its shapes in drawing order. What it can't draw is left out, and each
    ///        kind of it is named once in _Warnings
    struct SvgDrawing
    {
        Vector2 _Size { 0.0f }; //the drawing's own size in pixels, from its width and height or its view box
        std::vector<SvgShape> _Shapes {};
        std::vector<std::string> _Warnings {};
    };
}