#include "Indicator.hpp"
#include <array>
#include <utility>
#include <algorithm>

RetroFuturaGUI::Indicator::Indicator(Projection* projection, IndicatorHooks hooks)
    : _background(projection), _border(projection), _onLayoutChange(std::move(hooks._OnLayoutChange))
{
    _background.SetBuiltInColors(StyleKey {}, std::array { Vector4(1.0f, 0.0f, 0.0f, 1.0f) }, ColorState::Enabled);
    _background.SetBuiltInColors(StyleKey {}, std::array { Vector4(0.0f, 1.0f, 0.0f, 1.0f) }, ColorState::Clicked);
    _background.SetBuiltInColors(StyleKey {}, std::array { Vector4(0.0f, 0.0f, 1.0f, 1.0f) }, ColorState::Hover);
    _background.SetBuiltInColors(StyleKey {}, std::array { Vector4(0.5f, 0.5f, 0.5f, 1.0f) }, ColorState::Disabled);

    for(const ColorState state : { ColorState::Enabled, ColorState::Clicked, ColorState::Hover, ColorState::Disabled })
        _border.SetBuiltInColors(StyleKey {}, std::array { Vector4(1.0f) }, state);
}

void RetroFuturaGUI::Indicator::Show(const bool show)
{
    _isShown = show;
    notifyLayoutChange();
}

bool RetroFuturaGUI::Indicator::IsShown() const
{
    return _isShown;
}

void RetroFuturaGUI::Indicator::SetType(const IndicatorType type)
{
    _type = type;
    applyType();
    notifyLayoutChange(); //a Circle sizes itself from the space it fits in
}

RetroFuturaGUI::IndicatorType RetroFuturaGUI::Indicator::GetType() const
{
    return _type;
}

void RetroFuturaGUI::Indicator::SetSize(const Vector2& size, const ElementSizing sizingMode)
{
    _size = size;
    _sizingMode = sizingMode;
    notifyLayoutChange();
}

RetroFuturaGUI::Vector2 RetroFuturaGUI::Indicator::GetSize() const
{
    return _size;
}

RetroFuturaGUI::ElementSizing RetroFuturaGUI::Indicator::GetSizingMode() const
{
    return _sizingMode;
}

RetroFuturaGUI::Background& RetroFuturaGUI::Indicator::GetBackground()
{
    return _background;
}

const RetroFuturaGUI::Background& RetroFuturaGUI::Indicator::GetBackground() const
{
    return _background;
}

RetroFuturaGUI::Border& RetroFuturaGUI::Indicator::GetBorder()
{
    return _border;
}

const RetroFuturaGUI::Border& RetroFuturaGUI::Indicator::GetBorder() const
{
    return _border;
}

void RetroFuturaGUI::Indicator::Draw()
{
    if(!_isShown)
        return;

    _background.Draw();
    _border.Draw();
}

void RetroFuturaGUI::Indicator::Fit(const Vector2& space)
{
    const Vector2 asked { ElementSizing::Percent == _sizingMode ? space * _size * 0.01f : Vector2::Minimum(_size, space) };
    const Vector2 size { IndicatorType::Circle == _type ? Vector2(std::min(asked._X, asked._Y)) : asked }; //a circle fits the smaller side
    _background.SetSize(size);
    _border.SetSize(size);
    applyType();
}

void RetroFuturaGUI::Indicator::Place(const Vector3& position, const Vector3& rotation)
{
    _background.SetPosition(position);
    _background.SetRotation(rotation);
    _border.SetPosition(position + Vector3(0.0f, 0.0f, 0.01f));
    _border.SetRotation(rotation);
}

RetroFuturaGUI::Vector2 RetroFuturaGUI::Indicator::GetDrawnSize() const
{
    return _background.GetSize();
}

RetroFuturaGUI::Vector3 RetroFuturaGUI::Indicator::GetPosition() const
{
    return _background.GetPosition();
}

RetroFuturaGUI::Vector3 RetroFuturaGUI::Indicator::GetRotation() const
{
    return _background.GetRotation();
}

void RetroFuturaGUI::Indicator::SetColorState(const ColorState state)
{
    _background.SetColorState(state);
    _border.SetColorState(state);
}

void RetroFuturaGUI::Indicator::SetTransitionSettings(const TransitionSettings* settings)
{
    _background.SetTransitionSettings(settings);
    _border.SetTransitionSettings(settings);
}

void RetroFuturaGUI::Indicator::applyType()
{
    if(IndicatorType::None == _type)
        return;

    const Vector2 size { _background.GetSize() };
    const Vector4 radii { IndicatorType::Stroke == _type ? 0.0f : std::min(size._X, size._Y) * 0.5f }; //a Circle is square, so both round fully
    _background.SetBuiltInCornerRadii(StyleKey {}, radii);
    _border.SetBuiltInCornerRadii(StyleKey {}, radii);
}

void RetroFuturaGUI::Indicator::notifyLayoutChange()
{
    if(!_onLayoutChange)
        return;

    _onLayoutChange();
}