//A mesh's triangles as Polygonomicon converted them for GX. They are drawn from where they lie in memory
#pragma once
#include "IncludeHelper.hpp"
#include "Vector3.hpp"

namespace RetroFuturaGUI
{
    struct GxGeometry
    {
        const u8
            *_Positions { nullptr }, //3 signed 16-bit numbers each
            *_Places { nullptr }, //in the picture. 2 signed 16-bit numbers each, or nullptr for a mesh without a picture
            *_DrawData { nullptr }; //GX's draw commands
        u8 _PlaceFractionBits { 0 }; //how many bits of a place's numbers come after the point
        u32 _DrawDataSize { 0 }; //bytes
        Vector3
            _Middle { 0.0f }, //a position is _Middle + _Scale * its stored numbers
            _Scale { 1.0f };
    };
}