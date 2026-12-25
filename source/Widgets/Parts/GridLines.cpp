#include "GridLines.hpp"

void RetroFuturaGUI::GridLines::Show(const bool show)
{
    _isShown = show;
}

bool RetroFuturaGUI::GridLines::IsShown() const
{
    return _isShown;
}

void RetroFuturaGUI::GridLines::SetColors(std::span<const Vector4> colors)
{
    _colors.SetOwn(colors, ColorState::Enabled);
}

const std::vector<RetroFuturaGUI::Vector4>& RetroFuturaGUI::GridLines::GetColors() const
{
    return _colors.GetOwn(ColorState::Enabled);
}

const std::vector<RetroFuturaGUI::Vector4>& RetroFuturaGUI::GridLines::GetShownColors() const
{
    return _colors.GetShown(ColorState::Enabled, getFlavors(), isStyled(), getStylePart());
}

void RetroFuturaGUI::GridLines::SetWidth(const f32 width)
{
    _widthLayer.Set(width);
    restyle();
}

f32 RetroFuturaGUI::GridLines::GetWidth() const
{
    return _widthLayer.GetShownOr(_defaultWidth);
}

void RetroFuturaGUI::GridLines::ResetSetting(const StyleSetting setting)
{
    if(StyleSetting::Width != setting)
        return;

    _widthLayer.Reset();
    restyle();
}

void RetroFuturaGUI::GridLines::SetBuiltInColors(const StyleKey&, std::span<const Vector4> colors)
{
    _colors.SetBuiltIn(colors, ColorState::Enabled);
}

void RetroFuturaGUI::GridLines::SetBuiltInWidth(const StyleKey&, const f32 width)
{
    _widthLayer.SetBuiltIn(width);
    restyle();
}

void RetroFuturaGUI::GridLines::restyle()
{
    //Resolve keeps what it chose, which GetWidth reads
    _widthLayer.Resolve(getFlavors(), isStyled(), getStylePart(), _defaultWidth, [](const FlavorPart& style) -> const std::optional<f32>& { return style.GetWidth(); });
}