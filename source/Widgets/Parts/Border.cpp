#include "Border.hpp"
#include "Background.hpp"
#include "ResourceManager.hpp"
#include <utility>

RetroFuturaGUI::Border::Border(Projection* projection, BorderHooks hooks)
    : IWidgetDecoration(projection, std::move(hooks._OnCornerRadiiChange)), _onWidthChange(std::move(hooks._OnWidthChange))
{
    _borderFrame = std::make_unique<Frame>(_projection);
    _shadowRectangle = std::make_unique<ShadowRectangle>(_projection, &_dropShadow);
    _glowRectangle = std::make_unique<GlowRectangle>(_projection, &_glow);
    _innerGlowRectangle = std::make_unique<InnerGlowRectangle>(_projection, &_innerGlow);
    _builtInColors[static_cast<uSize>(ColorState::Enabled)] = { Vector4(0.25f, 0.25f, 0.25f, 1.0f) };
    _builtInColors[static_cast<uSize>(ColorState::Disabled)] = { Vector4(0.2f, 0.2f, 0.2f, 1.0f) };
    _builtInColors[static_cast<uSize>(ColorState::Clicked)] = { Vector4(0.3f, 0.3f, 1.3f, 1.0f) };
    _builtInColors[static_cast<uSize>(ColorState::Hover)] = { Vector4(0.275f, 0.275f, 0.275f, 1.0f) };
    _builtInWidth = _borderFrame->GetBorderWidth();
    setColors();
}

void RetroFuturaGUI::Border::Draw()
{
    if(!_borderFrame)
        return;

    followStyles();
    drawShadow();
    drawGlow();
    _borderFrame->Draw();
    drawInnerGlow();
    drawBackgroundGlow();
}

void RetroFuturaGUI::Border::setCornerShape()
{
    if(!_borderFrame)
        return;

    _borderFrame->SetCornerRadii(getDrawnCornerRadii());
    _borderFrame->SetCutCorners(_cutCorners);
    _borderFrame->SetSkew(_skew);
}

void RetroFuturaGUI::Border::SetTransitionSettings(const TransitionSettings* settings)
{
    if(!_borderFrame)
        return;

    _borderFrame->SetTransitionSettings(settings);
    _dropShadow.SetTransitionSettings(settings);
    _glow.SetTransitionSettings(settings);
    _innerGlow.SetTransitionSettings(settings);
}

void RetroFuturaGUI::Border::SetSize(const Vector2& size)
{
    if(!_borderFrame)
        return;

    _borderFrame->SetSize(size);
}

void RetroFuturaGUI::Border::SetPosition(const Vector3& position)
{
    if(!_borderFrame)
        return;

    _borderFrame->SetPosition(position);
}

void RetroFuturaGUI::Border::SetRotation(const Vector3& rotation)
{
    if(!_borderFrame)
        return;

    _borderFrame->SetRotation(rotation);
}

RetroFuturaGUI::Vector2 RetroFuturaGUI::Border::GetSize() const
{
    if(!_borderFrame)
        return Vector2(0.0f);

    return _borderFrame->GetSize();
}

RetroFuturaGUI::Vector3 RetroFuturaGUI::Border::GetPosition() const
{
    if(!_borderFrame)
        return Vector3(0.0f);

    return _borderFrame->GetPosition();
}

RetroFuturaGUI::Vector3 RetroFuturaGUI::Border::GetRotation() const
{
    if(!_borderFrame)
        return Vector3(0.0f);

    return _borderFrame->GetRotation();
}

const std::vector<RetroFuturaGUI::Vector4>& RetroFuturaGUI::Border::GetColors(const ColorState state) const
{
    return getOwnColors(state);
}

void RetroFuturaGUI::Border::SetFillType(const FillType fillType)
{
    _shader._FillType.Set(fillType);
    setShader();
}

RetroFuturaGUI::FillType RetroFuturaGUI::Border::GetFillType() const
{
    return _shader._FillType.GetShownOr(ShaderLayers::DefaultFillType);
}

void RetroFuturaGUI::Border::SetGradientOffset(const f32 gradientOffset)
{
    _shader._GradientOffset.Set(gradientOffset);
    setShader();
}

f32 RetroFuturaGUI::Border::GetGradientOffset() const
{
    return _shader._GradientOffset.GetShownOr(ShaderLayers::DefaultGradientOffset);
}

void RetroFuturaGUI::Border::SetGradientAnimationSpeed(const f32 animationSpeed)
{
    _shader._GradientAnimationSpeed.Set(animationSpeed);
    setShader();
}

f32 RetroFuturaGUI::Border::GetGradientAnimationSpeed() const
{
    return _shader._GradientAnimationSpeed.GetShownOr(ShaderLayers::DefaultGradientAnimationSpeed);
}

void RetroFuturaGUI::Border::SetGradientDegree(const f32 degree)
{
    _shader._GradientDegree.Set(degree);
    setShader();
}

f32 RetroFuturaGUI::Border::GetGradientDegree() const
{
    return _shader._GradientDegree.GetShownOr(ShaderLayers::DefaultGradientDegree);
}

void RetroFuturaGUI::Border::SetGradientRotationSpeed(const f32 rotationSpeed)
{
    _shader._GradientRotationSpeed.Set(rotationSpeed);
    setShader();
}

f32 RetroFuturaGUI::Border::GetGradientRotationSpeed() const
{
    return _shader._GradientRotationSpeed.GetShownOr(ShaderLayers::DefaultGradientRotationSpeed);
}

void RetroFuturaGUI::Border::SetWindowImageTextureID(const u32 textureID)
{
    _shader._WindowImageTextureID.Set(textureID);
    setShader();
}

u32 RetroFuturaGUI::Border::GetWindowImageTextureID() const
{
    return _shader._WindowImageTextureID.GetShownOr(ShaderLayers::DefaultWindowImageTextureID);
}

void RetroFuturaGUI::Border::SetRasterPattern(const RasterPattern rasterPattern)
{
    _shader._RasterPattern.Set(rasterPattern);
    setShader();
}

RetroFuturaGUI::RasterPattern RetroFuturaGUI::Border::GetRasterPattern() const
{
    return _shader._RasterPattern.GetShownOr(ShaderLayers::DefaultRasterPattern);
}

void RetroFuturaGUI::Border::SetPrimaryRasterColor(const Vector4& color)
{
    _shader._PrimaryRasterColor.Set(color);
    setShader();
}

const RetroFuturaGUI::Vector4& RetroFuturaGUI::Border::GetPrimaryRasterColor() const
{
    return _shader._PrimaryRasterColor.GetShownOr(ShaderLayers::DefaultPrimaryRasterColor);
}

void RetroFuturaGUI::Border::SetSecondaryRasterColor(const Vector4& color)
{
    _shader._SecondaryRasterColor.Set(color);
    setShader();
}

const RetroFuturaGUI::Vector4& RetroFuturaGUI::Border::GetSecondaryRasterColor() const
{
    return _shader._SecondaryRasterColor.GetShownOr(ShaderLayers::DefaultSecondaryRasterColor);
}

void RetroFuturaGUI::Border::SetRasterSpacing(const f32 spacing)
{
    _shader._RasterSpacing.Set(spacing);
    setShader();
}

f32 RetroFuturaGUI::Border::GetRasterSpacing() const
{
    return _shader._RasterSpacing.GetShownOr(ShaderLayers::DefaultRasterSpacing);
}

void RetroFuturaGUI::Border::SetRasterDegree(const f32 degree)
{
    _shader._RasterDegree.Set(degree);
    setShader();
}

f32 RetroFuturaGUI::Border::GetRasterDegree() const
{
    return _shader._RasterDegree.GetShownOr(ShaderLayers::DefaultRasterDegree);
}

void RetroFuturaGUI::Border::SetPrimaryRasterWidthTransfer(std::span<const f32> widthTransfer)
{
    _shader._PrimaryRasterWidthTransfer.Set(std::vector(widthTransfer.begin(), widthTransfer.end()));
    setShader();
}

std::span<const f32> RetroFuturaGUI::Border::GetPrimaryRasterWidthTransfer() const
{
    return _shader._PrimaryRasterWidthTransfer.GetShownOr(ShaderLayers::DefaultPrimaryRasterWidthTransfer);
}

void RetroFuturaGUI::Border::SetDotTransparencyTransfer(const f32 transparencyTransfer)
{
    _shader._DotTransparencyTransfer.Set(transparencyTransfer);
    setShader();
}

f32 RetroFuturaGUI::Border::GetDotTransparencyTransfer() const
{
    return _shader._DotTransparencyTransfer.GetShownOr(ShaderLayers::DefaultDotTransparencyTransfer);
}

void RetroFuturaGUI::Border::SetRasterAnimationSpeed(const f32 animationSpeed)
{
    _shader._RasterAnimationSpeed.Set(animationSpeed);
    setShader();
}

f32 RetroFuturaGUI::Border::GetRasterAnimationSpeed() const
{
    return _shader._RasterAnimationSpeed.GetShownOr(ShaderLayers::DefaultRasterAnimationSpeed);
}

void RetroFuturaGUI::Border::SetRasterAnimationSpeed(const f32 animationSpeed, const ColorState state)
{
    setStateRasterAnimationSpeed(animationSpeed, state);
}

void RetroFuturaGUI::Border::setElementRasterAnimationSpeed(const f32 animationSpeed)
{
    if(!_borderFrame)
        return;

    _borderFrame->SetRasterAnimationSpeed(animationSpeed);
}

void RetroFuturaGUI::Border::resetElementRasterAnimation()
{
    if(!_borderFrame)
        return;

    _borderFrame->ResetRasterAnimation();
}

void RetroFuturaGUI::Border::setColors()
{
    if(!_borderFrame)
        return;

    _borderFrame->SetColors(GetShownColors(getShownState()));

    _dropShadow.SetColorState(getShownState());
    _glow.SetColorState(getShownState());
    _innerGlow.SetColorState(getShownState());
    followStateRasterAnimationSpeed();
}

void RetroFuturaGUI::Border::SetWidth(const f32 borderWidth)
{
    _ownWidth = borderWidth;
    resolveWidth();
}

bool RetroFuturaGUI::Border::resetPartSetting(const StyleSetting setting)
{
    if(StyleSetting::Image == setting)
    {
        _image.Reset();
        setShader();
        return true;
    }

    if(StyleSetting::Width != setting)
        return false;

    _ownWidth.reset();
    resolveWidth();
    return true;
}

void RetroFuturaGUI::Border::SetImage(std::string_view imagePath)
{
    _image.Set(std::string(imagePath));
    setShader();
}

u32 RetroFuturaGUI::Border::GetImageTextureID() const
{
    if(!_borderImage)
        return 0;

    return _borderImage->GetID();
}

void RetroFuturaGUI::Border::SetImageFit(const ImageFit fit)
{
    _shader._ImageFit.Set(fit);
    setShader();
}

RetroFuturaGUI::ImageFit RetroFuturaGUI::Border::GetImageFit() const
{
    return _shader._ImageFit.GetShownOr(ShaderLayers::DefaultImageFit);
}

void RetroFuturaGUI::Border::loadImage(std::string_view imagePath)
{
    if(!_borderFrame)
        return;

    _borderImage = imagePath.empty() ? nullptr : ResourceManager::GetTexture(imagePath);

    if(!_borderImage)
    {
        _borderFrame->SetBackgroundImageTextureID(0); //0 shows none, rather than a picture set before.
        return;
    }

    _borderFrame->SetBackgroundImageTextureID(_borderImage->GetID());
}

void RetroFuturaGUI::Border::SetBuiltInWidth(const StyleKey&, const f32 borderWidth)
{
    _builtInWidth = borderWidth;
    resolveWidth();
}

void RetroFuturaGUI::Border::restyle()
{
    IWidgetDecoration::restyle();
    resolveWidth();
    _dropShadow.followFlavors(_flavors, _stylePart);
    _glow.followFlavors(_flavors, _stylePart);
    _innerGlow.followFlavors(_flavors, _stylePart);
}

void RetroFuturaGUI::Border::resolveWidth()
{
    if(!_borderFrame)
        return;

    //A border without a widget's flavors (a sub-part, a window's) goes from its own width straight to its built-in one.
    const f32 width { _ownWidth.value_or(_flavors ? StylingManager::FindWidth(getFlavors(), _stylePart).value_or(_builtInWidth) : _builtInWidth) };

    if(width == _borderFrame->GetBorderWidth())
        return;

    _borderFrame->SetBorderWidth(width);

    if(!_onWidthChange)
        return;

    _onWidthChange();
}

void RetroFuturaGUI::Border::SetGaps(std::span<const BorderGap> gaps)
{
    _shader._BorderGaps.Set(std::vector(gaps.begin(), gaps.end()));
    setShader();
}

const std::vector<RetroFuturaGUI::BorderGap>& RetroFuturaGUI::Border::GetGaps() const
{
    return _shader._BorderGaps.GetShownOr(ShaderLayers::DefaultBorderGaps);
}

f32 RetroFuturaGUI::Border::GetWidth() const
{
    if(!_borderFrame)
        return 0.0f;

    return _borderFrame->GetBorderWidth();
}

RetroFuturaGUI::DropShadow& RetroFuturaGUI::Border::GetDropShadow()
{
    return _dropShadow;
}

const RetroFuturaGUI::DropShadow& RetroFuturaGUI::Border::GetDropShadow() const
{
    return _dropShadow;
}

void RetroFuturaGUI::Border::drawShadow()
{
    if(!_borderFrame)
        return;

    if(!_shadowRectangle)
        return;

    if(!_dropShadow.IsShown())
        return;

    _shadowRectangle->SetCaster(ShadowCaster
    {
        ._Size = _borderFrame->GetSize(),
        ._Position = _borderFrame->GetPosition(),
        ._CornerRadii = _borderFrame->GetShownCornerRadii(),
        ._CutCorners = _borderFrame->GetCutCorners(),
        ._Skew = _borderFrame->GetSkew(),
        ._RingWidth = _borderFrame->GetBorderWidth()
    });
    _shadowRectangle->Draw();
}

RetroFuturaGUI::Glow& RetroFuturaGUI::Border::GetGlow()
{
    return _glow;
}

const RetroFuturaGUI::Glow& RetroFuturaGUI::Border::GetGlow() const
{
    return _glow;
}

void RetroFuturaGUI::Border::EnableGlowOverBackground(const bool enable)
{
    _isGlowOverBackground = enable;
}

bool RetroFuturaGUI::Border::IsGlowOverBackgroundEnabled() const
{
    return _isGlowOverBackground;
}

void RetroFuturaGUI::Border::drawGlow()
{
    if(!_borderFrame)
        return;

    if(!_glowRectangle)
        return;

    if(!_glow.isDrawn())
        return;

    const Vector3 position { _borderFrame->GetPosition().GetXY(), _borderFrame->GetPosition()._Z - _glowDepthOffset };
    _glowRectangle->SetCaster(ShadowCaster
    {
        ._Size = _borderFrame->GetSize(),
        ._Position = position,
        ._CornerRadii = _borderFrame->GetShownCornerRadii(),
        ._CutCorners = _borderFrame->GetCutCorners(),
        ._Skew = _borderFrame->GetSkew(),
        ._RingWidth = _borderFrame->GetBorderWidth(),
        ._Opacity = _borderFrame->GetLowestAlpha()
    }, GlowEdge::Outer);
    _glowRectangle->Draw();
}

void RetroFuturaGUI::Border::drawInwardGlow(const f32 depth)
{
    if(!_borderFrame)
        return;

    if(!_glowRectangle)
        return;

    if(!_glow.isDrawn())
        return;

    if(!_hasBackgroundGap)
        return;

    const Vector3 position { _borderFrame->GetPosition().GetXY(), depth };
    _glowRectangle->SetCaster(ShadowCaster
    {
        ._Size = _borderFrame->GetSize(),
        ._Position = position,
        ._CornerRadii = _borderFrame->GetShownCornerRadii(),
        ._CutCorners = _borderFrame->GetCutCorners(),
        ._Skew = _borderFrame->GetSkew(),
        ._RingWidth = _borderFrame->GetBorderWidth(),
        ._Opacity = _borderFrame->GetLowestAlpha() //the background draws it before the frame, as the window does in its gap
    }, GlowEdge::Inner);
    _glowRectangle->Draw();
}

void RetroFuturaGUI::Border::drawBackgroundGlow()
{
    if(!_borderFrame)
        return;

    if(!_linkedBackground)
        return;

    if(!_linkedBackground->_isGlowOverBorder)
        return;

    _linkedBackground->drawGlow(_borderFrame->GetPosition()._Z + _coverDepthOffset, false); //the fill is drawn already
}

RetroFuturaGUI::InnerGlow& RetroFuturaGUI::Border::GetInnerGlow()
{
    return _innerGlow;
}

const RetroFuturaGUI::InnerGlow& RetroFuturaGUI::Border::GetInnerGlow() const
{
    return _innerGlow;
}

void RetroFuturaGUI::Border::drawInnerGlow()
{
    if(!_borderFrame)
        return;

    if(!_innerGlowRectangle)
        return;

    if(!_innerGlow.isDrawn())
        return;

    _innerGlowRectangle->SetCaster(ShadowCaster
    {
        ._Size = _borderFrame->GetSize(),
        ._Position = _borderFrame->GetPosition() + Vector3(0.0f, 0.0f, _innerGlowDepthOffset),
        ._CornerRadii = _borderFrame->GetShownCornerRadii(),
        ._CutCorners = _borderFrame->GetCutCorners(),
        ._Skew = _borderFrame->GetSkew(),
        ._RingWidth = _borderFrame->GetBorderWidth()
    });
    _innerGlowRectangle->Draw();
}

void RetroFuturaGUI::Border::SetGlassNoise(const GlassNoise& noise)
{
    _shader._GlassNoise.Set(noise);
    setShader();
}

const RetroFuturaGUI::GlassNoise& RetroFuturaGUI::Border::GetGlassNoise() const
{
    return _shader._GlassNoise.GetShownOr(ShaderLayers::DefaultGlassNoise);
}

void RetroFuturaGUI::Border::setShader()
{
    if(!_borderFrame)
        return;

    _shader.Apply(*_borderFrame, getFlavors(), nullptr != _flavors, _stylePart);
    followStateRasterAnimationSpeed();

    //The picture goes by its path. Loading it is the border's job, not its frame's
    if(std::string* path { _image.Resolve(getFlavors(), nullptr != _flavors, _stylePart, std::string {}, [](const FlavorPart& style) -> const std::optional<std::string>& { return style.GetImage(); }) })
        loadImage(*path);
}