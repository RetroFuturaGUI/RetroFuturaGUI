#include "GraphHolder.hpp"
#include "PlatformBridge.hpp"
#include "Surface.hpp"
#include "Shader.hpp"
#include "Window.hpp"
#include "Math.hpp"
#include <algorithm>
#include <cmath>
#include <format>
#include <limits>

RetroFuturaGUI::GraphHolder::GraphHolder(std::string_view name, Projection* projection, IHierarchyNode* parentWidget, const WidgetTypeID parentWidgetTypeID, Surface* parentWindow)
    : IWidget(name, projection, parentWidget, parentWidgetTypeID, parentWindow)
{
    _widgetTypeID = WidgetTypeID::GraphHolder;
    _boxFaces.SetBuiltInColors(styleKey(), std::array { Vector4(1.0f, 1.0f, 1.0f, 0.04f) }, ColorState::Enabled);
    _boxFaces.SetTransitionSettings(&_transitionSettings);
    useSubPartFlavors(_boxFaces, StylePart::BoxFaces);

    for(DiagramAxis* axis : { &_xAxis, &_yAxis, &_zAxis })
        axis->SetTransitionSettings(&_transitionSettings);

    useSubPartFlavors(_xAxis.GetTitle(), StylePart::XAxisTitle);
    useSubPartFlavors(_xAxis.GetRangeNumbers(), StylePart::XAxisRangeNumbers);
    useSubPartFlavors(_xAxis.GetRangeLines(), StylePart::XAxisRangeLines);
    useSubPartFlavors(_xAxis.GetAxisLine(), StylePart::XAxisLine);
    useSubPartFlavors(_yAxis.GetTitle(), StylePart::YAxisTitle);
    useSubPartFlavors(_yAxis.GetRangeNumbers(), StylePart::YAxisRangeNumbers);
    useSubPartFlavors(_yAxis.GetRangeLines(), StylePart::YAxisRangeLines);
    useSubPartFlavors(_yAxis.GetAxisLine(), StylePart::YAxisLine);
    useSubPartFlavors(_zAxis.GetTitle(), StylePart::ZAxisTitle);
    useSubPartFlavors(_zAxis.GetRangeNumbers(), StylePart::ZAxisRangeNumbers);
    useSubPartFlavors(_zAxis.GetRangeLines(), StylePart::ZAxisRangeLines);
    useSubPartFlavors(_zAxis.GetAxisLine(), StylePart::ZAxisLine);
}

bool RetroFuturaGUI::GraphHolder::RemoveWidget(std::string_view name)
{
    EnvironmentEntry* entry { findEntry(name) };

    if(!entry)
        return false;

    //Kept alive until the next Interact
    _removedWidgets.push_back(std::move(entry->_Widget));
    return true;
}

uSize RetroFuturaGUI::GraphHolder::GetWidgetCount() const
{
    return _entries.size();
}

bool RetroFuturaGUI::GraphHolder::SetPlacement(std::string_view name, const EnvironmentPlacement& placement)
{
    EnvironmentEntry* entry { findEntry(name) };

    if(!entry)
        return false;

    entry->_Placement = placement;
    placeWidget(*entry);
    return true;
}

const RetroFuturaGUI::EnvironmentPlacement* RetroFuturaGUI::GraphHolder::GetPlacement(std::string_view name) const
{
    const EnvironmentEntry* entry { findEntry(name) };

    if(!entry)
        return nullptr;

    return &entry->_Placement;
}

void RetroFuturaGUI::GraphHolder::ShowWidget(std::string_view name, const bool show)
{
    EnvironmentEntry* entry { findEntry(name) };

    if(!entry)
        return;

    entry->_Show = show;
}

bool RetroFuturaGUI::GraphHolder::IsWidgetShown(std::string_view name) const
{
    const EnvironmentEntry* entry { findEntry(name) };

    if(!entry)
        return false;

    return entry->_Show;
}

void RetroFuturaGUI::GraphHolder::SetAxisRange(const GraphAxis axis, const f32 min, const f32 max, const bool emitSignal)
{
    _ranges[indexOf(axis)] = Vector2(min, max);
    placeWidgets(); //what isn't a graph sits at a value of the data, which now lies elsewhere in the box

    if(emitSignal)
        emitAxisRangesChanged();
}

f32 RetroFuturaGUI::GraphHolder::GetAxisMin(const GraphAxis axis) const
{
    return _ranges[indexOf(axis)]._X;
}

f32 RetroFuturaGUI::GraphHolder::GetAxisMax(const GraphAxis axis) const
{
    return _ranges[indexOf(axis)]._Y;
}

f32 RetroFuturaGUI::GraphHolder::GetShownAxisMin(const GraphAxis axis) const
{
    return getShownRange(static_cast<uSize>(indexOf(axis)))._X;
}

f32 RetroFuturaGUI::GraphHolder::GetShownAxisMax(const GraphAxis axis) const
{
    return getShownRange(static_cast<uSize>(indexOf(axis)))._Y;
}

void RetroFuturaGUI::GraphHolder::SetZoom(const f32 zoom, const bool emitSignal)
{
    const f32 limited { std::clamp(zoom, _zoomLimits._X, _zoomLimits._Y) };

    if(limited == _zoom)
        return;

    _zoom = limited;
    placeWidgets();

    if(emitSignal)
        emitAxisRangesChanged();
}

f32 RetroFuturaGUI::GraphHolder::GetZoom() const
{
    return _zoom;
}

void RetroFuturaGUI::GraphHolder::SetZoomLimits(const f32 minimum, const f32 maximum)
{
    const f32 least { (std::max)(minimum, std::numeric_limits<f32>::min()) };
    _zoomLimits = Vector2(least, (std::max)(least, maximum));
    SetZoom(_zoom, false);
}

f32 RetroFuturaGUI::GraphHolder::GetMinimumZoom() const
{
    return _zoomLimits._X;
}

f32 RetroFuturaGUI::GraphHolder::GetMaximumZoom() const
{
    return _zoomLimits._Y;
}

void RetroFuturaGUI::GraphHolder::Connect_OnAxisRangesChanged(const typename Signal<>::Slot& slot, const bool async)
{
    if(async)
        _onAxisRangesChangedAsync.Connect(slot);
    else
        _onAxisRangesChanged.Connect(slot);
}

void RetroFuturaGUI::GraphHolder::Disconnect_OnAxisRangesChanged(const typename Signal<>::Slot& slot)
{
    _onAxisRangesChanged.Disconnect(slot);
    _onAxisRangesChangedAsync.Disconnect(slot);
}

RetroFuturaGUI::DiagramAxis& RetroFuturaGUI::GraphHolder::GetXAxis()
{
    return _xAxis;
}

const RetroFuturaGUI::DiagramAxis& RetroFuturaGUI::GraphHolder::GetXAxis() const
{
    return _xAxis;
}

RetroFuturaGUI::DiagramAxis& RetroFuturaGUI::GraphHolder::GetYAxis()
{
    return _yAxis;
}

const RetroFuturaGUI::DiagramAxis& RetroFuturaGUI::GraphHolder::GetYAxis() const
{
    return _yAxis;
}

RetroFuturaGUI::DiagramAxis& RetroFuturaGUI::GraphHolder::GetZAxis()
{
    return _zAxis;
}

const RetroFuturaGUI::DiagramAxis& RetroFuturaGUI::GraphHolder::GetZAxis() const
{
    return _zAxis;
}

RetroFuturaGUI::Background& RetroFuturaGUI::GraphHolder::GetBoxFaces()
{
    return _boxFaces;
}

const RetroFuturaGUI::Background& RetroFuturaGUI::GraphHolder::GetBoxFaces() const
{
    return _boxFaces;
}

void RetroFuturaGUI::GraphHolder::ShowBoxFaces(const bool show)
{
    _areBoxFacesShown = show;
}

bool RetroFuturaGUI::GraphHolder::AreBoxFacesShown() const
{
    return _areBoxFacesShown;
}

void RetroFuturaGUI::GraphHolder::SetViewRotation(const Vector2& degrees)
{
    //Tilted no further than looking straight down or up, and turned around within one round
    _viewRotation = Vector2(std::clamp(degrees._X, -90.0f, 90.0f), std::remainder(degrees._Y, 360.0f));
}

RetroFuturaGUI::Vector2 RetroFuturaGUI::GraphHolder::GetViewRotation() const
{
    return _viewRotation;
}

void RetroFuturaGUI::GraphHolder::SetInteractionMask(const GraphInteractionMask mask)
{
    _interactionMask = mask;
}

RetroFuturaGUI::GraphInteractionMask RetroFuturaGUI::GraphHolder::GetInteractionMask() const
{
    return _interactionMask;
}

void RetroFuturaGUI::GraphHolder::Draw()
{
    const Shader::FrameScope turned { getViewTurn(), Shader::FrameComposition::Inside };
    layOutAxes();
    drawBoxFaces();
    drawRangeLines();
    drawAxisLines();

    {
        //Until this block ends, the data and the models zoomed past the box are cut at its faces. The cut's constructor sets the box, its destructor takes it away again
        const Shader::VolumeClipScope cut { _position, _size + Vector3(_cutTolerance) };

        for(uSize index { 0 }; index < _entries.size(); ++index)
        {
            IWidget* widget { _entries[index]._Widget.get() };

            if(!widget || !_entries[index]._Show)
                continue;

            widget->DrawAtOpacity();
        }
    }

    drawAxisTexts();
}

void RetroFuturaGUI::GraphHolder::applySize(const Vector3& size)
{
    IWidget::applySize(size);
    placeWidgets();
}

void RetroFuturaGUI::GraphHolder::applyPosition(const Vector3& position)
{
    IWidget::applyPosition(position);
    placeWidgets();
}

void RetroFuturaGUI::GraphHolder::interact()
{
    _removedWidgets.clear(); //No slot of the removed widgets runs between frames!
    std::erase_if(_entries, [](const EnvironmentEntry& entry) { return !entry._Widget; });

    const Shader::FrameScope turned { getViewTurn(), Shader::FrameComposition::Inside };
    const PointerState pointer { readPointer() };
    const bool isPressStart { pointer._LeftButtonPressed && !_wasPressed };
    _wasPressed = pointer._LeftButtonPressed;
    followDrag(pointer, isPressStart);
    followZoom(pointer, isPressStart);

    for(uSize index { 0 }; index < _entries.size(); ++index)
    {
        IWidget* widget { _entries[index]._Widget.get() };

        if(!widget || !_entries[index]._Show)
            continue;

        widget->Interact();
    }
}

void RetroFuturaGUI::GraphHolder::update()
{
    for(const EnvironmentEntry& entry : _entries)
    {
        if(!entry._Widget)
            continue;

        if(!entry._Widget->GetMotions().IsEmpty())
            placeWidget(entry);
    }

    for(uSize index { 0 }; index < _entries.size(); ++index)
    {
        IWidget* widget { _entries[index]._Widget.get() };

        if(!widget)
            continue;

        widget->Update();
    }
}

RetroFuturaGUI::EnvironmentEntry* RetroFuturaGUI::GraphHolder::findEntry(std::string_view name)
{
    return const_cast<EnvironmentEntry*>(std::as_const(*this).findEntry(name));
}

const RetroFuturaGUI::EnvironmentEntry* RetroFuturaGUI::GraphHolder::findEntry(std::string_view name) const
{
    const auto entryIterator { std::ranges::find_if(_entries, [name](const EnvironmentEntry& entry) { return entry._Widget && name == entry._Widget->GetName(); }) };

    if(entryIterator == _entries.end())
        return nullptr;

    return &*entryIterator;
}

void RetroFuturaGUI::GraphHolder::placeWidget(const EnvironmentEntry& entry) const
{
    const Transitions::InstantScope instant { true };

    if(!entry._Widget)
        return;

    //A graph spans the whole box and draws its data through the axes itself
    if(dynamic_cast<const I3dGraph*>(entry._Widget.get()))
    {
        entry._Widget->SetSize(_size);
        entry._Widget->SetRotation(Vector3(0.0f));
        entry._Widget->SetPosition(_position);
        return;
    }

    //Size goes first, because some widgets lay out their parts from their size when they are moved
    const EnvironmentPlacement shown { getShownPlacement(entry) };
    entry._Widget->SetSize(shown._Size * _size * _zoom);
    entry._Widget->SetRotation(shown._Rotation);
    entry._Widget->SetPosition(valueToLayout(shown._Position));
}

RetroFuturaGUI::EnvironmentPlacement RetroFuturaGUI::GraphHolder::getShownPlacement(const EnvironmentEntry& entry)
{
    EnvironmentPlacement shown { entry._Placement };

    if(!entry._Widget)
        return shown;

    const Motions& motions { entry._Widget->GetMotions() };

    if(motions.IsEmpty())
        return shown;

    shown._Size = motions.Apply(MotionKind::Scale, shown._Size, false);
    shown._Rotation = motions.ApplyRotation(shown._Rotation);
    shown._Position = motions.Apply(MotionKind::Move, shown._Position, false);
    return shown;
}

RetroFuturaGUI::Vector3 RetroFuturaGUI::GraphHolder::valueToLayout(const Vector3& value) const
{
    Vector3 layoutPoint { _position };

    for(uSize axis { 0 }; 3 > axis; ++axis)
        layoutPoint[axis] += (getAxisFraction(axis, value[axis]) * 2.0f - 1.0f) * _size[axis];

    return layoutPoint;
}

f32 RetroFuturaGUI::GraphHolder::getAxisFraction(const uSize axis, const f32 value) const
{
    const Vector2 range { getShownRange(axis) };
    const f32 span { range._Y - range._X };

    if(0.0f == span)
        return 0.5f; //a range without length puts everything in the middle

    return (value - range._X) / span;
}

RetroFuturaGUI::Vector2 RetroFuturaGUI::GraphHolder::getShownRange(const uSize axis) const
{
    const Vector2& range { _ranges[axis] };
    const f32
        middle { (range._X + range._Y) * 0.5f },
        shownHalf { (range._Y - range._X) * 0.5f / _zoom };
    return Vector2(middle - shownHalf, middle + shownHalf);
}

bool RetroFuturaGUI::GraphHolder::isInsideBox(const Vector3& layoutPoint) const
{
    const Vector3 fromCenter { (layoutPoint - _position).GetAbsolute() };
    return fromCenter.IsAtMost(_size + _cutTolerance);
}

void RetroFuturaGUI::GraphHolder::placeWidgets() const
{
    for(const EnvironmentEntry& entry : _entries)
        placeWidget(entry);
}

void RetroFuturaGUI::GraphHolder::emitAxisRangesChanged()
{
    _onAxisRangesChanged.Emit();
    _onAxisRangesChangedAsync.EmitAsync();
}

RetroFuturaGUI::DiagramAxis& RetroFuturaGUI::GraphHolder::getAxis(const uSize axis)
{
    switch(axis)
    {
        case 1:
            return _yAxis;
        case 2:
            return _zAxis;
        default:
            return _xAxis;
    }
}

const RetroFuturaGUI::DiagramAxis& RetroFuturaGUI::GraphHolder::getAxis(const uSize axis) const
{
    switch(axis)
    {
        case 1:
            return _yAxis;
        case 2:
            return _zAxis;
        default:
            return _xAxis;
    }
}

RetroFuturaGUI::Matrix4 RetroFuturaGUI::GraphHolder::getViewTurn() const
{
    //Around the box's own up axis first, then tilted toward or away from the viewer, both around its center
    return Matrix4::Translation(_position)
        * Matrix4::Rotation(Vector3(_viewRotation._X, 0.0f, 0.0f))
        * Matrix4::Rotation(Vector3(0.0f, _viewRotation._Y, 0.0f))
        * Matrix4::Translation(-_position);
}

void RetroFuturaGUI::GraphHolder::followDrag(const PointerState& pointer, const bool isPressStart)
{
    if(!HasGraphInteraction(_interactionMask, GraphInteractionMask::DragRotation) || pointer._IsCaptured || !pointer._LeftButtonPressed)
    {
        _isPressedOnBox = false;
        _isTurning = false;
        return;
    }

    if(isPressStart)
    {
        _isPressedOnBox = _isEnabledFlag && pointer._HasPosition && isOverBox(pointer._WindowPosition);
        _isTurning = false;
        _pressPosition = pointer._WindowPosition;
        _lastDragPosition = pointer._WindowPosition;
        return;
    }

    if(!_isPressedOnBox)
        return;

    //A press that stays put is a click on what lies under it, not a turn
    if(!_isTurning && _dragThreshold > pointer._WindowPosition.GetDistance(_pressPosition))
        return;

    _isTurning = true;
    _hasPendingDoubleClick = false; //a turn between two presses makes no double-click
    const Vector2 moved { pointer._WindowPosition - _lastDragPosition };
    _lastDragPosition = pointer._WindowPosition;
    SetViewRotation(_viewRotation + Vector2(-moved._Y, moved._X) * _turnPerPixel); //dragged up, the front rises; across, it follows
    requestCursorIcon(PlatformBridge::CursorIcon::Hand);
}

void RetroFuturaGUI::GraphHolder::followZoom(const PointerState& pointer, const bool isPressStart)
{
    if(!_isEnabledFlag || !HasGraphInteraction(_interactionMask, GraphInteractionMask::Zoom))
        return;

    if(pointer._IsCaptured || !pointer._HasPosition || !isOverBox(pointer._WindowPosition))
    {
        _hasPendingDoubleClick = _hasPendingDoubleClick && !isPressStart; //a press beside the box starts over
        return;
    }

    if(isPressStart)
        followDoubleClick(pointer._WindowPosition);

    //Turning the wheel away from the user zooms in, as spreading the fingers does. A touchpad's parts of a notch zoom by as much of a step
    WheelParts takenParts { WheelParts::None };
    f32 factor { 1.0f };

    if(0.0f != pointer._Wheel._Y)
    {
        factor *= std::pow(_zoomPerNotch, pointer._Wheel._Y);
        takenParts = takenParts | WheelParts::Vertical;
    }

    if(1.0f != pointer._PinchScale)
    {
        factor *= pointer._PinchScale;
        takenParts = takenParts | WheelParts::Pinch;
    }

    if(WheelParts::None == takenParts)
        return;

    //Taken even at a zoom limit, so nothing around the box scrolls instead
    Window::TakeWheel(_parentWindow, takenParts);
    SetZoom(_zoom * factor, true);
}

void RetroFuturaGUI::GraphHolder::followDoubleClick(const Vector2& windowPosition)
{
    const std::chrono::steady_clock::time_point now { std::chrono::steady_clock::now() };
    const bool isDoubleClick
    {
        _hasPendingDoubleClick
        && now - _lastClickTime <= PlatformBridge::Input::GetDoubleClickTime()
        && _dragThreshold >= windowPosition.GetDistance(_lastClickPosition)
    };
    _hasPendingDoubleClick = !isDoubleClick; //a third press starts over instead of making a second double-click
    _lastClickTime = now;
    _lastClickPosition = windowPosition;

    if(!isDoubleClick)
        return;

    SetZoom(1.0f, true);
}

bool RetroFuturaGUI::GraphHolder::isOverBox(const Vector2& windowPoint) const
{
    //Each face is a convex quad on the screen; the point lies over the box when it lies inside one of them
    for(uSize axis { 0 }; 3 > axis; ++axis)
    {
        const uSize
            first { (axis + 1) % 3 },
            second { (axis + 2) % 3 };

        for(const f32 side : { -1.0f, 1.0f })
        {
            std::array<Vector2, 4> corners {};
            bool isOnScreen { true };
            const std::array<Vector2, 4> signs { Vector2(-1.0f, -1.0f), Vector2(1.0f, -1.0f), Vector2(1.0f, 1.0f), Vector2(-1.0f, 1.0f) };

            for(uSize corner { 0 }; 4 > corner; ++corner)
            {
                Vector3 point { _position };
                point[axis] += side * _size[axis];
                point[first] += signs[corner]._X * _size[first];
                point[second] += signs[corner]._Y * _size[second];
                const std::optional<Vector2> onWindow { toWindow(toDrawn(point)) };
                isOnScreen = isOnScreen && onWindow.has_value();
                corners[corner] = onWindow.value_or(Vector2(0.0f));
            }

            if(!isOnScreen)
                continue;

            //Inside a convex quad, the point lies on the same side of every edge
            f32
                lowest { 0.0f },
                highest { 0.0f };

            for(uSize corner { 0 }; 4 > corner; ++corner)
            {
                const Vector2
                    edge { corners[(corner + 1) % 4] - corners[corner] },
                    toPoint { windowPoint - corners[corner] };
                const f32 turn { edge._X * toPoint._Y - edge._Y * toPoint._X };
                lowest = (std::min)(lowest, turn);
                highest = (std::max)(highest, turn);
            }

            if(0.0f <= lowest || 0.0f >= highest)
                return true;
        }
    }

    return false;
}

RetroFuturaGUI::Vector3 RetroFuturaGUI::GraphHolder::toDrawn(const Vector3& layoutPoint)
{
    return (Shader::GetDrawFrame() * Vector4(layoutPoint, 1.0f)).GetXYZ();
}

std::optional<RetroFuturaGUI::Vector2> RetroFuturaGUI::GraphHolder::toWindow(const Vector3& drawnPoint) const
{
    const Vector4 clip { _projection.GetProjectionMatrix() * Vector4(drawnPoint, 1.0f) };

    if(0.0001f >= clip._W)
        return std::nullopt;

    const Vector2 resolution { Vector2::Maximum(_projection.GetResolution(), Vector2(1.0f)) };
    return (clip.GetXY() / clip._W * 0.5f + 0.5f) * resolution;
}

bool RetroFuturaGUI::GraphHolder::isBackFace(const uSize axis, const f32 side) const
{
    Vector3
        normal { 0.0f },
        center { _position };
    normal[axis] = side;
    center[axis] += side * _size[axis];

    //Under perspective toward the eye, else straight out of the screen
    const Matrix4& frame { Shader::GetDrawFrame() };
    const Vector3
        drawnCenter { (frame * Vector4(center, 1.0f)).GetXYZ() },
        drawnNormal { frame.GetMatrix3() * normal };
    const std::optional<Vector3> eye { _projection.GetEyePosition() };
    const Vector3 toEye { eye ? *eye - drawnCenter : Vector3(0.0f, 0.0f, 1.0f) };

    return 0.0f > drawnNormal.DotProduct(toEye);
}

void RetroFuturaGUI::GraphHolder::drawBoxFaces()
{
    if(!_areBoxFacesShown)
        return;

    for(uSize axis { 0 }; 3 > axis; ++axis)
    {
        for(const f32 side : { -1.0f, 1.0f })
        {
            if(isBackFace(axis, side))
                drawBoxFace(axis, side);
        }
    }
}

void RetroFuturaGUI::GraphHolder::drawBoxFace(const uSize axis, const f32 side)
{
    //A plane lies across x and y; turned so it lies across the face: an X face across z and y, a Y face across x and z
    static constexpr std::array<Vector3, 3> faceRotations { Vector3(0.0f, -90.0f, 0.0f), Vector3(90.0f, 0.0f, 0.0f), Vector3(0.0f) };
    const std::array<Vector2, 3> faceSizes { Vector2(_size._Z, _size._Y), Vector2(_size._X, _size._Z), _size.GetXY() };

    Vector3 center { _position };
    center[axis] += side * _size[axis];
    _boxFaces.SetSize(faceSizes[axis] * 2.0f);
    _boxFaces.SetRotation(faceRotations[axis]);
    _boxFaces.SetPosition(center);
    _boxFaces.Draw();
}

void RetroFuturaGUI::GraphHolder::layOutAxes()
{
    for(uSize axis { 0 }; 3 > axis; ++axis)
    {
        AxisLayout& layout { _axisLayouts[axis] };
        layout._Numbers.clear();

        if(!getAxis(axis).IsShown())
            continue;

        pickAxisEdge(axis, layout);
        pickAxisNumbers(axis, layout);
    }
}

void RetroFuturaGUI::GraphHolder::pickAxisEdge(const uSize axis, AxisLayout& layout) const
{
    const uSize
        first { (axis + 1) % 3 },
        second { (axis + 2) % 3 };
    const std::optional<Vector2> centerOnWindow { toWindow(toDrawn(_position)) };
    f32 bestScore { std::numeric_limits<f32>::max() };
    f32 bestDepth { std::numeric_limits<f32>::lowest() };

    //The four edges along the axis
    for(const Vector2 signs : { Vector2(-1.0f, -1.0f), Vector2(1.0f, -1.0f), Vector2(1.0f, 1.0f), Vector2(-1.0f, 1.0f) })
    {
        Vector3 middle { _position };
        middle[first] += signs._X * _size[first];
        middle[second] += signs._Y * _size[second];
        Vector3
            start { middle },
            end { middle };
        start[axis] -= _size[axis];
        end[axis] += _size[axis];

        const Vector3 drawnMiddle { toDrawn(middle) };
        const std::optional<Vector2>
            startOnWindow { toWindow(toDrawn(start)) },
            endOnWindow { toWindow(toDrawn(end)) },
            middleOnWindow { toWindow(drawnMiddle) };

        if(!startOnWindow || !endOnWindow || !middleOnWindow)
            continue;

        // An axis running up the screen goes on the leftmost edge, any other on the lowest; of two alike, the nearer one
        const Vector2 along { *endOnWindow - *startOnWindow };
        const bool runsUp { std::abs(along._Y) > std::abs(along._X) };
        const f32 score { runsUp ? middleOnWindow->_X : middleOnWindow->_Y };
        const bool isAlike { 1.0f > std::abs(score - bestScore) };

        if(isAlike ? drawnMiddle._Z <= bestDepth : score > bestScore)
            continue;

        bestScore = score;
        bestDepth = drawnMiddle._Z;
        layout._Start = start;
        layout._End = end;

        // Across the axis on the screen, away from the box's center
        const f32 alongLength { along.GetLength() };
        Vector2 outward { runsUp ? Vector2(-1.0f, 0.0f) : Vector2(0.0f, -1.0f) };

        if(0.0f < alongLength)
            outward = Vector2(-along._Y, along._X) / alongLength;

        if(centerOnWindow && 0.0f > outward.DotProduct(*middleOnWindow - *centerOnWindow))
            outward = -outward;

        layout._Outward = outward;
    }
}

void RetroFuturaGUI::GraphHolder::pickAxisNumbers(const uSize axis, AxisLayout& layout)
{
    DiagramAxis& diagramAxis { getAxis(axis) };
    const f64
        min { static_cast<f64>(getShownRange(axis)._X) },
        max { static_cast<f64>(getShownRange(axis)._Y) },
        low { (std::min)(min, max) },
        high { (std::max)(min, max) };

    if(!std::isfinite(low) || !std::isfinite(high))
        return;

    const std::optional<Vector2>
        startOnWindow { toWindow(toDrawn(layout._Start)) },
        endOnWindow { toWindow(toDrawn(layout._End)) };

    if(!startOnWindow || !endOnWindow)
        return;

    // A number needs its width where the axis runs across the screen, its height where it runs up it
    const Vector2 along { *endOnWindow - *startOnWindow };
    const f32 length { along.GetLength() };

    if(1.0f > length)
        return; //seen end on, the axis has no room for numbers

    const Vector2 direction { (along / length).GetAbsolute() };
    const f32
        glyphSize { diagramAxis._rangeNumbers.GetElement().GetGlyphSize() },
        widest { (std::max)(diagramAxis.measureNumber(std::format("{:.2f}", low)), diagramAxis.measureNumber(std::format("{:.2f}", high))) },
        needed { direction._X * widest + direction._Y * glyphSize + _axisTextGap * 2.0f };
    const f64 step { chooseStep(low, high, length, needed, diagramAxis._rangeStep) };

    if(0.0 >= step)
        return;

    const u32 decimals { decimalsOf(step) };
    const f64 first { std::ceil(low / step - _stepTolerance) * step };

    for(uSize index { 0 }; index < _maxRangeNumbers; ++index)
    {
        const f64 value { first + step * static_cast<f64>(index) };

        if(value > high + step * _stepTolerance)
            break;

        const f64 shown { std::abs(value) < 0.5 * std::pow(10.0, -static_cast<f64>(decimals)) ? 0.0 : value }; //no "-0.0"
        layout._Numbers.push_back(AxisNumber { ._Fraction = getAxisFraction(axis, static_cast<f32>(value)), ._Text = std::format("{:.{}f}", shown, decimals) });
    }
}

void RetroFuturaGUI::GraphHolder::drawRangeLines()
{
    for(uSize axis { 0 }; 3 > axis; ++axis)
    {
        const DiagramAxis& diagramAxis { getAxis(axis) };

        if(!diagramAxis.IsShown() || !diagramAxis._areRangeLinesShown || 0.0f >= diagramAxis._rangeLineWidth)
            continue;

        _boxLine.SetColor(firstColorOf(diagramAxis._rangeLines));
        _boxLine.SetThickness(diagramAxis._rangeLineWidth);
        _boxLine.SetGlow(0.0f, Vector4(0.0f));

        //On each back face along the axis, a line across it at every number
        for(uSize faceAxis { 0 }; 3 > faceAxis; ++faceAxis)
        {
            if(faceAxis == axis)
                continue;

            const uSize acrossAxis { 3 - axis - faceAxis };

            for(const f32 side : { -1.0f, 1.0f })
            {
                if(!isBackFace(faceAxis, side))
                    continue;

                for(const AxisNumber& number : _axisLayouts[axis]._Numbers)
                {
                    Vector3 start { _position };
                    start[axis] += (number._Fraction * 2.0f - 1.0f) * _size[axis];
                    start[faceAxis] += side * (_size[faceAxis] - _rangeLineInset);
                    Vector3 end { start };
                    start[acrossAxis] -= _size[acrossAxis];
                    end[acrossAxis] += _size[acrossAxis];

                    const std::array<Vector3, 2> points { start, end };
                    _boxLine.SetPoints(points);
                    _boxLine.Draw();
                }
            }
        }
    }
}

void RetroFuturaGUI::GraphHolder::drawAxisLines()
{
    for(uSize axis { 0 }; 3 > axis; ++axis)
    {
        const DiagramAxis& diagramAxis { getAxis(axis) };

        if(!diagramAxis.IsShown() || 0.0f >= diagramAxis._axisLineWidth)
            continue;

        const std::array<Vector3, 2> points { _axisLayouts[axis]._Start, _axisLayouts[axis]._End };
        _boxLine.SetColor(firstColorOf(diagramAxis._axisLine));
        _boxLine.SetThickness(diagramAxis._axisLineWidth);
        _boxLine.SetGlow(0.0f, Vector4(0.0f));
        _boxLine.SetPoints(points);
        _boxLine.Draw();
    }
}

void RetroFuturaGUI::GraphHolder::drawAxisTexts()
{
    _drawnTextBoxes.clear();

    for(uSize axis { 0 }; 3 > axis; ++axis)
    {
        DiagramAxis& diagramAxis { getAxis(axis) };

        if(!diagramAxis.IsShown())
            continue;

        const AxisLayout& layout { _axisLayouts[axis] };
        const Vector2 outward { layout._Outward };
        const Vector3 drawnOutward { outward, 0.0f };
        const f32
            numberGlyphHalf { diagramAxis._rangeNumbers.GetElement().GetGlyphSize() * 0.5f },
            edgeGap { diagramAxis._axisLineWidth * 0.5f + _axisTextGap };
        f32 farthestReach { 0.0f };

        //Each number beside its place on the edge, as far out as half its upright box reaches across the edge
        for(const AxisNumber& number : layout._Numbers)
        {
            const f32
                width { diagramAxis.measureNumber(number._Text) },
                reach { std::abs(outward._X) * width * 0.5f + std::abs(outward._Y) * numberGlyphHalf };
            const Vector3
                drawnPlace { toDrawn(Vector3::Interpolate(layout._Start, layout._End, number._Fraction)) },
                drawnCenter { drawnPlace + drawnOutward * (edgeGap + reach) };
            farthestReach = (std::max)(farthestReach, reach * 2.0f);

            //Where two axes meet at a corner of the box, their end numbers would lie on each other: the later one is left out
            if(!takeTextBox(drawnCenter, Vector2(width * 0.5f, numberGlyphHalf)))
                continue;

            drawUprightText(diagramAxis._rangeNumbers, number._Text, drawnCenter);
        }

        //The title beyond the numbers, at the middle of the edge
        const std::string title { diagramAxis._title.GetString() };

        if(title.empty())
            continue;

        const f32 titleReach { std::abs(outward._X) * diagramAxis._title.GetWidth() * 0.5f + std::abs(outward._Y) * diagramAxis._title.GetElement().GetGlyphSize() * 0.5f };
        const Vector3 drawnMiddle { toDrawn((layout._Start + layout._End) * 0.5f) };
        drawUprightText(diagramAxis._title, title, drawnMiddle + drawnOutward * (edgeGap + farthestReach + _axisTextGap + titleReach));
    }
}

void RetroFuturaGUI::GraphHolder::drawUprightText(WidgetText& text, const std::string& string, const Vector3& drawnCenter)
{
    if(string != text.GetString())
        text.SetString(string, false);

    Text& element { text.GetElement() };
    const f32 glyphSize { element.GetGlyphSize() };
    text.SetSize(Vector2(text.GetWidth() + 2.0f, glyphSize * 2.0f)); //a clip box that just holds it
    element.SetRotation(Vector3(0.0f));

    //Placed where the frame puts the point, then drawn without it, so it faces the screen
    const Shader::FrameScope upright { Matrix4(), Shader::FrameComposition::Instead };
    text.SetPosition(drawnCenter + Vector3(0.0f, glyphSize * _textCenterOffset, 0.0f));
    text.Draw();
}

bool RetroFuturaGUI::GraphHolder::takeTextBox(const Vector3& drawnCenter, const Vector2& halfSize)
{
    const Vector4 box { drawnCenter.GetXY() - halfSize, drawnCenter.GetXY() + halfSize };

    for(const Vector4& taken : _drawnTextBoxes)
    {
        if(box._X < taken._Z && taken._X < box._Z && box._Y < taken._W && taken._Y < box._W)
            return false;
    }

    _drawnTextBoxes.push_back(box);
    return true;
}

f64 RetroFuturaGUI::GraphHolder::chooseStep(const f64 low, const f64 high, const f32 length, const f32 needed, const f64 ownStep)
{
    const f64 range { high - low };

    if(!(0.0 < range))
        return 0.0;

    if(0.0 < ownStep && range / ownStep <= static_cast<f64>(_maxRangeNumbers))
        return ownStep;

    //From a thousandth of the range up, the first step whose numbers keep apart on the screen
    const f64 pixelsPerUnit { static_cast<f64>(length) / range };
    f64 power { std::pow(10.0, std::floor(std::log10(range)) - 3.0) };

    for(uSize decade { 0 }; 8 > decade; ++decade, power *= 10.0)
    {
        for(const f64 multiple : { 1.0, 2.0, 5.0 })
        {
            const f64 step { multiple * power };

            if(range / step > static_cast<f64>(_maxRangeNumbers))
                continue;

            if(step * pixelsPerUnit >= static_cast<f64>(needed))
                return step;
        }
    }

    return range; //only the ends
}

u32 RetroFuturaGUI::GraphHolder::decimalsOf(const f64 step)
{
    for(u32 decimals { 0 }; 9 > decimals; ++decimals)
    {
        const f64 scaled { step * std::pow(10.0, static_cast<f64>(decimals)) };

        if(std::abs(scaled - std::round(scaled)) < 1e-6 * (std::max)(1.0, scaled))
            return decimals;
    }

    return 9;
}

RetroFuturaGUI::Vector4 RetroFuturaGUI::GraphHolder::firstColorOf(const IWidgetDecoration& part)
{
    const std::vector<Vector4>& colors { part.GetShownColors(ColorState::Enabled) };

    if(colors.empty())
        return Vector4(0.0f);

    return colors.front();
}

uSize RetroFuturaGUI::GraphHolder::indexOf(const GraphAxis axis)
{
    return (std::min)(static_cast<uSize>(axis), uSize { 2 });
}
