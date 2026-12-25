#include "ColorMap.hpp"

void RetroFuturaGUI::ColorMap::SetColors(std::span<const Vector4> colors)
{
    _colors.SetOwn(colors, ColorState::Enabled);
}

const std::vector<RetroFuturaGUI::Vector4>& RetroFuturaGUI::ColorMap::GetColors() const
{
    return _colors.GetOwn(ColorState::Enabled);
}

const std::vector<RetroFuturaGUI::Vector4>& RetroFuturaGUI::ColorMap::GetShownColors() const
{
    return _colors.GetShown(ColorState::Enabled, getFlavors(), isStyled(), getStylePart());
}

void RetroFuturaGUI::ColorMap::SetBuiltInColors(const StyleKey&, std::span<const Vector4> colors)
{
    _colors.SetBuiltIn(colors, ColorState::Enabled);
}

void RetroFuturaGUI::ColorMap::restyle()
{
}