#include "FillStyle.hpp"
#include "GxFill.hpp"
#include <algorithm>

RetroFuturaGUI::FillStyle::~FillStyle()
{
}

//Glass, pixelation and the CRT look are yet to come
RetroFuturaGUI::GxFill RetroFuturaGUI::FillStyle::makeFill(const Vector2& size)
{
    const f32 seconds { _stepClock.TakeSeconds() };
    advanceGradient(seconds);
    GxFill fill { ._Type = _fillType, ._Colors = getDrawnColors(), ._Offset = _gradientOffset, ._Degree = _gradientDegree };

    if(_shaderFeatureDIP & ShaderFeatures::BackgroundImage)
    {
        fill._Image = GxImage
        {
            ._Texture = _backgroundImageTextureID,
            ._Coverage = getCoverage(_backgroundImageFit, size - 2.0f * Vector2(_backgroundImagePadding), _backgroundImageTextureID), //fitted inside the padding
            ._Padding = _backgroundImagePadding,
            ._IsRepeated = ImageFit::Repeat == _backgroundImageFit
        };
    }

    if(_shaderFeatureDIP & ShaderFeatures::Mask)
        fill._Mask = GxMask { ._Texture = _maskTextureID, ._Mode = _maskMode, ._Coverage = getCoverage(_maskFit, size, _maskTextureID), ._IsRepeated = ImageFit::Repeat == _maskFit };

    if(_shaderFeatureDIP & ShaderFeatures::Raster)
    {
        _rasterAnimationOffset += _rasterAnimationSpeed * seconds;
        const std::span<const f32> widths { _primaryRasterWidthTransfer.first(_primaryRasterWidthTransferCount) };
        fill._Raster = GxRaster
        {
            ._Pattern = _rasterPattern,
            ._Widths = widths,
            ._Primary = _primaryRasterColor,
            ._Secondary = _secondaryRasterColor,
            ._CellSize = (widths.empty() ? 0.0f : std::max(std::ranges::max(widths), 0.0f)) + _rasterSpacing, //the widest element and the room beside it
            ._Degree = _rasterDegree,
            ._Offset = _rasterAnimationOffset,
            ._DotTransparency = _dotTransparencyTransfer
        };
    }

    return fill;
}