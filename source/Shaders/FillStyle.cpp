#include "FillStyle.hpp"
#include "TextureSizes.hpp"
#include <algorithm>
#include <limits>

void RetroFuturaGUI::FillStyle::SetTransitionSettings(const TransitionSettings* settings)
{
    _transitionSettings = settings;
}

void RetroFuturaGUI::FillStyle::SetColors(std::span<const glm::vec4> colors)
{
    _colors = colors;
    _colorCount = std::min<uSize>(_colors.size(), 255);
}

std::span<const glm::vec4> RetroFuturaGUI::FillStyle::getShownColors()
{
    const std::span<const glm::vec4> target { _colors.first(_colorCount) };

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

    for(uSize stop = 0; stop < stopCount; ++stop)
        _shownColors[stop] = Transitions::BlendColor(_fromStops[stop], _targetStops[stop], progress);

    return _shownColors;
}

std::span<const glm::vec4> RetroFuturaGUI::FillStyle::getDrawnColors()
{
    return getShownColors();
}

void RetroFuturaGUI::FillStyle::startColorTransition(std::span<const glm::vec4> target, const std::chrono::steady_clock::time_point now)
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

void RetroFuturaGUI::FillStyle::SetPrimaryRasterColor(const glm::vec4& color)
{
    _primaryRasterColor = color;
}

void RetroFuturaGUI::FillStyle::SetSecondaryRasterColor(const glm::vec4& color)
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

void RetroFuturaGUI::FillStyle::uploadFill(Shader& shader, const u32 extraFeatures)
{
    shader.SetUniformInt("uDIP", _shaderFeatureDIP | extraFeatures);
    const f32 seconds { _stepClock.TakeSeconds() };
    const std::span<const glm::vec4> colors { getDrawnColors() };

    if(_fillType == FillType::Solid)
    {
        shader.SetUniformVec4("uColor", colors[0]);
    }
    else
    {
        _gradientOffset = StepClock::Wrap(_gradientOffset, _gradientAnimationSpeed * seconds, 1.0f);
        _gradientDegree = StepClock::Wrap(_gradientDegree, _gradientRotationSpeed * seconds, 360.0f);

        shader.SetUniformVec4("uColors", &colors[0][0], static_cast<u32>(colors.size()));
        shader.SetUniformInt("uNumColors", static_cast<i32>(colors.size()));
        shader.SetUniformFloat("uDegree", _gradientDegree);
        shader.SetUniformFloat("uGradientOffset", _gradientOffset);
    }

    if(_shaderFeatureDIP & ShaderFeatures::Raster)
        uploadRaster(shader, seconds);

    if(_shaderFeatureDIP & (ShaderFeatures::Pixelate | ShaderFeatures::Crt))
        uploadWindowBehind(shader);

    if(_shaderFeatureDIP & ShaderFeatures::GlassEffect)
    {
        //Unit 2, since Text keeps its glyph pages on unit 0 and a Plane its image on unit 1
        shader.SetUniformInt("uBackgroundTexture", 2);
        glActiveTexture(GL_TEXTURE2);
        glBindTexture(GL_TEXTURE_2D, _windowBackgroundTextureID);
        glActiveTexture(GL_TEXTURE0);

        //Its noise is measured in window pixels, so it needs the window's size.
        GLint viewport[4] { 0, 0, 1, 1 };
        glGetIntegerv(GL_VIEWPORT, viewport);
        shader.SetUniformVec2("uWindowSize", glm::vec2(static_cast<f32>(viewport[2]), static_cast<f32>(viewport[3])));
        shader.SetUniformFloat("uGlassCellSize", _glassNoise._CellSize);
        shader.SetUniformFloat("uGlassDistortion", _glassNoise._Distortion);
        shader.SetUniformFloat("uGlassBackdropCellSize", _glassNoise._BackdropCellSize);
        shader.SetUniformInt("uGlassSmoothing", static_cast<i32>(_glassNoise._Smoothing));
        shader.SetUniformFloat("uGlassSeed", static_cast<f32>(_glassNoise._Seed % 1024u)); //the shader reads seeds 1024 apart as the same.
    }
}

void RetroFuturaGUI::FillStyle::uploadImage(Shader& shader, const glm::vec2& size) const
{
    uploadBackgroundImage(shader, size);
    uploadMask(shader, size);
}

void RetroFuturaGUI::FillStyle::uploadBackgroundImage(Shader& shader, const glm::vec2& size) const
{
    if(0 == (_shaderFeatureDIP & ShaderFeatures::BackgroundImage))
        return;

    //The image is placed in UV space, so the pixel padding goes up as a fraction of each axis
    glm::vec2 paddingUV { 0.0f };

    if(0.0f < size.x && 0.0f < size.y)
        paddingUV = glm::vec2(_backgroundImagePadding) / size;

    //Unit 1, apart from the glass. Unit 0 is made active again for whatever binds a texture next
    shader.SetUniformInt("uBackgroundImage", 1);
    shader.SetUniformVec2("uImagePadding", paddingUV);
    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, _backgroundImageTextureID);
    shader.SetUniformVec2("uImageCoverage", getCoverage(_backgroundImageFit, size - 2.0f * glm::vec2(_backgroundImagePadding), _backgroundImageTextureID)); //fitted inside the padding
    shader.SetUniformInt("uImageRepeat", ImageFit::Repeat == _backgroundImageFit ? 1 : 0);
    shader.SetUniformInt("uImagePremultiplied", _isBackgroundImagePremultiplied ? 1 : 0);
    glActiveTexture(GL_TEXTURE0);
}

void RetroFuturaGUI::FillStyle::SetBackgroundImagePremultiplied(const bool premultiplied)
{
    _isBackgroundImagePremultiplied = premultiplied;
}

void RetroFuturaGUI::FillStyle::uploadMask(Shader& shader, const glm::vec2& size) const
{
    if(0 == (_shaderFeatureDIP & ShaderFeatures::Mask))
        return;

    //Unit 3, after the glyphs, the image and the glass
    shader.SetUniformInt("uMask", 3);
    shader.SetUniformInt("uMaskMode", static_cast<i32>(_maskMode));
    glActiveTexture(GL_TEXTURE3);
    glBindTexture(GL_TEXTURE_2D, _maskTextureID);
    shader.SetUniformVec2("uMaskCoverage", getCoverage(_maskFit, size, _maskTextureID));
    shader.SetUniformInt("uMaskRepeat", ImageFit::Repeat == _maskFit ? 1 : 0);
    glActiveTexture(GL_TEXTURE0);
}

glm::vec2 RetroFuturaGUI::FillStyle::getCoverage(const ImageFit fit, const glm::vec2& size, const u32 texture)
{
    if(ImageFit::Stretch == fit)
        return glm::vec2(1.0f);

    const glm::ivec2 storedSize { TextureSizes::Get(texture) };
    const GLint
        width { storedSize.x },
        height { storedSize.y };

    if(0 >= width || 0 >= height || 0.0f >= size.x || 0.0f >= size.y)
        return glm::vec2(1.0f);

    const glm::vec2 textureSize { static_cast<f32>(width), static_cast<f32>(height) };

    //One texture pixel to one screen pixel, so a tile keeps the texture's own size whatever the area's.
    if(ImageFit::Repeat == fit)
        return textureSize / size;

    //Scaled by the same factor both ways: the larger one covers the area, the smaller one fits into it
    const glm::vec2 factors { size / textureSize };
    const f32 factor { ImageFit::Fill == fit ? std::max(factors.x, factors.y) : std::min(factors.x, factors.y) };
    return textureSize * factor / size;
}

void RetroFuturaGUI::FillStyle::uploadRaster(Shader& shader, const f32 seconds)
{
    _rasterAnimationOffset += _rasterAnimationSpeed * seconds;

    // The width transfer, the cell size, the primary color, the angle and the animation drive every pattern, so they go up whichever one is selected. Each pattern then adds only the uniforms it owns.
    shader.SetUniformInt("uRasterPattern", static_cast<i32>(_rasterPattern));
    shader.SetUniformVec4("uPrimaryRasterColor", _primaryRasterColor);
    shader.SetUniformFloat("uRasterDegree", _rasterDegree);
    shader.SetUniformFloat("uRasterAnimationOffset", _rasterAnimationOffset);
    shader.SetUniformInt("uPrimaryRasterWidthTransferCount", static_cast<i32>(_primaryRasterWidthTransferCount));

    if(0 < _primaryRasterWidthTransferCount)
        shader.SetUniformFloat("uPrimaryRasterWidthTransfer", _primaryRasterWidthTransfer.data(), static_cast<u32>(_primaryRasterWidthTransferCount));

    //The largest element plus the spacing makes one grid cell. Measured here, since the widths may change after they are set
    f32 largestWidth { 0.0f };

    if(0 < _primaryRasterWidthTransferCount)
        largestWidth = std::ranges::max(_primaryRasterWidthTransfer.first(_primaryRasterWidthTransferCount));

    shader.SetUniformFloat("uRasterCellSize", std::max(largestWidth, 0.0f) + _rasterSpacing);

    switch(_rasterPattern)
    {
        case RasterPattern::Checkered:
        case RasterPattern::Striped:
        case RasterPattern::Grid:
        {
            uploadSecondaryRasterColor(shader);
        } break;
        default: // RasterPattern::Dotted
        {
            uploadDotUniforms(shader);
        } break;
    }
}

void RetroFuturaGUI::FillStyle::uploadDotUniforms(Shader& shader) const
{
    shader.SetUniformFloat("uDotTransparencyTransfer", _dotTransparencyTransfer);
}

void RetroFuturaGUI::FillStyle::uploadSecondaryRasterColor(Shader& shader) const
{
    shader.SetUniformVec4("uSecondaryRasterColor", _secondaryRasterColor);
}

void RetroFuturaGUI::FillStyle::SetGlassNoise(const GlassNoise& noise)
{
    _glassNoise = noise;
}

RetroFuturaGUI::FillStyle::~FillStyle()
{
    glDeleteTextures(1, &_windowBehindTextureID); //0 is ignored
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

void RetroFuturaGUI::FillStyle::captureWindowBehind(const glm::mat4& placement)
{
    if(0 == (_shaderFeatureDIP & (ShaderFeatures::Pixelate | ShaderFeatures::Crt)))
        return;

    GLint viewport[4] { 0, 0, 1, 1 };
    glGetIntegerv(GL_VIEWPORT, viewport);
    _windowBehindViewportSize = glm::vec2(static_cast<f32>(viewport[2]), static_cast<f32>(viewport[3]));
    _windowBehindPlacement = placement;

    //The quad's corners in the window. A corner behind the eye leaves the box unknown, so the whole window is copied
    glm::vec2
        lowest { std::numeric_limits<f32>::max() },
        highest { std::numeric_limits<f32>::lowest() };
    bool isBehindEye { false };

    for(const glm::vec2 corner : { glm::vec2(-0.5f, -0.5f), glm::vec2(0.5f, -0.5f), glm::vec2(0.5f, 0.5f), glm::vec2(-0.5f, 0.5f) })
    {
        const glm::vec4 clipPosition { placement * glm::vec4(corner, 0.0f, 1.0f) };

        if(0.0f >= clipPosition.w)
        {
            isBehindEye = true;
            break;
        }

        const glm::vec2 windowPosition { (glm::vec2(clipPosition) / clipPosition.w * 0.5f + 0.5f) * _windowBehindViewportSize };
        lowest = glm::min(lowest, windowPosition);
        highest = glm::max(highest, windowPosition);
    }

    if(isBehindEye)
    {
        lowest = glm::vec2(0.0f);
        highest = _windowBehindViewportSize;
    }

    //A block and the displacement wider all round, so an edge block or a pulled channel finds what lies behind it
    const f32 margin { _pixelateBlockSize + std::abs(_crtEffect._ChannelDisplacement) + 1.0f };
    const glm::ivec2
        regionStart { glm::clamp(glm::ivec2(glm::floor(lowest - margin)), glm::ivec2(0), glm::ivec2(viewport[2], viewport[3])) },
        regionEnd { glm::clamp(glm::ivec2(glm::ceil(highest + margin)), glm::ivec2(0), glm::ivec2(viewport[2], viewport[3])) },
        regionSize { regionEnd - regionStart };
    _windowBehindRegion = glm::vec4(glm::vec2(regionStart), glm::vec2(regionSize));

    if(0 >= regionSize.x || 0 >= regionSize.y)
        return;

    //Unit 4, apart from the glyphs, the image, the glass and the mask.
    glActiveTexture(GL_TEXTURE4);

    if(0 == _windowBehindTextureID)
        glGenTextures(1, &_windowBehindTextureID);

    glBindTexture(GL_TEXTURE_2D, _windowBehindTextureID);

    if(regionSize.x > _windowBehindTextureSize.x || regionSize.y > _windowBehindTextureSize.y)
    {
        _windowBehindTextureSize = glm::max(_windowBehindTextureSize, regionSize);
        TextureSizes::Upload(GL_RGBA8, _windowBehindTextureSize.x, _windowBehindTextureSize.y, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST); //each block shows one pixel, unblended
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    }

    glCopyTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, regionStart.x, regionStart.y, regionSize.x, regionSize.y);
    glActiveTexture(GL_TEXTURE0);
}

void RetroFuturaGUI::FillStyle::uploadWindowBehind(Shader& shader) const
{
    shader.SetUniformInt("uWindowBehindTexture", 4);
    glActiveTexture(GL_TEXTURE4);
    glBindTexture(GL_TEXTURE_2D, _windowBehindTextureID);
    glActiveTexture(GL_TEXTURE0);
    shader.SetUniformVec4("uWindowBehindRegion", _windowBehindRegion);
    shader.SetUniformVec2("uWindowBehindTextureSize", glm::vec2(_windowBehindTextureSize));
    shader.SetUniformFloat("uPixelateBlockSize", _pixelateBlockSize);
    shader.SetUniformFloat("uCrtChannelDisplacement", _crtEffect._ChannelDisplacement);
    shader.SetUniformFloat("uCrtScanlineWidth", _crtEffect._ScanlineWidth);
    shader.SetUniformFloat("uCrtScanlineAlpha", _crtEffect._ScanlineAlpha);
    shader.SetUniformMat4("uWindowBehindPlacement", _windowBehindPlacement);
    shader.SetUniformVec2("uWindowBehindViewportSize", _windowBehindViewportSize);
}