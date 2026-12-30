//What is left out of a shape. The rectangles make one for every draw, and ShapeMesh cuts it out of the triangles.
#pragma once
#include "IncludeHelper.hpp"
#include "Vector4.hpp"
#include <span>

namespace RetroFuturaGUI
{
    struct GxGaps
    {
        std::span<const Vector4> _Edges {}; //as Frame packs them (edge + anchorFarCorner * 4, offset, length, repeat)
        f32 _Depth { 0.0f }; //how far in from the edges those reach
        Vector4 _Across { 0.0f }; //right through the shape as Plane packs it (degrees, offset, length, repeat)
    };
}