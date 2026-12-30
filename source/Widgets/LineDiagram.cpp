#include "LineDiagram.hpp"
#include "Surface.hpp"
#include "FillStyle.hpp"
#include "config.hpp"
#include "Input.hpp"
#include "PlatformBridge.hpp"
#include "Math.hpp"
#include <algorithm>
#include <cmath>
#include <format>


RetroFuturaGUI::LineDiagram::LineDiagram(std::string_view name, Projection* projection, IHierarchyNode* parentWidget, const WidgetTypeID parentWidgetTypeID, Surface* parentWindow)
    : IRangedMultiValue(name, projection, parentWidget, parentWidgetTypeID, parentWindow)
{
    _widgetTypeID = WidgetTypeID::LineDiagram;

    if(!_elementProjection)
        return;

    _hoverText.SetTransitionSettings(&_transitionSettings);
    _lineGlow.SetTransitionSettings(&_transitionSettings);
    followGlowFlavors();
    useSubPartFlavors(_hoverText.GetBackground(), StylePart::HoverTextBackground);
    useSubPartFlavors(_hoverText.GetText(), StylePart::HoverTextText);
    useSubPartFlavors(_pointMarker, StylePart::PointMarker);
    _lineLabels.SetTransitionSettings(&_transitionSettings);
    useSubPartFlavors(_lineLabels.GetText(), StylePart::LineLabelsText);
    _indicator.SetSize(Vector2(10.0f), ElementSizing::Pixels);
    _indicator.SetType(IndicatorType::Circle);
    _indicator.GetBorder().SetBuiltInWidth(styleKey(), 2.0f);
}

void RetroFuturaGUI::LineDiagram::Draw()
{
    updatePoints(); //again, since the Update loop may have handed over new data after Interact (just like a playback its frequency bands)
    alignElementsToTrack(); //at every draw, since the data and the axes' fonts may change at any time
    _background.Draw();
    _border.Draw();
    drawAxes();
    drawGraph();
    drawPointMarkers();
    drawLineLabels();
    drawHoverPointer();
}

void RetroFuturaGUI::LineDiagram::SetGraphMask(const LineGraphMask mask)
{
    _graphMask = mask;
    alignElementsToTrack(); //the markers may reach further than the lines
}

RetroFuturaGUI::LineGraphMask RetroFuturaGUI::LineDiagram::GetGraphMask() const
{
    return _graphMask;
}

void RetroFuturaGUI::LineDiagram::SetLabel(const uSize index, std::string_view labelText)
{
    growLinesTo(index + 1);
    alignElementsToTrack();

    if(index >= _labels.size())
        return;

    _labels[index] = labelText;
}

std::string_view RetroFuturaGUI::LineDiagram::GetLabel(const uSize index) const
{
    if(index >= _labels.size())
        return {};

    return _labels[index];
}

void RetroFuturaGUI::LineDiagram::SetLineColor(const uSize lineIndex, const Vector4 color)
{
    growLinesTo(lineIndex + 1);
    alignElementsToTrack();

    if(lineIndex >= _lines.size())
        return;

    if(!_lines[lineIndex])
        return;

    _lines[lineIndex]->SetColor(color);
}

RetroFuturaGUI::Vector4 RetroFuturaGUI::LineDiagram::GetLineColor(const uSize lineIndex) const
{
    if(lineIndex >= _lines.size())
        return Vector4(0.0f);

    if(!_lines[lineIndex])
        return Vector4(0.0f);

    return _lines[lineIndex]->GetColor();
}

void RetroFuturaGUI::LineDiagram::SetLineThickness(const f32 thickness)
{
    _lineThickness = thickness;
    alignElementsToTrack();
}

f32 RetroFuturaGUI::LineDiagram::GetLineThickness() const
{
    return _lineThickness;
}

void RetroFuturaGUI::LineDiagram::SetLabelFontFamily(std::string_view fontFamily, const f32 fontSize, const FontSizeUnit sizeUnit, const PlatformBridge::Fonts::Slant slant, const PlatformBridge::Fonts::Weight fontWeight)
{
    _labelFontFamily = fontFamily;
    _labelFontSize = FontManager::ToPixels(fontSize, sizeUnit);
    _labelFontSlant = slant;
    _labelFontWeight = fontWeight;

    applyLabelFont(&_lineLabels.GetText().GetElement());
    applyLabelFont(&_hoverText.GetText().GetElement());
}

const std::string& RetroFuturaGUI::LineDiagram::GetLabelFontFamily() const
{
    return _labelFontFamily;
}

PlatformBridge::Fonts::Slant RetroFuturaGUI::LineDiagram::GetLabelFontSlant() const
{
    return _labelFontSlant;
}

PlatformBridge::Fonts::Weight RetroFuturaGUI::LineDiagram::GetLabelFontWeight() const
{
    return _labelFontWeight;
}

f32 RetroFuturaGUI::LineDiagram::GetLabelFontSize(const FontSizeUnit sizeUnit) const
{
    return FontManager::FromPixels(_labelFontSize, sizeUnit);
}

void RetroFuturaGUI::LineDiagram::SetLineLabelMask(const LineLabelMask mask)
{
    _lineLabelMask = mask;
}

RetroFuturaGUI::LineLabelMask RetroFuturaGUI::LineDiagram::GetLineLabelMask() const
{
    return _lineLabelMask;
}

void RetroFuturaGUI::LineDiagram::EnableHoverValue(const bool enable)
{
    _showHoverValue = enable;
}

bool RetroFuturaGUI::LineDiagram::IsHoverValueEnabled() const
{
    return _showHoverValue;
}

RetroFuturaGUI::HoverText& RetroFuturaGUI::LineDiagram::GetHoverText()
{
    return _hoverText;
}

const RetroFuturaGUI::HoverText& RetroFuturaGUI::LineDiagram::GetHoverText() const
{
    return _hoverText;
}

RetroFuturaGUI::PointMarker& RetroFuturaGUI::LineDiagram::GetPointMarker()
{
    return _pointMarker;
}

const RetroFuturaGUI::PointMarker& RetroFuturaGUI::LineDiagram::GetPointMarker() const
{
    return _pointMarker;
}

RetroFuturaGUI::LineLabels& RetroFuturaGUI::LineDiagram::GetLineLabels()
{
    return _lineLabels;
}

const RetroFuturaGUI::LineLabels& RetroFuturaGUI::LineDiagram::GetLineLabels() const
{
    return _lineLabels;
}

void RetroFuturaGUI::LineDiagram::alignElementsToTrack()
{
    growLinesTo(_dataCount.size());

    const Background* track { getTrack() };

    if(!track)
        return;

    layoutPlot();

    for(uSize lineIndex { 0 }; lineIndex < _lines.size(); ++lineIndex)
        alignLine(lineIndex, *track);
}

RetroFuturaGUI::Vector2 RetroFuturaGUI::LineDiagram::getPlotInset() const
{
    f32 inset { 0.0f };

    if(HasLineGraphMode(_graphMask, LineGraphMask::Line))
        inset = _lineThickness + _hoverThicknessIncrease;

    if(HasLineGraphMode(_graphMask, LineGraphMask::Scatter))
    {
        const Vector2 markerSize { _pointMarker.GetSize() };
        inset = std::max(inset, (std::max(markerSize._X, markerSize._Y) + _hoverThicknessIncrease) * 0.5f); //the hovered line's markers grow
    }

    return Vector2(inset);
}

RetroFuturaGUI::Vector2 RetroFuturaGUI::LineDiagram::toPlotPoint(const Vector2& point) const
{
    return _dataArea._Center + point * _dataArea._Size;
}

void RetroFuturaGUI::LineDiagram::growLinesTo(const uSize lineCount)
{
    if(!_elementProjection)
        return;

    while(_lines.size() < lineCount)
        _lines.push_back(std::make_unique<Polyline>(_elementProjection));

    if(_labels.size() < _lines.size())
        _labels.resize(_lines.size());

    _points.resize(_lines.size());
}

void RetroFuturaGUI::LineDiagram::alignLine(const uSize lineIndex, const Background& track)
{
    if(lineIndex >= _lines.size())
        return;

    if(!_lines[lineIndex])
        return;

    _lines[lineIndex]->SetPosition(toWorldSpace(_dataArea._Center, track, 0.02f));
    _lines[lineIndex]->SetSize(Vector3(_dataArea._Size, 1.0f));
    _lines[lineIndex]->SetRotation(track.GetRotation());
}

void RetroFuturaGUI::LineDiagram::updatePoints()
{
    // An empty set draws nothing, so every line starts out empty
    for(std::vector<Vector2>& points : _points)
        points.clear();

    for(uSize lineIndex { 0 }; lineIndex < _points.size(); ++lineIndex)
        updateLinePoints(lineIndex);
}

void RetroFuturaGUI::LineDiagram::updateLinePoints(const uSize lineIndex)
{
    if(lineIndex >= _points.size() || lineIndex >= _dataCount.size())
        return;

    if(0 == _dataCount[lineIndex])
        return;

    // Stretched, every line spans the track by its own length. Spaced by the longest set, a shorter one either ends where its
    // data does or holds its last value up to the end of the track
    const bool isStretched { LineSpacing::Stretched == _lineSpacing };
    const uSize
        dataCount { _dataCount[lineIndex] },
        pointCount { !isStretched && _clampToLastValue ? _maxDataCount : dataCount },
        spacingCount { isStretched ? dataCount : _maxDataCount };

    // A single point draws no line, but a marker at the track's start
    std::vector<Vector2>& points { _points[lineIndex] };
    const f32 xStep { 1 < spacingCount ? 1.0f / static_cast<f32>(spacingCount - 1) : 0.0f };

    for(uSize i { 0 }; i < pointCount; ++i)
    {
        // A value beyond the min/max range is drawn at the track's 
        const f32 value { getDataValueAsF32(lineIndex, std::min(i, dataCount - 1)) };
        points.emplace_back(static_cast<f32>(i) * xStep - 0.5f, std::clamp(getRangeFraction(value), 0.0f, 1.0f) - 0.5f);
    }
}

void RetroFuturaGUI::LineDiagram::drawGraph()
{
    followGlowFlavors();

    if(!_graph.IsShown() || !HasLineGraphMode(_graphMask, LineGraphMask::Line))
        return;

    for(uSize lineIndex { 0 }; lineIndex < _lines.size(); ++lineIndex)
    {
        // hovered line is drawn last, so it lies over the others
        if(_lineHovered && lineIndex == _hoveredLineIndex)
            continue;

        drawLine(lineIndex, _lineThickness);
    }

    if(_lineHovered)
        drawLine(_hoveredLineIndex, _lineThickness + _hoverThicknessIncrease);
}

void RetroFuturaGUI::LineDiagram::drawLine(const uSize lineIndex, const f32 thickness)
{
    if(lineIndex >= _lines.size() || lineIndex >= _points.size())
        return;

    if(!_lines[lineIndex])
        return;

    _lines[lineIndex]->SetThickness(thickness);
    _lines[lineIndex]->SetPoints(_points[lineIndex]);

    //The line's own color, or the glow's first one
    const std::span<const Vector4> glowColors { _isGlowLineColorEnabled ? getLineColors(lineIndex) : _lineGlow.getDrawnColors() }; //what the fill shows now, its transition and flash included
    const bool hasGlow { _lineGlow.isDrawn() && !glowColors.empty() };
    _lines[lineIndex]->SetGlow(hasGlow ? _lineGlow.getDrawnWidth() : 0.0f, hasGlow ? glowColors.front() : Vector4(0.0f));
    _lines[lineIndex]->Draw();
}

void RetroFuturaGUI::LineDiagram::drawPointMarkers()
{
    if(!_graph.IsShown() || !HasLineGraphMode(_graphMask, LineGraphMask::Scatter))
        return;

    const Background* track { getTrack() };

    if(!track)
        return;

    for(uSize lineIndex { 0 }; lineIndex < _points.size(); ++lineIndex)
    {
        if(_lineHovered && lineIndex == _hoveredLineIndex)
            continue; //drawn last, as its line

        drawLineMarkers(lineIndex, *track, 0.0f);
    }

    if(_lineHovered)
        drawLineMarkers(_hoveredLineIndex, *track, _hoverThicknessIncrease);
}

void RetroFuturaGUI::LineDiagram::drawLineMarkers(const uSize lineIndex, const Background& track, const f32 growth)
{
    if(lineIndex >= _points.size() || lineIndex >= _dataCount.size())
        return;

    //A point past the end of a shorter set only holds its last value, so it gets no marker.
    const uSize markedCount { std::min(_points[lineIndex].size(), _dataCount[lineIndex]) };

    for(uSize pointIndex { 0 }; pointIndex < markedCount; ++pointIndex)
        _pointMarker.drawAt(toWorldSpace(toPlotPoint(_points[lineIndex][pointIndex]), track, 0.022f), track.GetRotation()._Z, getLineColors(lineIndex), growth); //over the lines, under the labels
}

void RetroFuturaGUI::LineDiagram::drawLineLabels()
{
    if(!_graph.IsShown() || !HasLineLabelMode(_lineLabelMask, LineLabelMask::Always))
        return;

    const Background* track { getTrack() };

    if(!track)
        return;

    // Labels of lines that start together overlap at the same depth. GL_LEQUAL lets a later one draw over an earlier one
    GLint depthFunction { GL_LESS };
    glGetIntegerv(GL_DEPTH_FUNC, &depthFunction);
    glDepthFunc(GL_LEQUAL);

    for(uSize lineIndex { 0 }; lineIndex < _labels.size(); ++lineIndex)
        drawLineLabel(lineIndex, *track);

    glDepthFunc(static_cast<GLenum>(depthFunction));
}

void RetroFuturaGUI::LineDiagram::drawLineLabel(const uSize lineIndex, const Background& track)
{
    if(lineIndex >= _labels.size() || lineIndex >= _points.size())
        return;

    if(_labels[lineIndex].empty())
        return;

    // A line too short to draw has no start to label, unless its first point has a marker
    const uSize drawnPointCount { HasLineGraphMode(_graphMask, LineGraphMask::Scatter) ? 1u : 2u };

    if(drawnPointCount > _points[lineIndex].size())
        return;

    // One text styles every label, so each takes its string in turn
    Text& label { _lineLabels.GetText().GetElement() };

    if(_labels[lineIndex] != label.GetTextUTF8())
    {
        label.SetTextUTF8(_labels[lineIndex]);
        fitClipBox(label);
    }

    const Vector2 start { toPlotPoint(_points[lineIndex].front()) };
    const Vector2 extents { getUprightExtents(Vector2(label.GetWidth() * 0.5f, label.GetGlyphSize() * 0.5f), track) };
    const f32
        gap { _lineThickness * 0.5f + _labelGap },
        aboveY { start._Y + gap + extents._Y },
        centerY { aboveY + extents._Y > track.GetSize()._Y * 0.5f ? start._Y - gap - extents._Y : aboveY }; // below the line where above would leave the track

    if(_lineLabels.IsLineColorEnabled())
        label.SetColors(getLineColors(lineIndex));

    // a label's left edge lines up with the line's first point and sits just above that point.
    // Text is centered and therefore offsetted by half of its width
    label.SetRotation(Vector3(0.0f)); //upright whichever way the track runs; the widget's own turn is in its frame
    label.SetPosition(toWorldSpace(Vector2(start._X + extents._X, centerY), track, 0.025f));
    label.Draw();
}

void RetroFuturaGUI::LineDiagram::drawHoverPointer()
{
    if(!_lineHovered)
        return;

    const Background* track { getTrack() };

    if(!track)
        return;

    if(_hoveredLineIndex >= _points.size() || _hoveredPointIndex >= _points[_hoveredLineIndex].size())
        return;

    const Vector2 pointerPosition { toPlotPoint(_points[_hoveredLineIndex][_hoveredPointIndex]) };
    drawHoverMarker(pointerPosition, *track);
    drawHoverText(pointerPosition, *track);
}

void RetroFuturaGUI::LineDiagram::drawHoverMarker(const Vector2& pointerPosition, const Background& track)
{
    if(!_indicator.IsShown())
        return;

    _indicator.Place(toWorldSpace(pointerPosition, track, 0.03f), track.GetRotation());
    drawIndicator();
}

void RetroFuturaGUI::LineDiagram::drawHoverText(const Vector2& pointerPosition, const Background& track)
{
    if(!HasLineLabelMode(_lineLabelMask, LineLabelMask::OnHover) && !_showHoverValue)
        return;

    Text& hoverText { _hoverText.GetText().GetElement() };
    const std::string text { composeHoverText() };

    if(text != hoverText.GetTextUTF8())
    {
        hoverText.SetTextUTF8(text);
        fitClipBox(hoverText);
    }

    const f32 glyphSize { hoverText.GetGlyphSize() };
    const Vector2
        boxSize { hoverText.GetWidth() + _hoverTextPadding * 2.0f, glyphSize * 1.1f + _hoverTextPadding * 2.0f },
        textOffset { 0.0f, glyphSize * 0.15f },
        pointerSize { _indicator.IsShown() ? _indicator.GetDrawnSize() : Vector2(0.0f) },
        halfTrack { track.GetSize() * 0.5f },
        extents { getUprightExtents(boxSize * 0.5f, track) }; //the upright box's reach along the track
    const f32
        gap { std::max(std::max(pointerSize._X, pointerSize._Y), _lineThickness + _hoverThicknessIncrease) * 0.5f + _labelGap },
        rightX { pointerPosition._X + gap + extents._X },
        aboveY { pointerPosition._Y + gap + extents._Y },
        centerX { rightX + extents._X > halfTrack._X ? pointerPosition._X - gap - extents._X : rightX }, // left of the pointer where right would leave the track
        centerY { aboveY + extents._Y > halfTrack._Y ? pointerPosition._Y - gap - extents._Y : aboveY }; // below it where above would

    const Vector2 boxCenter { centerX, centerY };
    Background& box { _hoverText.GetBackground() };
    box.SetSize(boxSize);
    const Vector3 boxPosition { toWorldSpace(boxCenter, track, 0.04f) };
    box.SetRotation(Vector3(0.0f)); //upright, as the labels
    box.SetPosition(boxPosition);
    box.Draw();

    if(_hoverText.IsLineColorEnabled())
        hoverText.SetColors(getLineColors(_hoveredLineIndex));

    hoverText.SetRotation(Vector3(0.0f));
    hoverText.SetPosition(boxPosition + Vector3(textOffset, 0.005f)); //the offset is upright too
    hoverText.Draw();
}

std::string RetroFuturaGUI::LineDiagram::composeHoverText() const
{
    if(_hoveredLineIndex >= _dataCount.size())
        return {};

    if(0 == _dataCount[_hoveredLineIndex])
        return {};

    // A point past the end of a shorter set holds its last value
    const uSize dataIndex { std::min(_hoveredPointIndex, _dataCount[_hoveredLineIndex] - 1) };
    const std::string
        label { HasLineLabelMode(_lineLabelMask, LineLabelMask::OnHover) ? getLineLabelText(_hoveredLineIndex) : std::string {} },
        value { _showHoverValue ? getDataValueAsString(_hoveredLineIndex, dataIndex) : std::string {} };

    if(label.empty())
        return value;

    if(value.empty())
        return label;

    return std::format("{}: {}", label, value);
}

std::string RetroFuturaGUI::LineDiagram::getLineLabelText(const uSize lineIndex) const
{
    if(lineIndex >= _labels.size())
        return {};

    return _labels[lineIndex];
}

std::span<const RetroFuturaGUI::Vector4> RetroFuturaGUI::LineDiagram::getLineColors(const uSize lineIndex) const
{
    static const Vector4 noLine { 1.0f };

    if(lineIndex >= _lines.size())
        return std::span<const Vector4>(&noLine, 1);

    if(!_lines[lineIndex])
        return std::span<const Vector4>(&noLine, 1);

    return std::span<const Vector4>(&_lines[lineIndex]->GetColor(), 1);
}

void RetroFuturaGUI::LineDiagram::applyLabelFont(Text* text) const
{
    if(!text)
        return;

    if(_labelFontFamily.empty())
        return;

    text->SetFontFamily(_labelFontFamily, _labelFontSize, FontSizeUnit::Pixels, _labelFontSlant, _labelFontWeight);
    const std::string content { text->GetTextUTF8() };
    text->SetTextUTF8(content);
    fitClipBox(*text);
}

void RetroFuturaGUI::LineDiagram::fitClipBox(Text& text)
{
    // Centered text sits around its position with the baseline half a glyph below it - twice the glyph height leaves room for ascenders and descenders
    text.SetParentSize(Vector2(text.GetWidth() + 2.0f, text.GetGlyphSize() * 2.0f));
}

void RetroFuturaGUI::LineDiagram::interact()
{
    if(!_parentWindow)
        return;

    updatePoints(); //so the cursor is tested against the lines of the current data
    const PointerState pointer { readPointer() };
    const bool wasHovered { _lineHovered };
    const uSize
        previousLine { _hoveredLineIndex },
        previousPoint { _hoveredPointIndex };

    followHover(pointer);
    emitHoverChange(wasHovered, previousLine, previousPoint);
    followPointClick(pointer);
}

void RetroFuturaGUI::LineDiagram::followHover(const PointerState& pointer)
{
    if(pointer._IsCaptured)
        return; //ScrollView above has taken the pointer

    const Vector2 mousePos { pointer._Position };
    const bool canHover { _isEnabledFlag && _graph.IsShown() && pointer._HasPosition && isPointInside(mousePos) };

    if(!canHover)
    {
        _lineHovered = false;
        return;
    }

    if(!_lineHovered || !isPointOnGraph(mousePos, _hoveredLineIndex, _hoverThicknessIncrease))
        _lineHovered = findHoveredLine(mousePos, _hoveredLineIndex);

    if(_lineHovered)
        _hoveredPointIndex = nearestPointIndex(mousePos, _hoveredLineIndex);
}

bool RetroFuturaGUI::LineDiagram::findHoveredLine(const Vector2& point, uSize& lineIndex) const
{
    for(uSize i { _points.size() }; 0 < i; --i)
    {
        if(!isPointOnGraph(point, i - 1, 0.0f))
            continue;

        lineIndex = i - 1;
        return true;
    }

    return false;
}

bool RetroFuturaGUI::LineDiagram::isPointOnGraph(const Vector2& point, const uSize lineIndex, const f32 growth) const
{
    if(HasLineGraphMode(_graphMask, LineGraphMask::Line) && isPointOnLine(point, lineIndex, _lineThickness + growth))
        return true;

    return HasLineGraphMode(_graphMask, LineGraphMask::Scatter) && isPointOnMarker(point, lineIndex, growth);
}

bool RetroFuturaGUI::LineDiagram::isPointOnMarker(const Vector2& point, const uSize lineIndex, const f32 growth) const
{
    const Background* track { getTrack() };

    if(!track)
        return false;

    if(lineIndex >= _points.size() || lineIndex >= _dataCount.size())
        return false;

    // Every shape fits the circle around the marker's box, which is close enough to point at
    const Vector2
        trackPoint { toTrackSpace(point, *track) },
        markerSize { _pointMarker.GetSize() + Vector2(growth) };
    const f32 radius { std::max(markerSize._X, markerSize._Y) * 0.5f };
    const uSize markedCount { std::min(_points[lineIndex].size(), _dataCount[lineIndex]) }; //as drawLineMarkers

    for(uSize i { 0 }; i < markedCount; ++i)
    {
        if(radius >= trackPoint.GetDistance(toPlotPoint(_points[lineIndex][i])))
            return true;
    }

    return false;
}

bool RetroFuturaGUI::LineDiagram::isPointOnLine(const Vector2& point, const uSize lineIndex, const f32 thickness) const
{
    const Background* track { getTrack() };

    if(!track)
        return false;

    if(lineIndex >= _points.size())
        return false;

    const std::vector<Vector2>& points { _points[lineIndex] };

    if(2 > points.size())
        return false;

    // In the track's frame the points only need scaling
    const Vector2 trackPoint { toTrackSpace(point, *track) };
    const f32 radius { thickness * 0.5f };

    for(uSize i { 1 }; i < points.size(); ++i)
    {
        const Vector2
            start { toPlotPoint(points[i - 1]) },
            segment { toPlotPoint(points[i]) - start };
        const f32
            segmentLengthSquared { segment.DotProduct(segment) },
            along { 0.0f == segmentLengthSquared ? 0.0f : std::clamp((trackPoint - start).DotProduct(segment) / segmentLengthSquared, 0.0f, 1.0f) };

        if(radius >= trackPoint.GetDistance(start + along * segment))
            return true;
    }

    return false;
}

uSize RetroFuturaGUI::LineDiagram::nearestPointIndex(const Vector2& point, const uSize lineIndex) const
{
    const Background* track { getTrack() };

    if(!track)
        return 0;

    if(lineIndex >= _points.size() || 2 > _points[lineIndex].size())
        return 0;

    if(0.0f == _dataArea._Size._X)
        return 0;

    // The points sit 1 / (spacing count - 1) of the plot apart, from its left edge at -0.5 to its right at 0.5: the longest set's
    // count, or the line's own when stretched
    const uSize spacingCount { LineSpacing::Stretched == _lineSpacing ? _points[lineIndex].size() : _maxDataCount };
    const f32
        plotFraction { (toTrackSpace(point, *track)._X - _dataArea._Center._X) / _dataArea._Size._X + 0.5f },
        nearest { std::round(plotFraction * static_cast<f32>(spacingCount - 1)) };

    return std::min(static_cast<uSize>(std::max(nearest, 0.0f)), _points[lineIndex].size() - 1);
}

RetroFuturaGUI::Vector2 RetroFuturaGUI::LineDiagram::toTrackSpace(const Vector2& point, const Background& track)
{
    const Vector2 offset { point - track.GetPosition().GetXY() };
    const f32 radians { Math::DegreesToRadians(-track.GetRotation()._Z) };

    return Vector2
    (
        offset._X * cos(radians) - offset._Y * sin(radians),
        offset._X * sin(radians) + offset._Y * cos(radians)
    );
}

RetroFuturaGUI::Vector3 RetroFuturaGUI::LineDiagram::toWorldSpace(const Vector2& trackPoint, const Background& track, const f32 zOffset)
{
    const f32 radians { Math::DegreesToRadians(track.GetRotation()._Z) };
    const Vector2 rotated
    (
        trackPoint._X * cos(radians) - trackPoint._Y * sin(radians),
        trackPoint._X * sin(radians) + trackPoint._Y * cos(radians)
    );

    return track.GetPosition() + Vector3(rotated, zOffset);
}
void RetroFuturaGUI::LineDiagram::SetLineSpacing(const LineSpacing spacing)
{
    _lineSpacing = spacing;
}

RetroFuturaGUI::LineSpacing RetroFuturaGUI::LineDiagram::GetLineSpacing() const
{
    return _lineSpacing;
}

RetroFuturaGUI::Vector2 RetroFuturaGUI::LineDiagram::getUprightExtents(const Vector2& halfSize, const Background& track)
{
    const f32
        radians { Math::DegreesToRadians(track.GetRotation()._Z) },
        cosine { std::abs(std::cos(radians)) },
        sine { std::abs(std::sin(radians)) };

    return Vector2(halfSize._X * cosine + halfSize._Y * sine, halfSize._X * sine + halfSize._Y * cosine);
}

RetroFuturaGUI::Glow& RetroFuturaGUI::LineDiagram::GetLineGlow()
{
    return _lineGlow;
}

const RetroFuturaGUI::Glow& RetroFuturaGUI::LineDiagram::GetLineGlow() const
{
    return _lineGlow;
}

void RetroFuturaGUI::LineDiagram::EnableGlowLineColor(const bool enable)
{
    _isGlowLineColorEnabled = enable;
}

bool RetroFuturaGUI::LineDiagram::IsGlowLineColorEnabled() const
{
    return _isGlowLineColorEnabled;
}

void RetroFuturaGUI::LineDiagram::followGlowFlavors()
{
    if(StylingManager::GetGeneration() == _glowStyleGeneration && _flavorHashes == _glowFlavorHashes)
        return;

    _glowStyleGeneration = StylingManager::GetGeneration();
    _glowFlavorHashes = _flavorHashes;
    _lineGlow.followFlavors(&_flavorHashes, StylePart::Graph);
}

void RetroFuturaGUI::LineDiagram::emitHoverChange(const bool wasHovered, const uSize previousLine, const uSize previousPoint)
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

void RetroFuturaGUI::LineDiagram::followPointClick(const PointerState& pointer)
{
    const bool isPressedNow { pointer._LeftButtonPressed && !_wasPressed };
    _wasPressed = pointer._LeftButtonPressed;

    if(!isPressedNow || pointer._IsCaptured || !_lineHovered)
        return;

    _onPointClickedAsync.EmitAsync(_hoveredLineIndex, _hoveredPointIndex);
    _onPointClicked.Emit(_hoveredLineIndex, _hoveredPointIndex);
}

bool RetroFuturaGUI::LineDiagram::GetHoveredPoint(uSize& outLine, uSize& outPoint) const
{
    if(!_lineHovered)
        return false;

    outLine = _hoveredLineIndex;
    outPoint = _hoveredPointIndex;
    return true;
}

void RetroFuturaGUI::LineDiagram::Connect_OnHoverChanged(const typename Signal<uSize, uSize>::Slot& slot, const bool async)
{
    if(async)
        _onHoverChangedAsync.Connect(slot);
    else
        _onHoverChanged.Connect(slot);
}

void RetroFuturaGUI::LineDiagram::Disconnect_OnHoverChanged(const typename Signal<uSize, uSize>::Slot& slot)
{
    _onHoverChanged.Disconnect(slot);
    _onHoverChangedAsync.Disconnect(slot);
}

void RetroFuturaGUI::LineDiagram::Connect_OnHoverEnded(const typename Signal<>::Slot& slot, const bool async)
{
    if(async)
        _onHoverEndedAsync.Connect(slot);
    else
        _onHoverEnded.Connect(slot);
}

void RetroFuturaGUI::LineDiagram::Disconnect_OnHoverEnded(const typename Signal<>::Slot& slot)
{
    _onHoverEnded.Disconnect(slot);
    _onHoverEndedAsync.Disconnect(slot);
}

void RetroFuturaGUI::LineDiagram::Connect_OnPointClicked(const typename Signal<uSize, uSize>::Slot& slot, const bool async)
{
    if(async)
        _onPointClickedAsync.Connect(slot);
    else
        _onPointClicked.Connect(slot);
}

void RetroFuturaGUI::LineDiagram::Disconnect_OnPointClicked(const typename Signal<uSize, uSize>::Slot& slot)
{
    _onPointClicked.Disconnect(slot);
    _onPointClickedAsync.Disconnect(slot);
}