#include "ColorPickerIndicator.hpp"

RetroFuturaGUI::ColorPickerIndicator::ColorPickerIndicator(Projection* projection)
    : _dot(projection), _border(projection)
{
    _dot.SetColors(_dotColors);
    _border.SetBuiltInWidth(StyleKey {}, 2.0f);
}

RetroFuturaGUI::Border& RetroFuturaGUI::ColorPickerIndicator::GetBorder()
{
    return _border;
}

const RetroFuturaGUI::Border& RetroFuturaGUI::ColorPickerIndicator::GetBorder() const
{
    return _border;
}

void RetroFuturaGUI::ColorPickerIndicator::SetColor(const Vector4& color)
{
    _dotColors[0] = Vector4(color.GetXYZ(), 1.0f);
}

RetroFuturaGUI::Vector4 RetroFuturaGUI::ColorPickerIndicator::GetColor() const
{
    return _dotColors[0];
}

void RetroFuturaGUI::ColorPickerIndicator::SetDiameter(const f32 diameter)
{
    _dot.SetSize(Vector2(diameter));
    _dot.SetCornerRadii(Vector4(0.5f * diameter));
    _border.SetSize(Vector2(diameter));
    _border.SetBuiltInCornerRadii(StyleKey {}, Vector4(0.5f * diameter));
}

void RetroFuturaGUI::ColorPickerIndicator::SetPosition(const Vector3& position)
{
    _dot.SetPosition(position);
    _border.SetPosition(position + Vector3(0.0f, 0.0f, 0.01f));
}

RetroFuturaGUI::Vector2 RetroFuturaGUI::ColorPickerIndicator::GetSize() const
{
    return _dot.GetSize();
}

RetroFuturaGUI::Vector3 RetroFuturaGUI::ColorPickerIndicator::GetPosition() const
{
    return _dot.GetPosition();
}

void RetroFuturaGUI::ColorPickerIndicator::Draw()
{
    _dot.Draw();
    _border.Draw();
}

void RetroFuturaGUI::ColorPickerIndicator::SetColorState(const ColorState state)
{
    _border.SetColorState(state);
}

void RetroFuturaGUI::ColorPickerIndicator::SetTransitionSettings(const TransitionSettings* settings)
{
    _dot.SetTransitionSettings(settings);
    _border.SetTransitionSettings(settings);
}
