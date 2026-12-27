//What makes a shape its own shadow or glow. The rectangles make one for every draw, and ShapeMesh turns it into triangles
#pragma once
#include "IncludeHelper.hpp"
#include "Vector2.hpp"

namespace RetroFuturaGUI
{
    struct GxFade
    {
        enum class Kind : u32
        {
            None, //the shape itself
            Shadow, //fades out across its edge
            Glow, //fades outward from its edge
            InwardGlow, //fades inward from the inner edge of its border
            InnerGlow //fades inward from its edge, or from both edges of its border
        };

        Kind _Kind { Kind::None };
        f32
            _Width { 0.0f }, //over how many pixels it fades
            _RingWidth { 0.0f }, //the border's width. 0 means the whole shape
            _CasterOpacity { 0.0f }; //how much the shape hides of the glow under its edge
        Vector2 _Offset { 0.0f }; //how far the edges are moved that an inner glow fades from

        bool operator==(const GxFade&) const = default;
    };
}