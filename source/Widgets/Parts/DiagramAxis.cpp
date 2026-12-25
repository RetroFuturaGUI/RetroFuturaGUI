#include "DiagramAxis.hpp"
#include <array>
#include <format>
#include <algorithm>

RetroFuturaGUI::DiagramAxis::DiagramAxis(Projection* projection)
    : _title(projection), _rangeNumbers(projection), _rangeLines(projection), _axisLine(projection)
{
    _title.SetAlignment(TextAlignment::Center);
    _rangeNumbers.SetAlignment(TextAlignment::Center);
    _rangeNumbers.SetBuiltInColors(StyleKey {}, std::array { Vector4(0.75f, 0.75f, 0.75f, 1.0f) }, ColorState::Enabled);
    _rangeLines.SetBuiltInColors(StyleKey {}, std::array { Vector4(1.0f, 1.0f, 1.0f, 0.15f) }, ColorState::Enabled);
    _axisLine.SetBuiltInColors(StyleKey {}, std::array { Vector4(0.6f, 0.6f, 0.6f, 1.0f) }, ColorState::Enabled);
}

void RetroFuturaGUI::DiagramAxis::Show(const bool show)
{
    _isShown = show;
}

bool RetroFuturaGUI::DiagramAxis::IsShown() const
{
    return _isShown;
}

RetroFuturaGUI::WidgetText& RetroFuturaGUI::DiagramAxis::GetTitle()
{
    return _title;
}

const RetroFuturaGUI::WidgetText& RetroFuturaGUI::DiagramAxis::GetTitle() const
{
    return _title;
}

RetroFuturaGUI::WidgetText& RetroFuturaGUI::DiagramAxis::GetRangeNumbers()
{
    return _rangeNumbers;
}

const RetroFuturaGUI::WidgetText& RetroFuturaGUI::DiagramAxis::GetRangeNumbers() const
{
    return _rangeNumbers;
}

RetroFuturaGUI::Background& RetroFuturaGUI::DiagramAxis::GetRangeLines()
{
    return _rangeLines;
}

const RetroFuturaGUI::Background& RetroFuturaGUI::DiagramAxis::GetRangeLines() const
{
    return _rangeLines;
}

RetroFuturaGUI::Background& RetroFuturaGUI::DiagramAxis::GetAxisLine()
{
    return _axisLine;
}

const RetroFuturaGUI::Background& RetroFuturaGUI::DiagramAxis::GetAxisLine() const
{
    return _axisLine;
}

void RetroFuturaGUI::DiagramAxis::ShowRangeLines(const bool show)
{
    _areRangeLinesShown = show;
}

bool RetroFuturaGUI::DiagramAxis::AreRangeLinesShown() const
{
    return _areRangeLinesShown;
}

void RetroFuturaGUI::DiagramAxis::SetRangeLineWidth(const f32 width)
{
    _rangeLineWidth = std::max(width, 0.0f);
}

f32 RetroFuturaGUI::DiagramAxis::GetRangeLineWidth() const
{
    return _rangeLineWidth;
}

void RetroFuturaGUI::DiagramAxis::SetAxisLineWidth(const f32 width)
{
    _axisLineWidth = std::max(width, 0.0f);
}

f32 RetroFuturaGUI::DiagramAxis::GetAxisLineWidth() const
{
    return _axisLineWidth;
}

void RetroFuturaGUI::DiagramAxis::SetRangeStep(const f64 step)
{
    _rangeStep = 0.0 < step ? step : 0.0;
}

f64 RetroFuturaGUI::DiagramAxis::GetRangeStep() const
{
    return _rangeStep;
}

void RetroFuturaGUI::DiagramAxis::SetTransitionSettings(const TransitionSettings* settings)
{
    _title.SetTransitionSettings(settings);
    _rangeNumbers.SetTransitionSettings(settings);
    _rangeLines.SetTransitionSettings(settings);
    _axisLine.SetTransitionSettings(settings);
}

f32 RetroFuturaGUI::DiagramAxis::measureNumber(const std::string& number)
{
    //another font starts the measuring over
    const std::string font { std::format("{}|{}|{}|{}|{}", _rangeNumbers.GetFontFamily(), _rangeNumbers.GetFontSize(FontSizeUnit::Pixels),
        static_cast<u32>(_rangeNumbers.GetFontSlant()), static_cast<u32>(_rangeNumbers.GetFontWeight()), _rangeNumbers.GetLetterSpacing()) };

    if(font != _measuredFont || _maxMeasuredNumbers < _numberWidths.size()) //a range that follows live data keeps bringing new numbers
    {
        _numberWidths.clear();
        _measuredFont = font;
    }

    if(const auto found { _numberWidths.find(number) }; _numberWidths.end() != found)
        return found->second;

    if(number != _rangeNumbers.GetString())
        _rangeNumbers.SetString(number, false);

    const f32 width { _rangeNumbers.GetWidth() };

    //Nothing is measured before a font is known, so a width of 0 isn't kept
    if(0.0f < width)
        _numberWidths.emplace(number, width);

    return width;
}