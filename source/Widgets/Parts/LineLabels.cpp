#include "LineLabels.hpp"

RetroFuturaGUI::LineLabels::LineLabels(Projection* projection)
    : _text(projection)
{
    _text.SetAlignment(TextAlignment::Center);
}

RetroFuturaGUI::WidgetText& RetroFuturaGUI::LineLabels::GetText()
{
    return _text;
}

const RetroFuturaGUI::WidgetText& RetroFuturaGUI::LineLabels::GetText() const
{
    return _text;
}

void RetroFuturaGUI::LineLabels::EnableLineColor(const bool enable)
{
    _isLineColorEnabled = enable;

    if(enable)
        return;

    _text.SetColorState(ColorState::Enabled); //back from the line's color to its own
}

bool RetroFuturaGUI::LineLabels::IsLineColorEnabled() const
{
    return _isLineColorEnabled;
}

void RetroFuturaGUI::LineLabels::SetTransitionSettings(const TransitionSettings* settings)
{
    _text.SetTransitionSettings(settings);
}