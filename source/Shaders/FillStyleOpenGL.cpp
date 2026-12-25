#include "FillStyle.hpp"
#include "TextureSizes.hpp"
#include <algorithm>
#include <limits>

void RetroFuturaGUI::FillStyle::uploadFill(Shader& shader, const u32 extraFeatures)
{
    shader.SetUniformInt("uDIP", _shaderFeatureDIP | extraFeatures);
    const f32 seconds { _stepClock.TakeSeconds() };
    const std::span<const Vector4> colors { getDrawnColors() };

    if(_fillType == FillType::Solid)
    {
        shader.SetUniformVec4("uColor", colors[0]);
    }
    else
    {
        advanceGradient(seconds);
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

        //Its noise is measured in window pixels, so it needs the window's size
        GLint viewport[4] { 0, 0, 1, 1 };
        glGetIntegerv(GL_VIEWPORT, viewport);
        shader.SetUniformVec2("uWindowSize", Vector2(static_cast<f32>(viewport[2]), static_cast<f32>(viewport[3])));
        shader.SetUniformFloat("uGlassCellSize", _glassNoise._CellSize);
        shader.SetUniformFloat("uGlassDistortion", _glassNoise._Distortion);
        shader.SetUniformFloat("uGlassBackdropCellSize", _glassNoise._BackdropCellSize);
        shader.SetUniformInt("uGlassSmoothing", static_cast<i32>(_glassNoise._Smoothing));
        shader.SetUniformFloat("uGlassSeed", static_cast<f32>(_glassNoise._Seed % 1024u)); //the shader reads seeds 1024 apart as the same.
    }
}

void RetroFuturaGUI::FillStyle::uploadImage(Shader& shader, const Vector2& size) const
{
    uploadBackgroundImage(shader, size);
    uploadMask(shader, size);
}

void RetroFuturaGUI::FillStyle::uploadBackgroundImage(Shader& shader, const Vector2& size) const
{
    if(0 == (_shaderFeatureDIP & ShaderFeatures::BackgroundImage))
        return;

    //The image is placed in UV space, so the pixel padding goes up as a fraction of each axis
    Vector2 paddingUV { 0.0f };

    if(0.0f < size._X && 0.0f < size._Y)
        paddingUV = Vector2(_backgroundImagePadding) / size;

    //Unit 1, apart from the glass. Unit 0 is made active again for whatever binds a texture next
    shader.SetUniformInt("uBackgroundImage", 1);
    shader.SetUniformVec2("uImagePadding", paddingUV);
    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, _backgroundImageTextureID);
    shader.SetUniformVec2("uImageCoverage", getCoverage(_backgroundImageFit, size - 2.0f * Vector2(_backgroundImagePadding), _backgroundImageTextureID)); //fitted inside the padding
    shader.SetUniformInt("uImageRepeat", ImageFit::Repeat == _backgroundImageFit ? 1 : 0);
    shader.SetUniformInt("uImagePremultiplied", _isBackgroundImagePremultiplied ? 1 : 0);
    glActiveTexture(GL_TEXTURE0);
}

void RetroFuturaGUI::FillStyle::uploadMask(Shader& shader, const Vector2& size) const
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

RetroFuturaGUI::Vector2 RetroFuturaGUI::FillStyle::getCoverage(const ImageFit fit, const Vector2& size, const u32 texture)
{
    if(ImageFit::Stretch == fit)
        return Vector2(1.0f);

    const IntVector2 storedSize { TextureSizes::Get(texture) };
    const GLint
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

void RetroFuturaGUI::FillStyle::uploadRaster(Shader& shader, const f32 seconds)
{
    _rasterAnimationOffset += _rasterAnimationSpeed * seconds;

    // The width transfer, the cell size, the primary color, the angle and the animation drive every pattern, so they go up whichever one is selected. Each pattern then adds only the uniforms it owns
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

RetroFuturaGUI::FillStyle::~FillStyle()
{
    glDeleteTextures(1, &_windowBehindTextureID); //0 is ignored
}

void RetroFuturaGUI::FillStyle::captureWindowBehind(const Matrix4& placement)
{
    if(0 == (_shaderFeatureDIP & (ShaderFeatures::Pixelate | ShaderFeatures::Crt)))
        return;

    GLint viewport[4] { 0, 0, 1, 1 };
    glGetIntegerv(GL_VIEWPORT, viewport);
    _windowBehindViewportSize = Vector2(static_cast<f32>(viewport[2]), static_cast<f32>(viewport[3]));
    _windowBehindPlacement = placement;

    //The quad's corners in the window. A corner behind the eye leaves the box unknown, so the whole window is copied
    Vector2
        lowest { std::numeric_limits<f32>::max() },
        highest { std::numeric_limits<f32>::lowest() };
    bool isBehindEye { false };

    for(const Vector2 corner : { Vector2(-0.5f, -0.5f), Vector2(0.5f, -0.5f), Vector2(0.5f, 0.5f), Vector2(-0.5f, 0.5f) })
    {
        const Vector4 clipPosition { placement * Vector4(corner, 0.0f, 1.0f) };

        if(0.0f >= clipPosition._W)
        {
            isBehindEye = true;
            break;
        }

        const Vector2 windowPosition { (clipPosition.GetXY() / clipPosition._W * 0.5f + 0.5f) * _windowBehindViewportSize };
        lowest = Vector2::Minimum(lowest, windowPosition);
        highest = Vector2::Maximum(highest, windowPosition);
    }

    if(isBehindEye)
    {
        lowest = Vector2(0.0f);
        highest = _windowBehindViewportSize;
    }

    //A block and the displacement wider all round, so an edge block or a pulled channel finds what lies behind it
    const f32 margin { _pixelateBlockSize + std::abs(_crtEffect._ChannelDisplacement) + 1.0f };
    const IntVector2
        regionStart { IntVector2::Clamp(IntVector2((lowest - margin).GetFloor()), IntVector2(0), IntVector2(viewport[2], viewport[3])) },
        regionEnd { IntVector2::Clamp(IntVector2((highest + margin).GetCeiling()), IntVector2(0), IntVector2(viewport[2], viewport[3])) },
        regionSize { regionEnd - regionStart };
    _windowBehindRegion = Vector4(Vector2(regionStart), Vector2(regionSize));

    if(0 >= regionSize._X || 0 >= regionSize._Y)
        return;

    //Unit 4, apart from the glyphs, the image, the glass and the mask
    glActiveTexture(GL_TEXTURE4);

    if(0 == _windowBehindTextureID)
        glGenTextures(1, &_windowBehindTextureID);

    glBindTexture(GL_TEXTURE_2D, _windowBehindTextureID);

    if(regionSize._X > _windowBehindTextureSize._X || regionSize._Y > _windowBehindTextureSize._Y)
    {
        _windowBehindTextureSize = IntVector2::Maximum(_windowBehindTextureSize, regionSize);
        TextureSizes::Upload(GL_RGBA8, _windowBehindTextureSize._X, _windowBehindTextureSize._Y, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST); //each block shows one pixel, unblended
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    }

    glCopyTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, regionStart._X, regionStart._Y, regionSize._X, regionSize._Y);
    glActiveTexture(GL_TEXTURE0);
}

void RetroFuturaGUI::FillStyle::uploadWindowBehind(Shader& shader) const
{
    shader.SetUniformInt("uWindowBehindTexture", 4);
    glActiveTexture(GL_TEXTURE4);
    glBindTexture(GL_TEXTURE_2D, _windowBehindTextureID);
    glActiveTexture(GL_TEXTURE0);
    shader.SetUniformVec4("uWindowBehindRegion", _windowBehindRegion);
    shader.SetUniformVec2("uWindowBehindTextureSize", Vector2(_windowBehindTextureSize));
    shader.SetUniformFloat("uPixelateBlockSize", _pixelateBlockSize);
    shader.SetUniformFloat("uCrtChannelDisplacement", _crtEffect._ChannelDisplacement);
    shader.SetUniformFloat("uCrtScanlineWidth", _crtEffect._ScanlineWidth);
    shader.SetUniformFloat("uCrtScanlineAlpha", _crtEffect._ScanlineAlpha);
    shader.SetUniformMat4("uWindowBehindPlacement", _windowBehindPlacement);
    shader.SetUniformVec2("uWindowBehindViewportSize", _windowBehindViewportSize);
}