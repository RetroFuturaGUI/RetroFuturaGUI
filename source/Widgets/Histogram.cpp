#include "Histogram.hpp"
#include "Surface.hpp"
#include "config.hpp"
#include <algorithm>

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
    alignElementsToTrack(); //at every draw, since the data and the axes' fonts may change at any time
    _background.Draw();
    _border.Draw();
    drawAxes();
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

    _barWidth = barWidthFor(_dataArea._Size._X);
}

f32 RetroFuturaGUI::Histogram::barWidthFor(const f32 length) const
{
    if(_dataCount.empty() || 0 == _dataCount.front())
        return 0.0f;

    //The bars and the gaps between them fill the row, with no gap before the first or after the last
    const f32 barCount { static_cast<f32>(_dataCount.front()) };
    return std::max((length - _barInterstice * (barCount - 1.0f)) / barCount, 0.0f);
}

uSize RetroFuturaGUI::Histogram::getIndexCount() const
{
    return _dataCount.empty() ? 0 : _dataCount.front();
}

f32 RetroFuturaGUI::Histogram::getIndexFraction(const uSize index) const
{
    const f32 length { _dataArea._Size._X };

    if(0.0f >= length)
        return 0.0f;

    const f32 barWidth { barWidthFor(length) };
    return ((barWidth + _barInterstice) * static_cast<f32>(index) + barWidth * 0.5f) / length;
}

RetroFuturaGUI::Vector2 RetroFuturaGUI::Histogram::plotToWorldOffset(const Vector2& plotPoint) const
{
    return _orientation == Orientation::Horizontal ? plotPoint : Vector2(plotPoint._Y, plotPoint._X);
}

f32 RetroFuturaGUI::Histogram::calculateBarHeight(const uSize index) const
{
    if(_data.empty())
        return 0.0f;

    if(!_data.front())
        return 0.0f;

    const f32 height { getDataValueAsF32(0, index) };
    f32 fraction { 0.0f > getRangeFraction(height) ? 0.0f : 1.0f < getRangeFraction(height) ? 1.0f : getRangeFraction(height) };

    return _dataArea._Size._Y * fraction; //across the track, inside the border, the inner padding and the axes
}

void RetroFuturaGUI::Histogram::alignElementsToTrack()
{
    layoutPlot();
    calculateBarWidth();
}

RetroFuturaGUI::Vector3 RetroFuturaGUI::Histogram::calculateBarPosition(const uSize index) const
{
    if(_data.empty())
        return Vector3(0.0f);

    if(!_data.front())
        return Vector3(0.0f);

    //The data area in the plot's frame. X along the bars' row, y the way they grow
    const Vector2 dataMin { _dataArea._Center - _dataArea._Size * 0.5f };
    const f32
        barHeight { calculateBarHeight(index) },
        barOffset { (_barWidth + _barInterstice) * static_cast<f32>(index) + _barWidth * 0.5f },
        alongRow { dataMin._X + barOffset },
        upward { dataMin._Y + barHeight * 0.5f };

    // Laid out untilted: the widget's frame turns the bars with it
    return plotToWorld(Vector2(alongRow, upward), 0.02f);
}

RetroFuturaGUI::Vector3 RetroFuturaGUI::Histogram::calculateBarRotation() const
{
    return orientedRotation();
}

void RetroFuturaGUI::Histogram::drawGraph()
{
    if(_dataCount.empty())
        return;

    if(!_graph.IsShown())
        return;

    for(uSize i { 0 }; i < _dataCount.front(); ++i)
    {
        Vector3 
            barPosition = calculateBarPosition(i),
            barRotation = calculateBarRotation();
        f32 barHeight = calculateBarHeight(i);

        _graph.SetSize(Vector2(_barWidth, barHeight));
        _graph.SetPosition(barPosition);
        _graph.SetRotation(barRotation);
        _graph.Draw();
    }
}

void RetroFuturaGUI::Histogram::interact()
{

}