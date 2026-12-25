#include "IWidgetDecoration.hpp"
#include <utility>

RetroFuturaGUI::IWidgetDecoration::IWidgetDecoration(Projection* projection, std::function<void()> onCornerRadiiChange)
    : _projection(projection), _onCornerRadiiChange(std::move(onCornerRadiiChange))
{

}

void RetroFuturaGUI::IWidgetDecoration::SetColors(std::span<const Vector4> colors, const ColorState state)
{
    _ownColors[static_cast<uSize>(state)].assign(colors.begin(), colors.end());
    setColors();
}

const std::vector<RetroFuturaGUI::Vector4>& RetroFuturaGUI::IWidgetDecoration::GetShownColors(const ColorState state) const
{
    if(const std::vector<Vector4>* colors { findColors(state) })
        return *colors;

    if(ColorState::Enabled == state)
        return _builtInColors[static_cast<uSize>(ColorState::Enabled)]; //empty. Nothing gives Enabled colors

    return GetShownColors(ColorState::Enabled); //a state nothing sets, such as Selected, looks like Enabled
}

const std::vector<RetroFuturaGUI::Vector4>* RetroFuturaGUI::IWidgetDecoration::findColors(const ColorState state) const
{
    const std::vector<Vector4>& own { _ownColors[static_cast<uSize>(state)] };

    if(!own.empty())
        return &own;

    //A part without a widget's flavors (a sub-part, a window's) goes from its own colors straight to its built-in ones
    if(const std::vector<Vector4>* styled { _flavors ? StylingManager::FindColors(getFlavors(), _stylePart, state) : nullptr })
        return styled;

    const std::vector<Vector4>& builtIn { _builtInColors[static_cast<uSize>(state)] };
    return builtIn.empty() ? nullptr : &builtIn;
}

void RetroFuturaGUI::IWidgetDecoration::SetColorState(const ColorState state)
{
    _colorState = state;
    setColors();
}

RetroFuturaGUI::ColorState RetroFuturaGUI::IWidgetDecoration::getShownState() const
{
    if(!_isInvalid || ColorState::Disabled == _colorState || !findColors(ColorState::Invalid))
        return _colorState;

    return ColorState::Invalid;
}

void RetroFuturaGUI::IWidgetDecoration::setInvalid(const bool isInvalid)
{
    if(isInvalid == _isInvalid)
        return;

    _isInvalid = isInvalid;
    setColors();
}

RetroFuturaGUI::Vector4 RetroFuturaGUI::IWidgetDecoration::GetCornerRadii() const
{
   return _cornerRadii;
}

void RetroFuturaGUI::IWidgetDecoration::SetCornerRadii(const Vector4& radii)
{
    _ownCornerRadii = radii;
    resolveCornerShape();
}

void RetroFuturaGUI::IWidgetDecoration::SetCutCorners(const CutCorners corners)
{
    _ownCutCorners = corners;
    resolveCornerShape();
}

RetroFuturaGUI::CutCorners RetroFuturaGUI::IWidgetDecoration::GetCutCorners() const
{
    return _cutCorners;
}

void RetroFuturaGUI::IWidgetDecoration::setStateRasterAnimationSpeed(const f32 animationSpeed, const ColorState state)
{
    _ownRasterAnimationSpeeds[static_cast<uSize>(state)] = animationSpeed;
    followStateRasterAnimationSpeed();
}

void RetroFuturaGUI::IWidgetDecoration::followStateRasterAnimationSpeed()
{
    const ColorState state { getShownState() };
    std::optional<f32> speed { _ownRasterAnimationSpeeds[static_cast<uSize>(state)] };

    if(!speed && _flavors)
        speed = StylingManager::FindRasterAnimationSpeed(getFlavors(), _stylePart, state);

    if(speed)
    {
        _isStateRasterAnimationSpeedShown = true;
        setElementRasterAnimationSpeed(*speed);
        return;
    }

    if(!_isStateRasterAnimationSpeedShown)
        return;

    //Back to the speed for every state, and the raster back to where it starts, so a hover that ends leaves it as it was.
    _isStateRasterAnimationSpeedShown = false;
    setElementRasterAnimationSpeed(_shader._RasterAnimationSpeed.GetShown().value_or(0.0f));
    resetElementRasterAnimation();
}

void RetroFuturaGUI::IWidgetDecoration::setElementRasterAnimationSpeed(const f32)
{
}

void RetroFuturaGUI::IWidgetDecoration::resetElementRasterAnimation()
{
}

void RetroFuturaGUI::IWidgetDecoration::SetSkew(const f32 degrees)
{
    _ownSkew = degrees;
    resolveCornerShape();
}

f32 RetroFuturaGUI::IWidgetDecoration::GetSkew() const
{
    return _skew;
}

void RetroFuturaGUI::IWidgetDecoration::SetBuiltInColors(const StyleKey&, std::span<const Vector4> colors, const ColorState state)
{
    _builtInColors[static_cast<uSize>(state)].assign(colors.begin(), colors.end());
    setColors();
}

void RetroFuturaGUI::IWidgetDecoration::SetBuiltInCornerRadii(const StyleKey&, const Vector4& radii)
{
    _builtInCornerRadii = radii;
    resolveCornerShape();
}

const std::vector<RetroFuturaGUI::Vector4>& RetroFuturaGUI::IWidgetDecoration::getOwnColors(const ColorState state) const
{
    return _ownColors[static_cast<uSize>(state)];
}

void RetroFuturaGUI::IWidgetDecoration::followStyles()
{
    if(StylingManager::GetGeneration() == _styleGeneration)
        return;

    restyle();
}

void RetroFuturaGUI::IWidgetDecoration::restyle()
{
    _styleGeneration = StylingManager::GetGeneration();
    setColors(); //the colors are handed on by reference, so they go again even when unchanged: a flavor's list may have moved.
    setShader();
    resolveCornerShape();
}

std::span<const u32> RetroFuturaGUI::IWidgetDecoration::getFlavors() const
{
    if(!_flavors)
        return {};

    return *_flavors;
}

void RetroFuturaGUI::IWidgetDecoration::setStyleSource(const std::vector<u32>* flavors, const StylePart part)
{
    _flavors = flavors;
    _stylePart = part;
    restyle();
}

void RetroFuturaGUI::IWidgetDecoration::resolveCornerShape()
{
    //A part without a widget's flavors (a sub-part, a window's) goes from its own values straight to its built-in ones.
    const Vector4 radii { _ownCornerRadii.value_or(_flavors ? StylingManager::FindCornerRadii(getFlavors(), _stylePart).value_or(_builtInCornerRadii) : _builtInCornerRadii) };
    const CutCorners cutCorners { _ownCutCorners.value_or(_flavors ? StylingManager::FindCutCorners(getFlavors(), _stylePart).value_or(CutCorners::None) : CutCorners::None) };
    const f32 skew { _ownSkew.value_or(_flavors ? StylingManager::FindSkew(getFlavors(), _stylePart).value_or(0.0f) : 0.0f) };

    if(radii == _cornerRadii && cutCorners == _cutCorners && skew == _skew)
        return;

    _cornerRadii = radii;
    _cutCorners = cutCorners;
    _skew = skew;
    setCornerShape();

    if(!_onCornerRadiiChange)
        return;

    _onCornerRadiiChange(); //what follows the corners follows their cut too.
}

void RetroFuturaGUI::IWidgetDecoration::ResetSetting(const StyleSetting setting)
{
    if(resetPartSetting(setting))
        return;

    switch(setting)
    {
        case StyleSetting::CornerRadii:
            _ownCornerRadii.reset();
            resolveCornerShape();
        break;
        case StyleSetting::CutCorners:
            _ownCutCorners.reset();
            resolveCornerShape();
        break;
        case StyleSetting::Skew:
            _ownSkew.reset();
            resolveCornerShape();
        break;
        case StyleSetting::RasterAnimationSpeed:
            _ownRasterAnimationSpeeds.fill(std::nullopt);
            _shader.Reset(setting);
            setShader();
        break;
        default:
            _shader.Reset(setting);
            setShader();
    }
}

bool RetroFuturaGUI::IWidgetDecoration::resetPartSetting(const StyleSetting)
{
    return false;
}
RetroFuturaGUI::Vector4 RetroFuturaGUI::IWidgetDecoration::getDrawnCornerRadii() const
{
    return _drawnCornerRadii.value_or(_cornerRadii);
}

void RetroFuturaGUI::IWidgetDecoration::setDrawnCornerRadii(const std::optional<Vector4>& radii)
{
    if(radii == _drawnCornerRadii)
        return;

    _drawnCornerRadii = radii;
    setCornerShape();
}