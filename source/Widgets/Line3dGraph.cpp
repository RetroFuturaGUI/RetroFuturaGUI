#include "Line3dGraph.hpp"
#include "Shader.hpp"
#include "StylingManager.hpp"
#include <algorithm>
#include <array>
#include <format>
#include <limits>
#include <cmath>

RetroFuturaGUI::Line3dGraph::Line3dGraph(std::string_view name, Projection* projection, IHierarchyNode* parentWidget, const WidgetTypeID parentWidgetTypeID, Surface* parentWindow)
    : I3dGraph(name, projection, parentWidget, parentWidgetTypeID, parentWindow)
{
    _widgetTypeID = WidgetTypeID::Line3dGraph;
    _lineGlow.SetTransitionSettings(&_transitionSettings);
    followGlowFlavors();
    useSubPartFlavors(_pointMarker, StylePart::PointMarker);
    _lineLabels.SetTransitionSettings(&_transitionSettings);
    useSubPartFlavors(_lineLabels.GetText(), StylePart::LineLabelsText);
    useLabelFont(_lineLabels.GetText().GetElement());

    _colorMap.SetBuiltInColors(styleKey(), std::array
    {
        Vector4(0.12f, 0.07f, 0.38f, 1.0f),
        Vector4(0.10f, 0.42f, 0.86f, 1.0f),
        Vector4(0.16f, 0.82f, 0.74f, 1.0f),
        Vector4(0.98f, 0.90f, 0.38f, 1.0f)
    });

    useSubPartFlavors(_colorMap, StylePart::ColorMap);
}

void RetroFuturaGUI::Line3dGraph::Draw()
{
    updatePoints(); //again, since the Update loop may have handed over new data after Interact
    followGlowFlavors();
    drawLines();
    drawMarkers();
    drawLineLabels();
    drawHover();
}

void RetroFuturaGUI::Line3dGraph::SetData(const uSize lineIndex, std::span<const Vector3> points)
{
    if(_isGridBound)
    {
        _isGridBound = false;
        std::fill(_data.begin(), _data.end(), std::span<const Vector3> {});
    }

    growLinesTo(lineIndex + 1);

    if(lineIndex >= _data.size())
        return;

    _data[lineIndex] = points;
}

void RetroFuturaGUI::Line3dGraph::SetData(const ValueGrid& grid)
{
    _grid = grid;
    _isGridBound = true;
}

void RetroFuturaGUI::Line3dGraph::SetGridRange(const Vector2& xRange, const Vector2& zRange)
{
    _xRange = xRange;
    _zRange = zRange;
}

const RetroFuturaGUI::Vector2& RetroFuturaGUI::Line3dGraph::GetXRange() const
{
    return _xRange;
}

const RetroFuturaGUI::Vector2& RetroFuturaGUI::Line3dGraph::GetZRange() const
{
    return _zRange;
}

void RetroFuturaGUI::Line3dGraph::SetColorRange(const Vector2& range)
{
    _fixedColorRange = range;
}

void RetroFuturaGUI::Line3dGraph::FollowDataColorRange()
{
    _fixedColorRange.reset();
}

RetroFuturaGUI::Vector2 RetroFuturaGUI::Line3dGraph::GetColorRange() const
{
    return _fixedColorRange.value_or(_gridRange);
}

RetroFuturaGUI::Displacement& RetroFuturaGUI::Line3dGraph::GetDisplacement()
{
    return _displacement;
}

const RetroFuturaGUI::Displacement& RetroFuturaGUI::Line3dGraph::GetDisplacement() const
{
    return _displacement;
}

RetroFuturaGUI::Pulse& RetroFuturaGUI::Line3dGraph::GetPulse()
{
    return _pulse;
}

const RetroFuturaGUI::Pulse& RetroFuturaGUI::Line3dGraph::GetPulse() const
{
    return _pulse;
}

RetroFuturaGUI::ColorMap& RetroFuturaGUI::Line3dGraph::GetColorMap()
{
    return _colorMap;
}

const RetroFuturaGUI::ColorMap& RetroFuturaGUI::Line3dGraph::GetColorMap() const
{
    return _colorMap;
}

uSize RetroFuturaGUI::Line3dGraph::GetLineCount() const
{
    return _lines.size();
}

void RetroFuturaGUI::Line3dGraph::SetGraphMask(const LineGraphMask mask)
{
    _graphMask = mask;
}

RetroFuturaGUI::LineGraphMask RetroFuturaGUI::Line3dGraph::GetGraphMask() const
{
    return _graphMask;
}

void RetroFuturaGUI::Line3dGraph::SetLineColor(const uSize lineIndex, const Vector4 color)
{
    growLinesTo(lineIndex + 1);

    if(lineIndex >= _lines.size())
        return;

    if(!_lines[lineIndex])
        return;

    _lines[lineIndex]->SetColor(color);
}

RetroFuturaGUI::Vector4 RetroFuturaGUI::Line3dGraph::GetLineColor(const uSize lineIndex) const
{
    if(lineIndex >= _lines.size())
        return Vector4(0.0f);

    if(!_lines[lineIndex])
        return Vector4(0.0f);

    return _lines[lineIndex]->GetColor();
}

void RetroFuturaGUI::Line3dGraph::SetLineThickness(const f32 thickness)
{
    _lineThickness = std::max(thickness, 0.0f);
}

f32 RetroFuturaGUI::Line3dGraph::GetLineThickness() const
{
    return _lineThickness;
}

void RetroFuturaGUI::Line3dGraph::SetLineLabelMask(const LineLabelMask mask)
{
    _lineLabelMask = mask;
}

RetroFuturaGUI::LineLabelMask RetroFuturaGUI::Line3dGraph::GetLineLabelMask() const
{
    return _lineLabelMask;
}

void RetroFuturaGUI::Line3dGraph::EnableHoverValue(const bool enable)
{
    _showHoverValue = enable;
}

bool RetroFuturaGUI::Line3dGraph::IsHoverValueEnabled() const
{
    return _showHoverValue;
}

RetroFuturaGUI::Glow& RetroFuturaGUI::Line3dGraph::GetLineGlow()
{
    return _lineGlow;
}

const RetroFuturaGUI::Glow& RetroFuturaGUI::Line3dGraph::GetLineGlow() const
{
    return _lineGlow;
}

void RetroFuturaGUI::Line3dGraph::EnableGlowLineColor(const bool enable)
{
    _isGlowLineColorEnabled = enable;
}

bool RetroFuturaGUI::Line3dGraph::IsGlowLineColorEnabled() const
{
    return _isGlowLineColorEnabled;
}

RetroFuturaGUI::PointMarker& RetroFuturaGUI::Line3dGraph::GetPointMarker()
{
    return _pointMarker;
}

const RetroFuturaGUI::PointMarker& RetroFuturaGUI::Line3dGraph::GetPointMarker() const
{
    return _pointMarker;
}

RetroFuturaGUI::LineLabels& RetroFuturaGUI::Line3dGraph::GetLineLabels()
{
    return _lineLabels;
}

const RetroFuturaGUI::LineLabels& RetroFuturaGUI::Line3dGraph::GetLineLabels() const
{
    return _lineLabels;
}

bool RetroFuturaGUI::Line3dGraph::GetHoveredPoint(uSize& outLine, uSize& outPoint) const
{
    if(!_lineHovered)
        return false;

    outLine = _hoveredLineIndex;
    outPoint = _hoveredPointIndex;
    return true;
}

void RetroFuturaGUI::Line3dGraph::Connect_OnHoverChanged(const typename Signal<uSize, uSize>::Slot& slot, const bool async)
{
    if(async)
        _onHoverChangedAsync.Connect(slot);
    else
        _onHoverChanged.Connect(slot);
}

void RetroFuturaGUI::Line3dGraph::Disconnect_OnHoverChanged(const typename Signal<uSize, uSize>::Slot& slot)
{
    _onHoverChanged.Disconnect(slot);
    _onHoverChangedAsync.Disconnect(slot);
}

void RetroFuturaGUI::Line3dGraph::Connect_OnHoverEnded(const typename Signal<>::Slot& slot, const bool async)
{
    if(async)
        _onHoverEndedAsync.Connect(slot);
    else
        _onHoverEnded.Connect(slot);
}

void RetroFuturaGUI::Line3dGraph::Disconnect_OnHoverEnded(const typename Signal<>::Slot& slot)
{
    _onHoverEnded.Disconnect(slot);
    _onHoverEndedAsync.Disconnect(slot);
}

void RetroFuturaGUI::Line3dGraph::Connect_OnPointClicked(const typename Signal<uSize, uSize>::Slot& slot, const bool async)
{
    if(async)
        _onPointClickedAsync.Connect(slot);
    else
        _onPointClicked.Connect(slot);
}

void RetroFuturaGUI::Line3dGraph::Disconnect_OnPointClicked(const typename Signal<uSize, uSize>::Slot& slot)
{
    _onPointClicked.Disconnect(slot);
    _onPointClickedAsync.Disconnect(slot);
}

void RetroFuturaGUI::Line3dGraph::interact()
{
    if(!_parentWindow)
        return;

    updatePoints(); //so the pointer is tested against the lines of the current data
    const PointerState pointer { readPointer() };
    const bool wasHovered { _lineHovered };
    const uSize
        previousLine { _hoveredLineIndex },
        previousPoint { _hoveredPointIndex };

    followHover(pointer);
    emitHoverChange(wasHovered, previousLine, previousPoint);
    followPointClick(pointer);
}

void RetroFuturaGUI::Line3dGraph::growLinesTo(const uSize lineCount)
{
    while(_lines.size() < lineCount)
        _lines.push_back(std::make_unique<Polyline3d>(&_projection));

    _data.resize(_lines.size());
    _points.resize(_lines.size());
    growLabelsTo(_lines.size());
}

void RetroFuturaGUI::Line3dGraph::updateGrid()
{
    if(!_isGridBound)
        return;

    const uSize
        columnCount { _grid._ColumnCount },
        rowCount { 2 > columnCount ? 0 : _grid._Values.size() / columnCount };
    growLinesTo(rowCount);
    _gridRows.resize(rowCount);
    _gridRange = rowCount ? Vector2(_grid._Values.front()) : Vector2(0.0f);

    for(uSize row { 0 }; row < rowCount; ++row)
    {
        std::vector<Vector3>& points { _gridRows[row] };
        points.resize(columnCount);
        const f32 z { 1 < rowCount ? std::lerp(_zRange._X, _zRange._Y, static_cast<f32>(row) / static_cast<f32>(rowCount - 1)) : _zRange._X };

        for(uSize column { 0 }; column < columnCount; ++column)
        {
            const f32 height { _grid._Values[row * columnCount + column] };
            points[column] = Vector3(std::lerp(_xRange._X, _xRange._Y, static_cast<f32>(column) / static_cast<f32>(columnCount - 1)), height, z);
            _gridRange = Vector2((std::min)(_gridRange._X, height), (std::max)(_gridRange._Y, height));
        }
    }

    //Lines past the grid's rows draw nothing!
    for(uSize lineIndex { 0 }; lineIndex < _data.size(); ++lineIndex)
        _data[lineIndex] = lineIndex < rowCount ? std::span<const Vector3>(_gridRows[lineIndex]) : std::span<const Vector3> {};
}

void RetroFuturaGUI::Line3dGraph::updatePoints()
{
    updateGrid();

    //Moved as they are laid out, so the data stays as its owner wrote it
    const Vector3 middle { getAxesMiddle() };
    const f32 scale { _pulse.getScale() };

    for(uSize lineIndex { 0 }; lineIndex < _points.size() && lineIndex < _data.size(); ++lineIndex)
    {
        std::vector<Vector3>& points { _points[lineIndex] };
        const std::span<const Vector3> data { _data[lineIndex] };
        points.clear();

        for(uSize index { 0 }; index < data.size(); ++index)
        {
            const f32 alongLine { 1 < data.size() ? static_cast<f32>(index) / static_cast<f32>(data.size() - 1) : 0.0f };
            points.push_back(valueToLayout(movePoint(data[index], alongLine, middle, scale)));
        }
    }
}

RetroFuturaGUI::Vector3 RetroFuturaGUI::Line3dGraph::movePoint(const Vector3& value, const f32 alongLine, const Vector3& middle, const f32 scale) const
{
    Vector3 moved { value };

    if(_displacement.isMoving())
    {
        const f32 offset { _displacement.offsetAt(Vector2(alongLine, 0.0f)) };

        if(DisplacementDirection::Up == _displacement.GetDirection())
        {
            moved._Y += offset;
        }
        else
        {
            const Vector2 outward { moved._X - middle._X, moved._Z - middle._Z };
            const f32 distance { outward.GetLength() };

            //A point on the middle axis has no way out
            if(1.0e-6f < distance)
            {
                moved._X += outward._X / distance * offset;
                moved._Z += outward._Y / distance * offset;
            }
        }
    }

    return middle + (moved - middle) * scale;
}

void RetroFuturaGUI::Line3dGraph::drawLines()
{
    if(!HasLineGraphMode(_graphMask, LineGraphMask::Line))
        return;

    for(uSize lineIndex { 0 }; lineIndex < _lines.size(); ++lineIndex)
    {
        //The hovered line is drawn last, so it lies over the others where they cross on the screen
        if(_lineHovered && lineIndex == _hoveredLineIndex)
            continue;

        drawLine(lineIndex, _lineThickness);
    }

    if(_lineHovered)
        drawLine(_hoveredLineIndex, _lineThickness + _hoverThicknessIncrease);
}

void RetroFuturaGUI::Line3dGraph::drawLine(const uSize lineIndex, const f32 thickness)
{
    if(lineIndex >= _lines.size() || lineIndex >= _points.size())
        return;

    if(!_lines[lineIndex])
        return;

    _lines[lineIndex]->SetThickness(thickness);

    //A grid's line takes its colors by height
    if(_isGridBound && lineIndex < _data.size())
    {
        _lineHeights.clear();

        for(const Vector3& value : _data[lineIndex])
            _lineHeights.push_back(value._Y);

        _lines[lineIndex]->SetPoints(_points[lineIndex], _lineHeights);
        _lines[lineIndex]->SetColorMap(_colorMap.GetShownColors(), GetColorRange());
    }
    else
    {
        _lines[lineIndex]->SetPoints(_points[lineIndex]);
        _lines[lineIndex]->SetColorMap(std::span<const Vector4> {}, Vector2(0.0f));
    }

    //The line's own color, or the glow's first one
    const std::span<const Vector4> glowColors { _isGlowLineColorEnabled ? getLineColors(lineIndex) : _lineGlow.getDrawnColors() };
    const bool hasGlow { _lineGlow.isDrawn() && !glowColors.empty() };
    _lines[lineIndex]->SetGlow(hasGlow ? _lineGlow.getDrawnWidth() : 0.0f, hasGlow ? glowColors.front() : Vector4(0.0f));
    _lines[lineIndex]->Draw();
}

void RetroFuturaGUI::Line3dGraph::drawMarkers()
{
    if(!HasLineGraphMode(_graphMask, LineGraphMask::Scatter))
        return;

    for(uSize lineIndex { 0 }; lineIndex < _points.size(); ++lineIndex)
    {
        if(_lineHovered && lineIndex == _hoveredLineIndex)
            continue; //drawn last, as its line

        drawLineMarkers(lineIndex, 0.0f);
    }

    if(_lineHovered)
        drawLineMarkers(_hoveredLineIndex, _hoverThicknessIncrease);
}

void RetroFuturaGUI::Line3dGraph::drawLineMarkers(const uSize lineIndex, const f32 growth)
{
    if(lineIndex >= _points.size())
        return;

    //Placed where the frame puts each point, then drawn without it, so every marker faces the screen
    const Shader::FrameScope upright { Matrix4(), Shader::FrameComposition::Instead };

    for(const Vector3& point : _points[lineIndex])
    {
        if(!isInsideBox(point))
            continue; //drawn upright, a marker would be cut in half at a face. It goes as a whole

        _pointMarker.drawAt(toDrawn(point) + Vector3(0.0f, 0.0f, _markerDepth), 0.0f, getLineColors(lineIndex), growth);
    }
}

void RetroFuturaGUI::Line3dGraph::drawLineLabels()
{
    if(!HasLineLabelMode(_lineLabelMask, LineLabelMask::Always))
        return;

    Text& label { _lineLabels.GetText().GetElement() };

    for(uSize lineIndex { 0 }; lineIndex < _points.size(); ++lineIndex)
    {
        const std::string_view labelText { GetLabel(lineIndex) };

        if(_points[lineIndex].empty() || labelText.empty())
            continue;

        if(!isInsideBox(_points[lineIndex].front()))
            continue; //its line starts where the box cuts it away

        if(labelText != label.GetTextUTF8())
        {
            label.SetTextUTF8(labelText);
            fitClipBox(label);
        }

        if(_lineLabels.IsLineColorEnabled())
            label.SetColors(getLineColors(lineIndex));

        //Above the first point and to its right, so it starts where the line does
        const Vector3 start { toDrawn(_points[lineIndex].front()) };
        const f32 gap { _lineThickness * 0.5f + _labelGap };
        drawUpright(label, start + Vector3(gap + label.GetWidth() * 0.5f, gap + label.GetGlyphSize() * 0.5f, 1.0f));
    }
}

void RetroFuturaGUI::Line3dGraph::drawHover()
{
    if(!_lineHovered)
        return;

    if(_hoveredLineIndex >= _points.size() || _hoveredPointIndex >= _points[_hoveredLineIndex].size())
        return;

    const Vector3 drawnPoint { toDrawn(_points[_hoveredLineIndex][_hoveredPointIndex]) };

    //Where the lines have no markers, one shows on the hovered point
    if(!HasLineGraphMode(_graphMask, LineGraphMask::Scatter))
    {
        const Shader::FrameScope upright { Matrix4(), Shader::FrameComposition::Instead };
        _pointMarker.drawAt(drawnPoint + Vector3(0.0f, 0.0f, _markerDepth), 0.0f, getLineColors(_hoveredLineIndex), _hoverThicknessIncrease);
    }

    if(!HasLineLabelMode(_lineLabelMask, LineLabelMask::OnHover) && !_showHoverValue)
        return;

    const Vector2 markerSize { _pointMarker.GetSize() };
    const f32 gap { (std::max(markerSize._X, markerSize._Y) + _hoverThicknessIncrease) * 0.5f + _labelGap };
    drawHoverText(composeHoverText(), drawnPoint, gap, getLineColors(_hoveredLineIndex));
}

void RetroFuturaGUI::Line3dGraph::followHover(const PointerState& pointer)
{
    if(pointer._IsCaptured)
        return; //a ScrollView above has taken the pointer

    if(!_isEnabledFlag || !pointer._HasPosition)
    {
        _lineHovered = false;
        return;
    }

    //The hovered line keeps the pointer while it lies on its wider, hovered self
    uSize point { 0 };

    if(_lineHovered && measureHover(pointer._WindowPosition, _hoveredLineIndex, _hoverThicknessIncrease, point))
    {
        _hoveredPointIndex = point;
        return;
    }

    //Else the line nearest the pointer on the screen
    std::optional<f32> nearest {};

    for(uSize lineIndex { 0 }; lineIndex < _points.size(); ++lineIndex)
    {
        const std::optional<f32> distance { measureHover(pointer._WindowPosition, lineIndex, 0.0f, point) };

        if(!distance || (nearest && *distance >= *nearest))
            continue;

        nearest = distance;
        _hoveredLineIndex = lineIndex;
        _hoveredPointIndex = point;
    }

    _lineHovered = nearest.has_value();
}

std::optional<f32> RetroFuturaGUI::Line3dGraph::measureHover(const Vector2& windowPoint, const uSize lineIndex, const f32 growth, uSize& outPoint) const
{
    if(lineIndex >= _points.size())
        return std::nullopt;

    const std::vector<Vector3>& points { _points[lineIndex] };
    const bool
        hasLine { HasLineGraphMode(_graphMask, LineGraphMask::Line) },
        hasMarkers { HasLineGraphMode(_graphMask, LineGraphMask::Scatter) };
    const Vector2 markerSize { _pointMarker.GetSize() + Vector2(growth) };
    const f32
        markerRadius { std::max(markerSize._X, markerSize._Y) * 0.5f },
        lineRadius { (_lineThickness + growth) * 0.5f };
    std::optional<f32> nearest {};
    std::optional<Vector2> previous {};
    f32 nearestPointDistance { std::numeric_limits<f32>::max() };
    uSize nearestPoint { 0 };

    for(uSize pointIndex { 0 }; pointIndex < points.size(); ++pointIndex)
    {
        const Vector3 drawnPoint { toDrawn(points[pointIndex]) };
        const std::optional<Vector2> onWindow { drawnToWindow(drawnPoint) };

        //              v  What the box cuts away isn't there to hover!
        if(!onWindow || !isInsideBox(points[pointIndex]))
        {
            previous.reset();
            continue;
        }

        const f32 pointDistance { windowPoint.GetDistance(*onWindow) };

        if(pointDistance < nearestPointDistance)
        {
            nearestPointDistance = pointDistance;
            nearestPoint = pointIndex;
        }

        //A marker shrinks with its distance under perspective
        if(hasMarkers && markerRadius * getWindowScale(drawnPoint) >= pointDistance)
            nearest = (std::min)(nearest.value_or(pointDistance), pointDistance);

        //The segment from the point before, as it lies on the screen
        if(hasLine && previous)
        {
            const Vector2 segment { *onWindow - *previous };
            const f32
                lengthSquared { segment.DotProduct(segment) },
                along { 0.0f == lengthSquared ? 0.0f : std::clamp((windowPoint - *previous).DotProduct(segment) / lengthSquared, 0.0f, 1.0f) },
                segmentDistance { windowPoint.GetDistance(*previous + along * segment) };

            if(lineRadius >= segmentDistance)
                nearest = (std::min)(nearest.value_or(segmentDistance), segmentDistance);
        }

        previous = onWindow;
    }

    if(nearest)
        outPoint = nearestPoint;

    return nearest;
}

void RetroFuturaGUI::Line3dGraph::emitHoverChange(const bool wasHovered, const uSize previousLine, const uSize previousPoint)
{
    if(!_lineHovered)
    {
        if(!wasHovered)
            return;

        _onHoverEndedAsync.EmitAsync();
        _onHoverEnded.Emit();
        return;
    }

    if(wasHovered && previousLine == _hoveredLineIndex && previousPoint == _hoveredPointIndex)
        return;

    _onHoverChangedAsync.EmitAsync(_hoveredLineIndex, _hoveredPointIndex);
    _onHoverChanged.Emit(_hoveredLineIndex, _hoveredPointIndex);
}

void RetroFuturaGUI::Line3dGraph::followPointClick(const PointerState& pointer)
{
    const bool isPressedNow { pointer._LeftButtonPressed && !_wasPressed };
    _wasPressed = pointer._LeftButtonPressed;

    if(!isPressedNow || pointer._IsCaptured || !_lineHovered)
        return;

    _onPointClickedAsync.EmitAsync(_hoveredLineIndex, _hoveredPointIndex);
    _onPointClicked.Emit(_hoveredLineIndex, _hoveredPointIndex);
}

std::string RetroFuturaGUI::Line3dGraph::composeHoverText() const
{
    if(_hoveredLineIndex >= _data.size() || _hoveredPointIndex >= _data[_hoveredLineIndex].size())
        return {};

    const Vector3 value { _data[_hoveredLineIndex][_hoveredPointIndex] };
    const std::string
        label { HasLineLabelMode(_lineLabelMask, LineLabelMask::OnHover) ? std::string(GetLabel(_hoveredLineIndex)) : std::string {} },
        values { _showHoverValue ? std::format("({:.2f}, {:.2f}, {:.2f})", value._X, value._Y, value._Z) : std::string {} };

    if(label.empty())
        return values;

    if(values.empty())
        return label;

    return std::format("{}: {}", label, values);
}

std::span<const RetroFuturaGUI::Vector4> RetroFuturaGUI::Line3dGraph::getLineColors(const uSize lineIndex) const
{
    static const Vector4 noLine { 1.0f };

    if(lineIndex >= _lines.size())
        return std::span<const Vector4>(&noLine, 1);

    if(!_lines[lineIndex])
        return std::span<const Vector4>(&noLine, 1);

    return std::span<const Vector4>(&_lines[lineIndex]->GetColor(), 1);
}

void RetroFuturaGUI::Line3dGraph::followGlowFlavors()
{
    if(StylingManager::GetGeneration() == _glowStyleGeneration && _flavorHashes == _glowFlavorHashes)
        return;

    _glowStyleGeneration = StylingManager::GetGeneration();
    _glowFlavorHashes = _flavorHashes;
    _lineGlow.followFlavors(&_flavorHashes, StylePart::Graph);
}