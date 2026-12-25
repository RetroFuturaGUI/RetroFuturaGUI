#include "Graph.hpp"
#include <utility>

RetroFuturaGUI::Graph::Graph(Projection* projection, GraphHooks hooks)
    : IWidgetDecoration(projection, {}), _wavePlane(projection), _onLayoutChange(std::move(hooks._OnLayoutChange))
{
    _builtInColors[static_cast<uSize>(ColorState::Enabled)] = { Vector4(1.0f, 0.0f, 0.0f, 1.0f) };
    _builtInColors[static_cast<uSize>(ColorState::Clicked)] = { Vector4(1.0f, 1.0f, 0.0f, 1.0f) };
    _builtInColors[static_cast<uSize>(ColorState::Hover)] = { Vector4(0.0f, 0.0f, 1.0f, 1.0f) };
    _builtInColors[static_cast<uSize>(ColorState::Disabled)] = { Vector4(0.5f, 0.5f, 0.5f, 1.0f) };
    _glowRectangle = std::make_unique<GlowRectangle>(_projection, &_glow);
    setColors();
}

void RetroFuturaGUI::Graph::Show(const bool show)
{
    _isShown = show;
    notifyLayoutChange();
}

bool RetroFuturaGUI::Graph::IsShown() const
{
    return _isShown;
}

void RetroFuturaGUI::Graph::SetMode(const GraphMode mode)
{
    if(_isBarOnly && GraphMode::Bar != mode)
        return;

    _mode = mode;
    _wavePlane.ShowWave(GraphMode::Wave == _mode);
}

void RetroFuturaGUI::Graph::restrictToBars()
{
    _isBarOnly = true;
    SetMode(GraphMode::Bar);
}

RetroFuturaGUI::GraphMode RetroFuturaGUI::Graph::GetMode() const
{
    return _mode;
}

void RetroFuturaGUI::Graph::SetWaveThickness(const f32 thickness)
{
    _wavePlane.SetWaveThickness(thickness);
}

f32 RetroFuturaGUI::Graph::GetWaveThickness() const
{
    return _wavePlane.GetWaveThickness();
}

void RetroFuturaGUI::Graph::SetWaveHeight(const f32 height)
{
    _wavePlane.SetWaveHeight(height);
}

f32 RetroFuturaGUI::Graph::GetWaveHeight() const
{
    return _wavePlane.GetWaveHeight();
}

void RetroFuturaGUI::Graph::SetWaveLength(const f32 length)
{
    _wavePlane.SetWaveLength(length);
}

f32 RetroFuturaGUI::Graph::GetWaveLength() const
{
    return _wavePlane.GetWaveLength();
}

void RetroFuturaGUI::Graph::SetWidth(const f32 width)
{
    _width = width;
    notifyLayoutChange();
}

f32 RetroFuturaGUI::Graph::GetWidth() const
{
    return _width;
}

const std::vector<RetroFuturaGUI::Vector4>& RetroFuturaGUI::Graph::GetColors(const ColorState state) const
{
    return getOwnColors(state);
}

void RetroFuturaGUI::Graph::SetFillType(const FillType fillType)
{
    _shader._FillType.Set(fillType);
    setShader();
}

RetroFuturaGUI::FillType RetroFuturaGUI::Graph::GetFillType() const
{
    return _shader._FillType.GetShownOr(ShaderLayers::DefaultFillType);
}

void RetroFuturaGUI::Graph::SetGradientOffset(const f32 gradientOffset)
{
    _shader._GradientOffset.Set(gradientOffset);
    setShader();
}

f32 RetroFuturaGUI::Graph::GetGradientOffset() const
{
    return _shader._GradientOffset.GetShownOr(ShaderLayers::DefaultGradientOffset);
}

void RetroFuturaGUI::Graph::SetGradientAnimationSpeed(const f32 animationSpeed)
{
    _shader._GradientAnimationSpeed.Set(animationSpeed);
    setShader();
}

f32 RetroFuturaGUI::Graph::GetGradientAnimationSpeed() const
{
    return _shader._GradientAnimationSpeed.GetShownOr(ShaderLayers::DefaultGradientAnimationSpeed);
}

void RetroFuturaGUI::Graph::SetGradientDegree(const f32 degree)
{
    _shader._GradientDegree.Set(degree);
    setShader();
}

f32 RetroFuturaGUI::Graph::GetGradientDegree() const
{
    return _shader._GradientDegree.GetShownOr(ShaderLayers::DefaultGradientDegree);
}

void RetroFuturaGUI::Graph::SetGradientRotationSpeed(const f32 rotationSpeed)
{
    _shader._GradientRotationSpeed.Set(rotationSpeed);
    setShader();
}

f32 RetroFuturaGUI::Graph::GetGradientRotationSpeed() const
{
    return _shader._GradientRotationSpeed.GetShownOr(ShaderLayers::DefaultGradientRotationSpeed);
}

void RetroFuturaGUI::Graph::SetWindowImageTextureID(const u32 textureID)
{
    _shader._WindowImageTextureID.Set(textureID);
    setShader();
}

u32 RetroFuturaGUI::Graph::GetWindowImageTextureID() const
{
    return _shader._WindowImageTextureID.GetShownOr(ShaderLayers::DefaultWindowImageTextureID);
}

void RetroFuturaGUI::Graph::SetRasterPattern(const RasterPattern rasterPattern)
{
    _shader._RasterPattern.Set(rasterPattern);
    setShader();
}

RetroFuturaGUI::RasterPattern RetroFuturaGUI::Graph::GetRasterPattern() const
{
    return _shader._RasterPattern.GetShownOr(ShaderLayers::DefaultRasterPattern);
}

void RetroFuturaGUI::Graph::SetPrimaryRasterColor(const Vector4& color)
{
    _shader._PrimaryRasterColor.Set(color);
    setShader();
}

const RetroFuturaGUI::Vector4& RetroFuturaGUI::Graph::GetPrimaryRasterColor() const
{
    return _shader._PrimaryRasterColor.GetShownOr(ShaderLayers::DefaultPrimaryRasterColor);
}

void RetroFuturaGUI::Graph::SetSecondaryRasterColor(const Vector4& color)
{
    _shader._SecondaryRasterColor.Set(color);
    setShader();
}

const RetroFuturaGUI::Vector4& RetroFuturaGUI::Graph::GetSecondaryRasterColor() const
{
    return _shader._SecondaryRasterColor.GetShownOr(ShaderLayers::DefaultSecondaryRasterColor);
}

void RetroFuturaGUI::Graph::SetRasterSpacing(const f32 spacing)
{
    _shader._RasterSpacing.Set(spacing);
    setShader();
}

f32 RetroFuturaGUI::Graph::GetRasterSpacing() const
{
    return _shader._RasterSpacing.GetShownOr(ShaderLayers::DefaultRasterSpacing);
}

void RetroFuturaGUI::Graph::SetRasterDegree(const f32 degree)
{
    _shader._RasterDegree.Set(degree);
    setShader();
}

f32 RetroFuturaGUI::Graph::GetRasterDegree() const
{
    return _shader._RasterDegree.GetShownOr(ShaderLayers::DefaultRasterDegree);
}

void RetroFuturaGUI::Graph::SetPrimaryRasterWidthTransfer(std::span<const f32> widthTransfer)
{
    _shader._PrimaryRasterWidthTransfer.Set(std::vector(widthTransfer.begin(), widthTransfer.end()));
    setShader();
}

std::span<const f32> RetroFuturaGUI::Graph::GetPrimaryRasterWidthTransfer() const
{
    return _shader._PrimaryRasterWidthTransfer.GetShownOr(ShaderLayers::DefaultPrimaryRasterWidthTransfer);
}

void RetroFuturaGUI::Graph::SetDotTransparencyTransfer(const f32 transparencyTransfer)
{
    _shader._DotTransparencyTransfer.Set(transparencyTransfer);
    setShader();
}

f32 RetroFuturaGUI::Graph::GetDotTransparencyTransfer() const
{
    return _shader._DotTransparencyTransfer.GetShownOr(ShaderLayers::DefaultDotTransparencyTransfer);
}

void RetroFuturaGUI::Graph::SetRasterAnimationSpeed(const f32 animationSpeed)
{
    _shader._RasterAnimationSpeed.Set(animationSpeed);
    setShader();
}

f32 RetroFuturaGUI::Graph::GetRasterAnimationSpeed() const
{
    return _shader._RasterAnimationSpeed.GetShownOr(ShaderLayers::DefaultRasterAnimationSpeed);
}

void RetroFuturaGUI::Graph::SetRasterAnimationSpeed(const f32 animationSpeed, const ColorState state)
{
    setStateRasterAnimationSpeed(animationSpeed, state);
}

void RetroFuturaGUI::Graph::setElementRasterAnimationSpeed(const f32 animationSpeed)
{
    _wavePlane.SetRasterAnimationSpeed(animationSpeed);
}

void RetroFuturaGUI::Graph::resetElementRasterAnimation()
{
    _wavePlane.ResetRasterAnimation();
}

void RetroFuturaGUI::Graph::SetFogAlpha(const f32 alpha)
{
    _shader._FogAlpha.Set(alpha);
    setShader();
}

f32 RetroFuturaGUI::Graph::GetFogAlpha() const
{
    return _shader._FogAlpha.GetShownOr(ShaderLayers::DefaultFogAlpha);
}

void RetroFuturaGUI::Graph::SetFogSpeed(const f32 speed)
{
    _shader._FogSpeed.Set(speed);
    setShader();
}

f32 RetroFuturaGUI::Graph::GetFogSpeed() const
{
    return _shader._FogSpeed.GetShownOr(ShaderLayers::DefaultFogSpeed);
}

void RetroFuturaGUI::Graph::SetFogDensity(std::span<const f32> density)
{
    _shader._FogDensity.Set(std::vector(density.begin(), density.end()));
    setShader();
}

std::span<const f32> RetroFuturaGUI::Graph::GetFogDensity() const
{
    return _shader._FogDensity.GetShownOr(ShaderLayers::DefaultFogDensity);
}

void RetroFuturaGUI::Graph::SetFogClearing(const f32 clearing)
{
    _shader._FogClearing.Set(clearing);
    setShader();
}

f32 RetroFuturaGUI::Graph::GetFogClearing() const
{
    return _shader._FogClearing.GetShownOr(ShaderLayers::DefaultFogClearing);
}

void RetroFuturaGUI::Graph::Draw()
{
    if(!_isShown)
        return;

    drawGlow();
    _wavePlane.Draw();
}

RetroFuturaGUI::Glow& RetroFuturaGUI::Graph::GetGlow()
{
    return _glow;
}

const RetroFuturaGUI::Glow& RetroFuturaGUI::Graph::GetGlow() const
{
    return _glow;
}

void RetroFuturaGUI::Graph::restyle()
{
    IWidgetDecoration::restyle();
    _glow.followFlavors(_flavors, _stylePart);
}

void RetroFuturaGUI::Graph::drawGlow()
{
    if(!_glowRectangle)
        return;

    if(!_glow.isDrawn())
        return;

    const Vector3& position { _wavePlane.GetPosition() };
    _glowRectangle->SetCaster(ShadowCaster
    {
        ._Size = _wavePlane.GetSize(),
        ._Position = Vector3(position.GetXY(), position._Z - _glowDepthOffset),
        ._CornerRadii = _wavePlane.GetShownCornerRadii(),
        ._CutCorners = _wavePlane.GetCutCorners(),
        ._Skew = _wavePlane.GetSkew(),
        ._RingWidth = 0.0f
    }, GlowEdge::Outer);
    _glowRectangle->SetRotation(_wavePlane.GetRotation());
    _glowRectangle->Draw();
}

void RetroFuturaGUI::Graph::SetSize(const Vector2& size)
{
    _wavePlane.SetSize(size);
}

void RetroFuturaGUI::Graph::SetPosition(const Vector3& position)
{
    _wavePlane.SetPosition(position);
}

void RetroFuturaGUI::Graph::SetRotation(const Vector3& rotation)
{
    _wavePlane.SetRotation(rotation);
}

RetroFuturaGUI::Vector2 RetroFuturaGUI::Graph::GetSize() const
{
    return _wavePlane.GetSize();
}

RetroFuturaGUI::Vector3 RetroFuturaGUI::Graph::GetPosition() const
{
    return _wavePlane.GetPosition();
}

RetroFuturaGUI::Vector3 RetroFuturaGUI::Graph::GetRotation() const
{
    return _wavePlane.GetRotation();
}

void RetroFuturaGUI::Graph::SetTransitionSettings(const TransitionSettings* settings)
{
    _wavePlane.SetTransitionSettings(settings);
    _glow.SetTransitionSettings(settings);
}

void RetroFuturaGUI::Graph::setColors()
{
    _wavePlane.SetColors(GetShownColors(getShownState()));
    _glow.SetColorState(getShownState());
    followStateRasterAnimationSpeed();
}

void RetroFuturaGUI::Graph::setCornerShape()
{
    _wavePlane.SetCornerRadii(getDrawnCornerRadii());
    _wavePlane.SetCutCorners(_cutCorners);
    _wavePlane.SetSkew(_skew);
}

void RetroFuturaGUI::Graph::notifyLayoutChange()
{
    if(!_onLayoutChange)
        return;

    _onLayoutChange();
}

void RetroFuturaGUI::Graph::SetGlassNoise(const GlassNoise& noise)
{
    _shader._GlassNoise.Set(noise);
    setShader();
}

const RetroFuturaGUI::GlassNoise& RetroFuturaGUI::Graph::GetGlassNoise() const
{
    return _shader._GlassNoise.GetShownOr(ShaderLayers::DefaultGlassNoise);
}

void RetroFuturaGUI::Graph::SetFogNoise(const FogNoise& noise)
{
    _shader._FogNoise.Set(noise);
    setShader();
}

const RetroFuturaGUI::FogNoise& RetroFuturaGUI::Graph::GetFogNoise() const
{
    return _shader._FogNoise.GetShownOr(ShaderLayers::DefaultFogNoise);
}

void RetroFuturaGUI::Graph::SetPixelateBlockSize(const f32 blockSize)
{
    _shader._PixelateBlockSize.Set(blockSize);
    setShader();
}

f32 RetroFuturaGUI::Graph::GetPixelateBlockSize() const
{
    return _shader._PixelateBlockSize.GetShownOr(ShaderLayers::DefaultPixelateBlockSize);
}

void RetroFuturaGUI::Graph::SetCrtEffect(const CrtEffect& crtEffect)
{
    _shader._CrtEffect.Set(crtEffect);
    setShader();
}

const RetroFuturaGUI::CrtEffect& RetroFuturaGUI::Graph::GetCrtEffect() const
{
    return _shader._CrtEffect.GetShownOr(ShaderLayers::DefaultCrtEffect);
}

void RetroFuturaGUI::Graph::setShader()
{
    _shader.Apply(_wavePlane, getFlavors(), nullptr != _flavors, _stylePart);
    followStateRasterAnimationSpeed();
}