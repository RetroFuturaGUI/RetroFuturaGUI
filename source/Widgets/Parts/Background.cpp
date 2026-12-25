#include "Background.hpp"
#include "Border.hpp"
#include "IWidgetDecoration.hpp"
#include "IncludeHelper.hpp"
#include "ResourceManager.hpp"
#include <algorithm>
#include <cctype>
#include <memory>
#include <utility>

RetroFuturaGUI::Background::Background(Projection* projection, BackgroundHooks hooks)
    : IWidgetDecoration(projection, std::move(hooks._OnCornerRadiiChange))
{
    _backgroundPlane = std::make_unique<Plane>(_projection);
    _shadowRectangle = std::make_unique<ShadowRectangle>(_projection, &_dropShadow);
    _glowRectangle = std::make_unique<GlowRectangle>(_projection, &_glow);
    _innerGlowRectangle = std::make_unique<InnerGlowRectangle>(_projection, &_innerGlow);
    setColors();
}

void RetroFuturaGUI::Background::Draw()
{
    if(!_backgroundPlane)
        return;

    followStyles();
    cutBorderGaps();
    drawShadow();
    drawBorderGlow(false); //under the fill, showing in the gap

    if(!isGlowDrawnByBorder())
        drawGlow(_backgroundPlane->GetPosition()._Z - _glowDepthOffset, true);

    _backgroundPlane->Draw();
    drawSvg();
    drawInnerGlow();
    drawBorderGlow(true);
}

void RetroFuturaGUI::Background::cutBorderGaps()
{
    if(!_backgroundPlane)
        return;

    if(!_innerGlowRectangle)
        return;

    const Frame* frame { (_linkedBorder && !_linkedBorder->_hasBackgroundGap) ? _linkedBorder->_borderFrame.get() : nullptr };
    const std::span<const Vector4> gaps { frame ? frame->GetPackedBorderGaps() : std::span<const Vector4> {} };
    _borderGapCutouts.clear();

    //Only the gaps marked to cut the background (BorderGap::_CutsBackground, bit 3 of the packed edge): a dashed border keeps it whole.
    for(const Vector4& gap : gaps)
        if(0 != (static_cast<i32>(gap._X + 0.5f) & 8))
            _borderGapCutouts.push_back(gap);

    const f32 depth { frame ? frame->GetBorderWidth() : 0.0f };
    _backgroundPlane->SetEdgeCutouts(_borderGapCutouts, depth);
    _innerGlowRectangle->SetEdgeCutouts(_borderGapCutouts, depth);
}

void RetroFuturaGUI::Background::setCornerShape()
{
    if(!_backgroundPlane)
        return;

    _backgroundPlane->SetCornerRadii(getDrawnCornerRadii());
    _backgroundPlane->SetCutCorners(_cutCorners);
    _backgroundPlane->SetSkew(_skew);
}

void RetroFuturaGUI::Background::SetTransitionSettings(const TransitionSettings* settings)
{
    if(!_backgroundPlane)
        return;

    _backgroundPlane->SetTransitionSettings(settings);
    _dropShadow.SetTransitionSettings(settings);
    _glow.SetTransitionSettings(settings);
    _innerGlow.SetTransitionSettings(settings);
}

void RetroFuturaGUI::Background::SetSize(const Vector2& size)
{
    _size = size;
    applyInset();
}

void RetroFuturaGUI::Background::SetPosition(const Vector3& position)
{
    _position = position;
    applyInset();
}

void RetroFuturaGUI::Background::SetRotation(const Vector3& rotation)
{
    if(!_backgroundPlane)
        return;

    _backgroundPlane->SetRotation(rotation);
}

RetroFuturaGUI::Vector2 RetroFuturaGUI::Background::GetSize() const
{
    return _size;
}

RetroFuturaGUI::Vector3 RetroFuturaGUI::Background::GetPosition() const
{
    return _position;
}

RetroFuturaGUI::Vector3 RetroFuturaGUI::Background::GetRotation() const
{
    if(!_backgroundPlane)
        return Vector3(0.0f);

    return _backgroundPlane->GetRotation();
}

void RetroFuturaGUI::Background::SetGradientOffset(const f32 gradientOffset)
{
    _shader._GradientOffset.Set(gradientOffset);
    setShader();
}

f32 RetroFuturaGUI::Background::GetGradientOffset() const
{
    return _shader._GradientOffset.GetShownOr(ShaderLayers::DefaultGradientOffset);
}

void RetroFuturaGUI::Background::SetGradientAnimationSpeed(const f32 animationSpeed)
{
    _shader._GradientAnimationSpeed.Set(animationSpeed);
    setShader();
}

f32 RetroFuturaGUI::Background::GetGradientAnimationSpeed() const
{
    return _shader._GradientAnimationSpeed.GetShownOr(ShaderLayers::DefaultGradientAnimationSpeed);
}

void RetroFuturaGUI::Background::SetGradientDegree(const f32 degree)
{
    _shader._GradientDegree.Set(degree);
    setShader();
}

f32 RetroFuturaGUI::Background::GetGradientDegree() const
{
    return _shader._GradientDegree.GetShownOr(ShaderLayers::DefaultGradientDegree);
}

void RetroFuturaGUI::Background::SetGradientRotationSpeed(const f32 rotationSpeed)
{
    _shader._GradientRotationSpeed.Set(rotationSpeed);
    setShader();
}

f32 RetroFuturaGUI::Background::GetGradientRotationSpeed() const
{
    return _shader._GradientRotationSpeed.GetShownOr(ShaderLayers::DefaultGradientRotationSpeed);
}

const std::vector<RetroFuturaGUI::Vector4>& RetroFuturaGUI::Background::GetColors(const ColorState state) const
{
    return getOwnColors(state);
}

void RetroFuturaGUI::Background::SetFillType(const FillType fillType)
{
    _shader._FillType.Set(fillType);
    setShader();
}

RetroFuturaGUI::FillType RetroFuturaGUI::Background::GetFillType() const
{
    return _shader._FillType.GetShownOr(ShaderLayers::DefaultFillType);
}

void RetroFuturaGUI::Background::SetGaps(const BackgroundGap& gap)
{
    _shader._BackgroundGaps.Set(gap);
    setShader();
}

const RetroFuturaGUI::BackgroundGap& RetroFuturaGUI::Background::GetGaps() const
{
    return _shader._BackgroundGaps.GetShownOr(ShaderLayers::DefaultBackgroundGaps);
}

void RetroFuturaGUI::Background::SetWindowImageTextureID(const u32 textureID)
{
    _shader._WindowImageTextureID.Set(textureID);
    setShader();
}

u32 RetroFuturaGUI::Background::GetWindowImageTextureID() const
{
    return _shader._WindowImageTextureID.GetShownOr(ShaderLayers::DefaultWindowImageTextureID);
}

void RetroFuturaGUI::Background::SetRasterPattern(const RasterPattern rasterPattern)
{
    _shader._RasterPattern.Set(rasterPattern);
    setShader();
}

RetroFuturaGUI::RasterPattern RetroFuturaGUI::Background::GetRasterPattern() const
{
    return _shader._RasterPattern.GetShownOr(ShaderLayers::DefaultRasterPattern);
}

void RetroFuturaGUI::Background::SetPrimaryRasterColor(const Vector4& color)
{
    _shader._PrimaryRasterColor.Set(color);
    setShader();
}

const RetroFuturaGUI::Vector4& RetroFuturaGUI::Background::GetPrimaryRasterColor() const
{
    return _shader._PrimaryRasterColor.GetShownOr(ShaderLayers::DefaultPrimaryRasterColor);
}

void RetroFuturaGUI::Background::SetSecondaryRasterColor(const Vector4& color)
{
    _shader._SecondaryRasterColor.Set(color);
    setShader();
}

const RetroFuturaGUI::Vector4& RetroFuturaGUI::Background::GetSecondaryRasterColor() const
{
    return _shader._SecondaryRasterColor.GetShownOr(ShaderLayers::DefaultSecondaryRasterColor);
}

void RetroFuturaGUI::Background::SetRasterSpacing(const f32 spacing)
{
    _shader._RasterSpacing.Set(spacing);
    setShader();
}

f32 RetroFuturaGUI::Background::GetRasterSpacing() const
{
    return _shader._RasterSpacing.GetShownOr(ShaderLayers::DefaultRasterSpacing);
}

void RetroFuturaGUI::Background::SetRasterDegree(const f32 degree)
{
    _shader._RasterDegree.Set(degree);
    setShader();
}

f32 RetroFuturaGUI::Background::GetRasterDegree() const
{
    return _shader._RasterDegree.GetShownOr(ShaderLayers::DefaultRasterDegree);
}

void RetroFuturaGUI::Background::SetPrimaryRasterWidthTransfer(std::span<const f32> widthTransfer)
{
    _shader._PrimaryRasterWidthTransfer.Set(std::vector(widthTransfer.begin(), widthTransfer.end()));
    setShader();
}

std::span<const f32> RetroFuturaGUI::Background::GetPrimaryRasterWidthTransfer() const
{
    return _shader._PrimaryRasterWidthTransfer.GetShownOr(ShaderLayers::DefaultPrimaryRasterWidthTransfer);
}

void RetroFuturaGUI::Background::SetDotTransparencyTransfer(const f32 transparencyTransfer)
{
    _shader._DotTransparencyTransfer.Set(transparencyTransfer);
    setShader();
}

f32 RetroFuturaGUI::Background::GetDotTransparencyTransfer() const
{
    return _shader._DotTransparencyTransfer.GetShownOr(ShaderLayers::DefaultDotTransparencyTransfer);
}

void RetroFuturaGUI::Background::SetRasterAnimationSpeed(const f32 animationSpeed)
{
    _shader._RasterAnimationSpeed.Set(animationSpeed);
    setShader();
}

f32 RetroFuturaGUI::Background::GetRasterAnimationSpeed() const
{
    return _shader._RasterAnimationSpeed.GetShownOr(ShaderLayers::DefaultRasterAnimationSpeed);
}

void RetroFuturaGUI::Background::SetRasterAnimationSpeed(const f32 animationSpeed, const ColorState state)
{
    setStateRasterAnimationSpeed(animationSpeed, state);
}

void RetroFuturaGUI::Background::setElementRasterAnimationSpeed(const f32 animationSpeed)
{
    if(!_backgroundPlane)
        return;

    _backgroundPlane->SetRasterAnimationSpeed(animationSpeed);
}

void RetroFuturaGUI::Background::resetElementRasterAnimation()
{
    if(!_backgroundPlane)
        return;

    _backgroundPlane->ResetRasterAnimation();
}

void RetroFuturaGUI::Background::SetFogAlpha(const f32 alpha)
{
    _shader._FogAlpha.Set(alpha);
    setShader();
}

f32 RetroFuturaGUI::Background::GetFogAlpha() const
{
    return _shader._FogAlpha.GetShownOr(ShaderLayers::DefaultFogAlpha);
}

void RetroFuturaGUI::Background::SetFogSpeed(const f32 speed)
{
    _shader._FogSpeed.Set(speed);
    setShader();
}

f32 RetroFuturaGUI::Background::GetFogSpeed() const
{
    return _shader._FogSpeed.GetShownOr(ShaderLayers::DefaultFogSpeed);
}

void RetroFuturaGUI::Background::SetFogDensity(std::span<const f32> density)
{
    _shader._FogDensity.Set(std::vector(density.begin(), density.end()));
    setShader();
}

std::span<const f32> RetroFuturaGUI::Background::GetFogDensity() const
{
    return _shader._FogDensity.GetShownOr(ShaderLayers::DefaultFogDensity);
}

void RetroFuturaGUI::Background::SetFogClearing(const f32 clearing)
{
    _shader._FogClearing.Set(clearing);
    setShader();
}

f32 RetroFuturaGUI::Background::GetFogClearing() const
{
    return _shader._FogClearing.GetShownOr(ShaderLayers::DefaultFogClearing);
}

void RetroFuturaGUI::Background::SetImage(std::string_view imagePath)
{
    _image.Set(std::string(imagePath));
    setShader();
}

void RetroFuturaGUI::Background::loadImage(std::string_view imagePath)
{
    if(!_backgroundPlane)
        return;

    if(imagePath.empty())
    {
        _backgroundSvg.reset();
        _backgroundImage = nullptr;
        _backgroundPlane->SetBackgroundImageTextureID(0);
        return;
    }

    if(isSvgPath(imagePath))
    {
        _backgroundImage = nullptr;
        _backgroundPlane->SetBackgroundImageTextureID(0);
        _backgroundSvg = ResourceManager::CreateSvgTexture(imagePath, &_backgroundPlane->GetProjection());
        return;
    }

    _backgroundSvg.reset();
    _backgroundImage = ResourceManager::GetTexture(imagePath);

    if(!_backgroundImage)
        return;

    _backgroundPlane->SetBackgroundImageTextureID(_backgroundImage->GetID());
}

u32 RetroFuturaGUI::Background::GetImageTextureID() const
{
    if(!_backgroundImage)
        return 0;

    return _backgroundImage->GetID();
}

void RetroFuturaGUI::Background::SetImagePadding(const f32 padding)
{
    _shader._ImagePadding.Set(padding);
    setShader();
}

f32 RetroFuturaGUI::Background::GetImagePadding() const
{
    return _shader._ImagePadding.GetShownOr(ShaderLayers::DefaultImagePadding);
}

void RetroFuturaGUI::Background::SetImageFit(const ImageFit fit)
{
    _shader._ImageFit.Set(fit);
    setShader();
}

RetroFuturaGUI::ImageFit RetroFuturaGUI::Background::GetImageFit() const
{
    return _shader._ImageFit.GetShownOr(ShaderLayers::DefaultImageFit);
}

void RetroFuturaGUI::Background::SetMaskTextureID(const u32 textureID)
{
    _shader._MaskTextureID.Set(textureID);
    setShader();
}

u32 RetroFuturaGUI::Background::GetMaskTextureID() const
{
    return _shader._MaskTextureID.GetShownOr(ShaderLayers::DefaultMaskTextureID);
}

void RetroFuturaGUI::Background::SetMaskMode(const MaskMode mode)
{
    _shader._MaskMode.Set(mode);
    setShader();
}

RetroFuturaGUI::MaskMode RetroFuturaGUI::Background::GetMaskMode() const
{
    return _shader._MaskMode.GetShownOr(ShaderLayers::DefaultMaskMode);
}

void RetroFuturaGUI::Background::SetMaskFit(const ImageFit fit)
{
    _shader._MaskFit.Set(fit);
    setShader();
}

RetroFuturaGUI::ImageFit RetroFuturaGUI::Background::GetMaskFit() const
{
    return _shader._MaskFit.GetShownOr(ShaderLayers::DefaultMaskFit);
}

void RetroFuturaGUI::Background::SetImagePathFill(std::string_view name, const SvgPathFill& fill)
{
    if(!_backgroundSvg)
        return;

    _backgroundSvg->SetPathFill(name, fill);
}

void RetroFuturaGUI::Background::ClearImagePathFill(std::string_view name)
{
    if(!_backgroundSvg)
        return;

    _backgroundSvg->ClearPathFill(name);
}

void RetroFuturaGUI::Background::setColors()
{
    if(!_backgroundPlane)
        return;

    _backgroundPlane->SetColors(GetShownColors(getShownState()));

    _dropShadow.SetColorState(getShownState());
    _glow.SetColorState(getShownState());
    _innerGlow.SetColorState(getShownState());
    followStateRasterAnimationSpeed();
}

void RetroFuturaGUI::Background::drawSvg()
{
    if(!_backgroundPlane)
        return;

    if(!_backgroundSvg)
        return;

    //Widgets place _backgroundPlane themselves, so the SVG follows it here. SvgTexture rebuilds a matrix only for a value that changed
    const Vector2 size { Vector2::Maximum(_backgroundPlane->GetSize() - Vector2(_shader._ImagePadding.GetShown().value_or(0.0f) * 2.0f), Vector2()) };
    _backgroundSvg->SetSize(size);
    _backgroundSvg->SetPosition(_backgroundPlane->GetPosition() + Vector3(0.0f, 0.0f, 0.005f));
    _backgroundSvg->SetRotation(_backgroundPlane->GetRotation());
    _backgroundSvg->Draw();
}

bool RetroFuturaGUI::Background::isSvgPath(std::string_view path)
{
    constexpr std::string_view extension { ".svg" };

    if(path.size() < extension.size())
        return false;

    const std::string_view end { path.substr(path.size() - extension.size()) };

    return std::equal(end.begin(), end.end(), extension.begin(), [](const char left, const char right)
        {
            return std::tolower(static_cast<unsigned char>(left)) == right;
        });
}

void RetroFuturaGUI::Background::setInset(const Vector4& inset)
{
    _inset = inset;
    applyInset();
}

void RetroFuturaGUI::Background::applyInset()
{
    if(!_backgroundPlane)
        return;

    //The inset runs top, right, bottom, left, and y runs up, so a larger top inset moves the fill down
    const Vector2
        size { Vector2::Maximum(_size - Vector2(_inset._Y + _inset._W, _inset._X + _inset._Z), Vector2(0.0f)) },
        shift { (_inset._W - _inset._Y) * 0.5f, (_inset._Z - _inset._X) * 0.5f };

    _backgroundPlane->SetSize(size);
    _backgroundPlane->SetPosition(_position + Vector3(shift, 0.0f));
}

RetroFuturaGUI::DropShadow& RetroFuturaGUI::Background::GetDropShadow()
{
    return _dropShadow;
}

const RetroFuturaGUI::DropShadow& RetroFuturaGUI::Background::GetDropShadow() const
{
    return _dropShadow;
}

void RetroFuturaGUI::Background::drawShadow()
{
    if(!_backgroundPlane)
        return;

    if(!_shadowRectangle)
        return;

    if(!_dropShadow.IsShown())
        return;

    _shadowRectangle->SetCaster(ShadowCaster
    {
        ._Size = _backgroundPlane->GetSize(),
        ._Position = _backgroundPlane->GetPosition(),
        ._CornerRadii = _backgroundPlane->GetShownCornerRadii(),
        ._CutCorners = _backgroundPlane->GetCutCorners(),
        ._Skew = _backgroundPlane->GetSkew(),
        ._RingWidth = 0.0f
    });
    _shadowRectangle->Draw();
}

RetroFuturaGUI::Glow& RetroFuturaGUI::Background::GetGlow()
{
    return _glow;
}

const RetroFuturaGUI::Glow& RetroFuturaGUI::Background::GetGlow() const
{
    return _glow;
}

void RetroFuturaGUI::Background::EnableGlowOverBorder(const bool enable)
{
    _isGlowOverBorder = enable;
}

bool RetroFuturaGUI::Background::IsGlowOverBorderEnabled() const
{
    return _isGlowOverBorder;
}

void RetroFuturaGUI::Background::drawGlow(const f32 depth, const bool isUnderFill)
{
    if(!_backgroundPlane)
        return;

    if(!_glowRectangle)
        return;

    if(!_glow.isDrawn())
        return;

    const Vector3 position { _backgroundPlane->GetPosition().GetXY(), depth };
    _glowRectangle->SetCaster(ShadowCaster
    {
        ._Size = _backgroundPlane->GetSize(),
        ._Position = position,
        ._CornerRadii = _backgroundPlane->GetShownCornerRadii(),
        ._CutCorners = _backgroundPlane->GetCutCorners(),
        ._Skew = _backgroundPlane->GetSkew(),
        ._RingWidth = 0.0f,
        ._Opacity = isUnderFill ? _backgroundPlane->GetLowestAlpha() : 0.0f
    }, GlowEdge::Outer);
    _glowRectangle->Draw();
}

void RetroFuturaGUI::Background::drawBorderGlow(const bool isOver)
{
    if(!_backgroundPlane)
        return;

    if(!_linkedBorder)
        return;

    if(isOver != _linkedBorder->_isGlowOverBackground)
        return;

    _linkedBorder->drawInwardGlow(_backgroundPlane->GetPosition()._Z + (isOver ? _coverDepthOffset : -_coverDepthOffset));
}

bool RetroFuturaGUI::Background::isGlowDrawnByBorder() const
{
    return _linkedBorder != nullptr && _isGlowOverBorder;
}

RetroFuturaGUI::InnerGlow& RetroFuturaGUI::Background::GetInnerGlow()
{
    return _innerGlow;
}

const RetroFuturaGUI::InnerGlow& RetroFuturaGUI::Background::GetInnerGlow() const
{
    return _innerGlow;
}

void RetroFuturaGUI::Background::drawInnerGlow()
{
    if(!_backgroundPlane)
        return;

    if(!_innerGlowRectangle)
        return;

    if(!_innerGlow.isDrawn())
        return;

    _innerGlowRectangle->SetCaster(ShadowCaster
    {
        ._Size = _backgroundPlane->GetSize(),
        ._Position = _backgroundPlane->GetPosition() + Vector3(0.0f, 0.0f, _innerGlowDepthOffset),
        ._CornerRadii = _backgroundPlane->GetShownCornerRadii(),
        ._CutCorners = _backgroundPlane->GetCutCorners(),
        ._Skew = _backgroundPlane->GetSkew(),
        ._RingWidth = 0.0f
    });
    _innerGlowRectangle->Draw();
}

void RetroFuturaGUI::Background::SetGlassNoise(const GlassNoise& noise)
{
    _shader._GlassNoise.Set(noise);
    setShader();
}

const RetroFuturaGUI::GlassNoise& RetroFuturaGUI::Background::GetGlassNoise() const
{
    return _shader._GlassNoise.GetShownOr(ShaderLayers::DefaultGlassNoise);
}

void RetroFuturaGUI::Background::SetFogNoise(const FogNoise& noise)
{
    _shader._FogNoise.Set(noise);
    setShader();
}

const RetroFuturaGUI::FogNoise& RetroFuturaGUI::Background::GetFogNoise() const
{
    return _shader._FogNoise.GetShownOr(ShaderLayers::DefaultFogNoise);
}

void RetroFuturaGUI::Background::SetPixelateBlockSize(const f32 blockSize)
{
    _shader._PixelateBlockSize.Set(blockSize);
    setShader();
}

f32 RetroFuturaGUI::Background::GetPixelateBlockSize() const
{
    return _shader._PixelateBlockSize.GetShownOr(ShaderLayers::DefaultPixelateBlockSize);
}

void RetroFuturaGUI::Background::SetCrtEffect(const CrtEffect& crtEffect)
{
    _shader._CrtEffect.Set(crtEffect);
    setShader();
}

const RetroFuturaGUI::CrtEffect& RetroFuturaGUI::Background::GetCrtEffect() const
{
    return _shader._CrtEffect.GetShownOr(ShaderLayers::DefaultCrtEffect);
}

void RetroFuturaGUI::Background::setShader()
{
    if(!_backgroundPlane)
        return;

    _shader.Apply(*_backgroundPlane, getFlavors(), nullptr != _flavors, _stylePart);
    followStateRasterAnimationSpeed();

    //The image goes by its path: loading it is the background's job, not its element's.
    if(std::string* path { _image.Resolve(getFlavors(), nullptr != _flavors, _stylePart, std::string {}, [](const FlavorPart& style) -> const std::optional<std::string>& { return style.GetImage(); }) })
        loadImage(*path);
}

bool RetroFuturaGUI::Background::resetPartSetting(const StyleSetting setting)
{
    if(StyleSetting::Image != setting)
        return false;

    _image.Reset();
    setShader();
    return true;
}

void RetroFuturaGUI::Background::restyle()
{
    IWidgetDecoration::restyle();
    _dropShadow.followFlavors(_flavors, _stylePart);
    _glow.followFlavors(_flavors, _stylePart);
    _innerGlow.followFlavors(_flavors, _stylePart);
}