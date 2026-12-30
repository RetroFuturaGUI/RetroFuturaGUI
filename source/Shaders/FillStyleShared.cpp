#include "FillStyle.hpp"
#include "TextureSizes.hpp"
#include <algorithm>

void RetroFuturaGUI::FillStyle::SetTransitionSettings(const TransitionSettings* settings)
{
    _transitionSettings = settings;
}

void RetroFuturaGUI::FillStyle::SetColors(std::span<const Vector4> colors)
{
    _colors = colors;
    _colorCount = std::min<uSize>(_colors.size(), 255);
}

std::span<const RetroFuturaGUI::Vector4> RetroFuturaGUI::FillStyle::getShownColors()
{
    const std::span<const Vector4> target { _colors.first(_colorCount) };

    if(!_transitionSettings)
        return target;

    const std::chrono::steady_clock::time_point now { std::chrono::steady_clock::now() };

    //Compared at every draw, since the widget may change the colors in its own vector without handing them over again
    if(!_hasShownColors || !std::ranges::equal(target, _targetColors))
        startColorTransition(target, now);

    if(!_isColorTransitionRunning)
        return _shownColors;

    const f32 progress { Transitions::GetProgress(_colorTransitionStart, now, Transitions::Resolve(*_transitionSettings, TransitionProperty::Colors)) };

    if(1.0f <= progress)
    {
        _isColorTransitionRunning = false;
        _shownColors = _targetColors;
        return _shownColors;
    }

    //Both sides get as many stops as the larger one has, so each stop blends with its partner
    const uSize stopCount { std::max(_fromColors.size(), _targetColors.size()) };
    Transitions::ResampleStops(_fromColors, stopCount, _fromStops);
    Transitions::ResampleStops(_targetColors, stopCount, _targetStops);
    _shownColors.resize(stopCount);

    for(uSize stop { 0 }; stop < stopCount; ++stop)
        _shownColors[stop] = Transitions::BlendColor(_fromStops[stop], _targetStops[stop], progress);

    return _shownColors;
}

std::span<const RetroFuturaGUI::Vector4> RetroFuturaGUI::FillStyle::getDrawnColors()
{
    return getShownColors();
}

void RetroFuturaGUI::FillStyle::startColorTransition(std::span<const Vector4> target, const std::chrono::steady_clock::time_point now)
{
    const Transition transition { Transitions::Resolve(*_transitionSettings, TransitionProperty::Colors) };
    const bool isInstant { !_hasShownColors || _shownColors.empty() || target.empty() || 0 >= transition._Duration.count() };
    _targetColors.assign(target.begin(), target.end());
    _hasShownColors = true;

    if(isInstant)
    {
        _isColorTransitionRunning = false;
        _shownColors = _targetColors;
        return;
    }

    _fromColors = _shownColors; //from where the colors are now, which is midway when the last transition hasn't arrived yet
    _colorTransitionStart = now;
    _isColorTransitionRunning = true;
}

void RetroFuturaGUI::FillStyle::SetFillType(const FillType fillType)
{
    _fillType = fillType;
}

void RetroFuturaGUI::FillStyle::SetGradientOffset(const f32 gradientOffset)
{
    _gradientOffset = gradientOffset;
}

void RetroFuturaGUI::FillStyle::SetGradientAnimationSpeed(const f32 animationSpeed)
{
    _gradientAnimationSpeed = animationSpeed;
}

void RetroFuturaGUI::FillStyle::SetGradientDegree(const f32 degree)
{
    _gradientDegree = degree;
}

void RetroFuturaGUI::FillStyle::SetGradientRotationSpeed(const f32 rotationSpeed)
{
    _gradientRotationSpeed = rotationSpeed;
}

void RetroFuturaGUI::FillStyle::advanceGradient(const f32 seconds)
{
    if(FillType::Solid == _fillType)
        return;

    _gradientOffset = StepClock::Wrap(_gradientOffset, _gradientAnimationSpeed * seconds, 1.0f);
    _gradientDegree = StepClock::Wrap(_gradientDegree, _gradientRotationSpeed * seconds, 360.0f);
}

f32 RetroFuturaGUI::FillStyle::GetGradientOffset() const
{
    return _gradientOffset;
}

f32 RetroFuturaGUI::FillStyle::GetGradientDegree() const
{
    return _gradientDegree;
}

f32 RetroFuturaGUI::FillStyle::GetGradientAnimationSpeed() const
{
    return _gradientAnimationSpeed;
}

f32 RetroFuturaGUI::FillStyle::GetGradientRotationSpeed() const
{
    return _gradientRotationSpeed;
}

void RetroFuturaGUI::FillStyle::SetWindowBackgroundImageTextureID(const u32 textureID)
{
    _windowBackgroundTextureID = textureID;

    if(0 == textureID) //0 is no texture
        _shaderFeatureDIP &= ~ShaderFeatures::GlassEffectWithImage;
    else
        _shaderFeatureDIP |= ShaderFeatures::GlassEffectWithImage;
}

void RetroFuturaGUI::FillStyle::SetBackgroundImageTextureID(const u32 textureID)
{
    _backgroundImageTextureID = textureID;

    if(0 == textureID) //0 is no texture
        _shaderFeatureDIP &= ~ShaderFeatures::BackgroundImage;
    else
        _shaderFeatureDIP |= ShaderFeatures::BackgroundImage;
}

u32 RetroFuturaGUI::FillStyle::GetBackgroundImageTextureID() const
{
    return _backgroundImageTextureID;
}

void RetroFuturaGUI::FillStyle::SetBackgroundImagePadding(const f32 padding)
{
    _backgroundImagePadding = padding;
}

f32 RetroFuturaGUI::FillStyle::GetBackgroundImagePadding() const
{
    return _backgroundImagePadding;
}

void RetroFuturaGUI::FillStyle::SetBackgroundImageFit(const ImageFit fit)
{
    _backgroundImageFit = fit;
}

RetroFuturaGUI::ImageFit RetroFuturaGUI::FillStyle::GetBackgroundImageFit() const
{
    return _backgroundImageFit;
}

void RetroFuturaGUI::FillStyle::SetMaskTextureID(const u32 textureID)
{
    _maskTextureID = textureID;

    if(0 == textureID) //0 is no texture
        _shaderFeatureDIP &= ~ShaderFeatures::Mask;
    else
        _shaderFeatureDIP |= ShaderFeatures::Mask;
}

void RetroFuturaGUI::FillStyle::SetMaskMode(const MaskMode mode)
{
    _maskMode = mode;
}

void RetroFuturaGUI::FillStyle::SetMaskFit(const ImageFit fit)
{
    _maskFit = fit;
}

void RetroFuturaGUI::FillStyle::SetRasterPattern(const RasterPattern rasterPattern)
{
    _rasterPattern = rasterPattern;
}

void RetroFuturaGUI::FillStyle::SetPrimaryRasterColor(const Vector4& color)
{
    _primaryRasterColor = color;
}

void RetroFuturaGUI::FillStyle::SetSecondaryRasterColor(const Vector4& color)
{
    _secondaryRasterColor = color;
}

void RetroFuturaGUI::FillStyle::SetRasterSpacing(const f32 spacing)
{
    _rasterSpacing = std::max(spacing, 0.0f);
}

void RetroFuturaGUI::FillStyle::SetRasterDegree(const f32 degree)
{
    _rasterDegree = degree;
}

void RetroFuturaGUI::FillStyle::SetPrimaryRasterWidthTransfer(std::span<f32> widthTransfer)
{
    _primaryRasterWidthTransfer = widthTransfer;
    _primaryRasterWidthTransferCount = std::min<uSize>(_primaryRasterWidthTransfer.size(), 255);

    if(0 < _primaryRasterWidthTransferCount)
        _shaderFeatureDIP |= ShaderFeatures::Raster;
    else
        _shaderFeatureDIP &= ~ShaderFeatures::Raster;
}

void RetroFuturaGUI::FillStyle::SetDotTransparencyTransfer(const f32 transparencyTransfer)
{
    _dotTransparencyTransfer = transparencyTransfer;
}

void RetroFuturaGUI::FillStyle::ResetRasterAnimation()
{
    _rasterAnimationOffset = 0.0f;
}

void RetroFuturaGUI::FillStyle::SetRasterAnimationSpeed(const f32 animationSpeed)
{
    _rasterAnimationSpeed = animationSpeed;
}

void RetroFuturaGUI::FillStyle::SetBackgroundImagePremultiplied(const bool premultiplied)
{
    _isBackgroundImagePremultiplied = premultiplied;
}

void RetroFuturaGUI::FillStyle::SetGlassNoise(const GlassNoise& noise)
{
    _glassNoise = noise;
}

void RetroFuturaGUI::FillStyle::SetPixelateBlockSize(const f32 blockSize)
{
    _pixelateBlockSize = std::max(blockSize, 0.0f);

    if(0.0f < _pixelateBlockSize)
        _shaderFeatureDIP |= ShaderFeatures::Pixelate;
    else
        _shaderFeatureDIP &= ~ShaderFeatures::Pixelate;
}

f32 RetroFuturaGUI::FillStyle::GetPixelateBlockSize() const
{
    return _pixelateBlockSize;
}

void RetroFuturaGUI::FillStyle::SetCrtEffect(const CrtEffect& crtEffect)
{
    _crtEffect = crtEffect;

    if(0.0f != _crtEffect._ChannelDisplacement || 0.0f < _crtEffect._ScanlineWidth)
        _shaderFeatureDIP |= ShaderFeatures::Crt;
    else
        _shaderFeatureDIP &= ~ShaderFeatures::Crt;
}

const RetroFuturaGUI::CrtEffect& RetroFuturaGUI::FillStyle::GetCrtEffect() const
{
    return _crtEffect;
}

RetroFuturaGUI::Vector2 RetroFuturaGUI::FillStyle::getCoverage(const ImageFit fit, const Vector2& size, const u32 texture)
{
    if(ImageFit::Stretch == fit)
        return Vector2(1.0f);

    const IntVector2 storedSize { TextureSizes::Get(texture) };
    const i32
        width { storedSize._X },
        height { storedSize._Y };

    if(0 >= width || 0 >= height || 0.0f >= size._X || 0.0f >= size._Y)
        return Vector2(1.0f);

    const Vector2 textureSize { static_cast<f32>(width), static_cast<f32>(height) };

    //One texture pixel to one screen pixel, so a tile keeps the texture's own size whatever the area's
    if(ImageFit::Repeat == fit)
        return textureSize / size;

    //Scaled by the same factor both ways. The larger one covers the area, the smaller one fits into it
    const Vector2 factors { size / textureSize };
    const f32 factor { ImageFit::Fill == fit ? std::max(factors._X, factors._Y) : std::min(factors._X, factors._Y) };
    return textureSize * factor / size;
}