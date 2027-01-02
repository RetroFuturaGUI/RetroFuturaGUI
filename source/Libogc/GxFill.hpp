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

    /// @brief The sine wave everything is cut down to running through the middle. Without a length there is none
    struct GxWave
    {
        f32
            _Thickness { 0.0f },
            _Height { 0.0f }, //from the middle to a peak
            _Length { 0.0f }; //from peak to peak
    };

    /// @brief How far a text's glyphs blend toward a color and dim, each by the amounts in its vertices. Without an alpha and
    ///        a glow amount neither happens
    struct GxPulse
    {
        Vector4 _PeakColor { 0.0f }; //its alpha is how far a value of 1 blends
        f32 _GlowAmount { 0.0f }; //how much of the light depends on the value

        /// @brief Whether the vertices need amounts of their own
        bool IsShown() const
        {
            return 0.0f < _PeakColor._A || 0.0f < _GlowAmount;
        }
    };

    struct GxFill
    {
        FillType _Type { FillType::Solid };
        std::span<const Vector4> _Colors {};
        f32
            _Offset { 0.0f },
            _Degree { 0.0f };
        GxImage _Image {};
        GxPulse _Pulse {};
        GxMask _Mask {};
        GxRaster _Raster {};
        GxFog _Fog {};
        GxWave _Wave {};

        /// @brief Whether anything lies under or over the fill's colors
        bool HasLayers() const
        {
            return 0 != _Image._Texture || 0 != _Mask._Texture || !_Raster._Widths.empty() || !_Fog._Density.empty() || 0.0f < _Wave._Length;
        }
    };
}