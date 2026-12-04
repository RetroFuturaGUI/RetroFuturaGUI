#include "Histogram.hpp"
#include "Surface.hpp"
#include "config.hpp"

RetroFuturaGUI::Histogram::Histogram(std::string_view name, Projection* projection, IHierarchyNode* parentWidget, const WidgetTypeID parentWidgetTypeID, Surface* parentWindow)
    : IRangedMultiValue(name, projection, parentWidget, parentWidgetTypeID, parentWindow)
{
    _widgetTypeID = WidgetTypeID::Histogram;
    _graph.restrictToBars();
    _data.resize(1);
    _dataCount.resize(1);
}

void RetroFuturaGUI::Histogram::Draw()
{
    _background.Draw();
    _border.Draw();

    drawGraph();
    drawIndicator();
}

void RetroFuturaGUI::Histogram::SetBarInterstice(const f32 interstice)
{
    _barInterstice = interstice;
    alignElementsToTrack();
}

f32 RetroFuturaGUI::Histogram::GetBarInterstice() const
{
    return _barInterstice;
}

void RetroFuturaGUI::Histogram::calculateBarWidth()
{
    if(_dataCount.empty())
        return;

    if(!_dataCount.front())
    {
        _barWidth = 0.0f;
        return;
    }

    //The bars and the gaps between them fill the content area along the track, with no gap before the first or after the last
    const f32 barCount { static_cast<f32>(_dataCount.front()) };
    _barWidth = glm::max((getContentSize().x - _barInterstice * (barCount - 1.0f)) / barCount, 0.0f);
}

f32 RetroFuturaGUI::Histogram::calculateBarHeight(const uSize index) const
{
    if(_data.empty())
        return 0.0f;

    if(!_data.front())
        return 0.0f;

    const f32 height { getDataValueAsF32(0, index) };
    f32 fraction { 0.0f > getRangeFraction(height) ? 0.0f : 1.0f < getRangeFraction(height) ? 1.0f : getRangeFraction(height) };

    return getContentSize().y * fraction; //across the track, inside the border and the inner padding
}

void RetroFuturaGUI::Histogram::alignElementsToTrack()
{
    calculateBarWidth();
}

glm::vec3 RetroFuturaGUI::Histogram::calculateBarPosition(const uSize index) const
{
    if(_data.empty())
        return glm::vec3(0.0f);

    if(!_data.front())
        return glm::vec3(0.0f);

    //The content area along the track's own axes. X along the bars' row, y the way they grow
    const glm::vec2 contentSize { getContentSize() };
    const f32
        barHeight { calculateBarHeight(index) },
        barOffset { (_barWidth + _barInterstice) * static_cast<f32>(index) + _barWidth * 0.5f },
        alongRow { -contentSize.x * 0.5f + barOffset },
        upward { -contentSize.y * 0.5f + barHeight * 0.5f };

    //A vertical track lies along the widget's y-axis, and its bars grow along x
    const glm::vec2 localOffset { _orientation == Orientation::Horizontal
        ? glm::vec2(alongRow, upward)
        : glm::vec2(upward, alongRow) };

    // Laid out untilted: the widget's frame turns the bars with it
    return glm::vec3(_position.x + localOffset.x, _position.y + localOffset.y, _position.z + 0.02f);
}

glm::vec3 RetroFuturaGUI::Histogram::calculateBarRotation() const
{
    return orientedRotation();
}

void RetroFuturaGUI::Histogram::drawGraph()
{
    if(_dataCount.empty())
        return;

    if(!_graph.IsShown())
        return;

    calculateBarWidth(); //at every draw, since a flavor may change the border's width at any time

    for(uSize i = 0; i < _dataCount.front(); ++i)
    {
        glm::vec3 
            barPosition = calculateBarPosition(i),
            barRotation = calculateBarRotation();
        f32 barHeight = calculateBarHeight(i);

        _graph.SetSize(glm::vec2(_barWidth, barHeight));
        _graph.SetPosition(barPosition);
        _graph.SetRotation(barRotation);
        _graph.Draw();
    }
}

void RetroFuturaGUI::Histogram::interact()
{

}