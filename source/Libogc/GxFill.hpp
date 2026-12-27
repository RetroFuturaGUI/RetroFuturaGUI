// What a rectangle or a text is filled with, as GxLayers draws it. FillStyle and FogStyle hold the settings and make one of these for every draw
#pragma once
#include "FillStyle.hpp"
#include "IncludeHelper.hpp"
#include "Noise.hpp"
#include "Vector2.hpp"
#include "Vector4.hpp"
#include <span>

namespace RetroFuturaGUI
{
    /// @brief The image under the fill. Without a texture there is none
    struct GxImage
    {
        u32 _Texture { 0 };
        Vector2 _Coverage { 1.0f }; //how much of the area inside the padding it spans, as in Image.glsl
        f32 _Padding { 0.0f };
        bool _IsRepeated { false };
    };

    /// @brief The mask over everything. Without a texture there is none
    struct GxMask
    {
        u32 _Texture { 0 };
        MaskMode _Mode { MaskMode::Alpha };
        Vector2 _Coverage { 1.0f };
        bool _IsRepeated { false };
    };

    /// @brief The raster over the fill. Without widths there is none
    struct GxRaster
    {
        RasterPattern _Pattern { RasterPattern::Dotted };
        std::span<const f32> _Widths {};
        Vector4
            _Primary { 1.0f },
            _Secondary { 1.0f };
        f32
            _CellSize { 0.0f },
            _Degree { 0.0f },
            _Offset { 0.0f }, //how far the animation has moved it (pixels)
            _DotTransparency { 1.0f };
    };

    /// @brief The fog over the fill. Without a density there is none
    struct GxFog
    {
        std::span<const f32> _Density {};
        FogNoise _Noise {};
        f32
            _Alpha { 0.0f },
            _Clearing { 0.5f },
            _Offset { 0.0f }; //how far it has drifted, (pixels)
    };

    struct GxFill
    {
        FillType _Type { FillType::Solid };
        std::span<const Vector4> _Colors {};
        f32
            _Offset { 0.0f },
            _Degree { 0.0f };
        GxImage _Image {};
        GxMask _Mask {};
        GxRaster _Raster {};
        GxFog _Fog {};

        /// @brief Whether anything lies under or over the fill's colors
        bool HasLayers() const
        {
            return 0 != _Image._Texture || 0 != _Mask._Texture || !_Raster._Widths.empty() || !_Fog._Density.empty();
        }
    };
}