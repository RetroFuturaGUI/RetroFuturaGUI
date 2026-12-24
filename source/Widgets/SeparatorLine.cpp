#include "SeparatorLine.hpp"
#include "Surface.hpp"
#include "IWidget.hpp"
#include "IncludeHelper.hpp"
#include "Text.hpp"
#include <algorithm>
#include <memory>

RetroFuturaGUI::SeparatorLine::SeparatorLine(std::string_view name, Projection* projection, IHierarchyNode* parentWidget, const WidgetTypeID parentWidgetTypeID, Surface* parentWindow)
    : IWidget(name, projection, parentWidget, parentWidgetTypeID, parentWindow)
{
    _widgetTypeID = WidgetTypeID::SeparatorLine;
    useFlavors(&_background, nullptr, &_text);
    _text.SetTransitionSettings(&_transitionSettings);
    _background.SetTransitionSettings(&_transitionSettings);
}

void RetroFuturaGUI::SeparatorLine::Draw()
{
    _background.Draw();

    if(!_showText)
        return;

    _text.Draw();
}

void RetroFuturaGUI::SeparatorLine::applySize(const Vector3& size)
{
    IWidget::applySize(size);
    _background.SetSize(size.GetXY());
    updateLayout();
}

void RetroFuturaGUI::SeparatorLine::applyPosition(const Vector3& position)
{
    IWidget::applyPosition(position);
    _background.SetPosition(position);
    updateLayout();
}

void RetroFuturaGUI::SeparatorLine::SetTextEdgePadding(const f32 padding)
{
    _textEdgePadding = padding;
    updateLayout();
}

f32 RetroFuturaGUI::SeparatorLine::GetTextEdgePadding() const
{
    return _textEdgePadding;
}

void RetroFuturaGUI::SeparatorLine::ShowText(const bool enable)
{
    _showText = enable;
    updateLayout();
}

bool RetroFuturaGUI::SeparatorLine::IsTextShown() const
{
    return _showText;
}

void RetroFuturaGUI::SeparatorLine::updateLayout()
{
    if(!_showText || _text.GetString().empty()) //if no label, draw a solid line
    {
        _background.SetGaps(BackgroundGap { ._Offset = 0.0f, ._Length = 0.0f, ._Degree = 0.0f, ._Repeat = 0 });
        return;
    }

    //A caption in columns makes the line vertical. The gap runs down it, and Left and Right mean its top and bottom ends
    const bool isVertical { TextFlow::Horizontal != _text.GetFlow() };

    //The text and its padding, but never more than the line, nor the edge padding more than the line leaves beside the gap
    const f32
        lineLength { std::max(isVertical ? _size._Y : _size._X, 0.0f) },
        captionLength { isVertical ? _text.GetElement().GetSpanHeight() : _text.GetWidth() },
        gapLength { std::min(captionLength + _text.GetPadding() * 2.0f, lineLength) },
        edgePadding { std::clamp(_textEdgePadding, 0.0f, lineLength - gapLength) };
    f32 gapStart { edgePadding }; //from the line's left end, or its top

    switch(_text.GetAlignment())
    {
        case TextAlignment::Right:
            gapStart = lineLength - gapLength - edgePadding;
        break;
        case TextAlignment::Center:
            gapStart = (lineLength - gapLength) * 0.5f;
        break;
        case TextAlignment::Left:
        default:
        break;
    }

    if(!isVertical)
    {
        _background.SetGaps(BackgroundGap { ._Offset = gapStart, ._Length = gapLength, ._Degree = 0.0f, ._Repeat = 1 });

        //The gap is the text's box, so its own alignment places it there, and a caption longer than the line is cut at the line's ends
        _text.GetElement().SetAnchor(TextAnchor::Center);
        _text.SetSize(glm::vec2(gapLength, std::max<f32>(_size._Y, _text.GetElement().GetSpanHeight())));
        _text.SetPosition(glm::vec3(_position._X - lineLength * 0.5f + gapStart + gapLength * 0.5f, _position._Y, _position._Z + 0.01f));
        return;
    }

    //Down the line, the gap counts from its bottom end
    _background.SetGaps(BackgroundGap { ._Offset = lineLength - gapStart - gapLength, ._Length = gapLength, ._Degree = 90.0f, ._Repeat = 1 });

    //The columns sit at the top, middle or bottom of the gap as aligned, so a caption longer than the line shows its start, middle
    //or end, and centered across the line. Their box is as wide as they are
    TextAnchor anchor { TextAnchor::Center };

    if(TextAlignment::Left == _text.GetAlignment())
        anchor = TextAnchor::Top;
    else if(TextAlignment::Right == _text.GetAlignment())
        anchor = TextAnchor::Bottom;

    _text.GetElement().SetAnchor(anchor);
    _text.SetSize(glm::vec2(_text.GetWidth() + _text.GetPadding() * 2.0f, gapLength));
    _text.SetPosition(glm::vec3(_position._X, _position._Y + lineLength * 0.5f - gapStart - gapLength * 0.5f, _position._Z + 0.01f));
}

RetroFuturaGUI::Background& RetroFuturaGUI::SeparatorLine::GetBackground()
{
    return _background;
}

const RetroFuturaGUI::Background& RetroFuturaGUI::SeparatorLine::GetBackground() const
{
    return _background;
}

RetroFuturaGUI::WidgetText& RetroFuturaGUI::SeparatorLine::GetText()
{
    return _text;
}

const RetroFuturaGUI::WidgetText& RetroFuturaGUI::SeparatorLine::GetText() const
{
    return _text;
}