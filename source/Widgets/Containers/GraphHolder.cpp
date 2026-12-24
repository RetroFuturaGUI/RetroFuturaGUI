#include "GraphHolder.hpp"
#include "PlatformBridge.hpp"
#include "Surface.hpp"
#include "Shader.hpp"
#include "Window.hpp"
#include <algorithm>
#include <cmath>
#include <format>
#include <limits>

RetroFuturaGUI::GraphHolder::GraphHolder(std::string_view name, Projection* projection, IHierarchyNode* parentWidget, const WidgetTypeID parentWidgetTypeID, Surface* parentWindow)
    : IWidget(name, projection, parentWidget, parentWidgetTypeID, parentWindow)
{
    _widgetTypeID = WidgetTypeID::GraphHolder;
    _boxFaces.SetBuiltInColors(styleKey(), std::array { glm::vec4(1.0f, 1.0f, 1.0f, 0.04f) }, ColorState::Enabled);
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
    _ranges[indexOf(axis)] = glm::vec2(min, max);
    placeWidgets(); //what isn't a graph sits at a value of the data, which now lies elsewhere in the box

    if(emitSignal)
        emitAxisRangesChanged();
}

f32 RetroFuturaGUI::GraphHolder::GetAxisMin(const GraphAxis axis) const
{
    return _ranges[indexOf(axis)].x;
}

f32 RetroFuturaGUI::GraphHolder::GetAxisMax(const GraphAxis axis) const
{
    return _ranges[indexOf(axis)].y;
}

f32 RetroFuturaGUI::GraphHolder::GetShownAxisMin(const GraphAxis axis) const
{
    return getShownRange(static_cast<glm::length_t>(indexOf(axis))).x;
}

f32 RetroFuturaGUI::GraphHolder::GetShownAxisMax(const GraphAxis axis) const
{
    return getShownRange(static_cast<glm::length_t>(indexOf(axis))).y;
}

void RetroFuturaGUI::GraphHolder::SetZoom(const f32 zoom, const bool emitSignal)
{
    const f32 limited { std::clamp(zoom, _zoomLimits.x, _zoomLimits.y) };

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
    _zoomLimits = glm::vec2(least, (std::max)(least, maximum));
    SetZoom(_zoom, false);
}

f32 RetroFuturaGUI::GraphHolder::GetMinimumZoom() const
{
    return _zoomLimits.x;
}

f32 RetroFuturaGUI::GraphHolder::GetMaximumZoom() const
{
    return _zoomLimits.y;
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

void RetroFuturaGUI::GraphHolder::SetViewRotation(const glm::vec2& degrees)
{
    //Tilted no further than looking straight down or up, and turned around within one round
    _viewRotation = glm::vec2(std::clamp(degrees.x, -90.0f, 90.0f), std::remainder(degrees.y, 360.0f));
}

glm::vec2 RetroFuturaGUI::GraphHolder::GetViewRotation() const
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
        const Shader::VolumeClipScope cut { _position, _size + glm::vec3(_cutTolerance) };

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

    for(uSize index = 0; index < _entries.size(); ++index)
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

    for(uSize index = 0; index < _entries.size(); ++index)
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
        entry._Widget->SetRotation(glm::vec3(0.0f));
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

glm::vec3 RetroFuturaGUI::GraphHolder::valueToLayout(const glm::vec3& value) const
{
    glm::vec3 layoutPoint { _position };

    for(glm::length_t axis { 0 }; 3 > axis; ++axis)
        layoutPoint[axis] += (getAxisFraction(axis, value[axis]) * 2.0f - 1.0f) * _size[axis];

    return layoutPoint;
}

f32 RetroFuturaGUI::GraphHolder::getAxisFraction(const glm::length_t axis, const f32 value) const
{
    const glm::vec2 range { getShownRange(axis) };
    const f32 span { range.y - range.x };

    if(0.0f == span)
        return 0.5f; //a range without length puts everything in the middle

    return (value - range.x) / span;
}

glm::vec2 RetroFuturaGUI::GraphHolder::getShownRange(const glm::length_t axis) const
{
    const glm::vec2& range { _ranges[axis] };
    const f32
        middle { (range.x + range.y) * 0.5f },
        shownHalf { (range.y - range.x) * 0.5f / _zoom };
    return glm::vec2(middle - shownHalf, middle + shownHalf);
}

bool RetroFuturaGUI::GraphHolder::isInsideBox(const glm::vec3& layoutPoint) const
{
    const glm::vec3 fromCenter { glm::abs(layoutPoint - glm::vec3(_position)) };
    return glm::all(glm::lessThanEqual(fromCenter, glm::vec3(_size) + _cutTolerance));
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

RetroFuturaGUI::DiagramAxis& RetroFuturaGUI::GraphHolder::getAxis(const glm::length_t axis)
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

const RetroFuturaGUI::DiagramAxis& RetroFuturaGUI::GraphHolder::getAxis(const glm::length_t axis) const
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

glm::mat4 RetroFuturaGUI::GraphHolder::getViewTurn() const
{
    //Around the box's own up axis first, then tilted toward or away from the viewer, both around its center
    const glm::vec2 radians { glm::radians(_viewRotation) };
    return glm::translate(glm::mat4(1.0f), glm::vec3(_position))
        * glm::rotate(glm::mat4(1.0f), radians.x, glm::vec3(1.0f, 0.0f, 0.0f))
        * glm::rotate(glm::mat4(1.0f), radians.y, glm::vec3(0.0f, 1.0f, 0.0f))
        * glm::translate(glm::mat4(1.0f), glm::vec3(-_position));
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
    if(!_isTurning && _dragThreshold > glm::distance(pointer._WindowPosition, _pressPosition))
        return;

    _isTurning = true;
    _hasPendingDoubleClick = false; //a turn between two presses makes no double-click
    const glm::vec2 moved { pointer._WindowPosition - _lastDragPosition };
    _lastDragPosition = pointer._WindowPosition;
    SetViewRotation(_viewRotation + glm::vec2(-moved.y, moved.x) * _turnPerPixel); //dragged up, the front rises; across, it follows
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

    if(0.0f != pointer._Wheel.y)
    {
        factor *= std::pow(_zoomPerNotch, pointer._Wheel.y);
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

void RetroFuturaGUI::GraphHolder::followDoubleClick(const glm::vec2& windowPosition)
{
    const std::chrono::steady_clock::time_point now { std::chrono::steady_clock::now() };
    const bool isDoubleClick
    {
        _hasPendingDoubleClick
        && now - _lastClickTime <= PlatformBridge::Input::GetDoubleClickTime()
        && _dragThreshold >= glm::distance(windowPosition, _lastClickPosition)
    };
    _hasPendingDoubleClick = !isDoubleClick; //a third press starts over instead of making a second double-click
    _lastClickTime = now;
    _lastClickPosition = windowPosition;

    if(!isDoubleClick)
        return;

    SetZoom(1.0f, true);
}

bool RetroFuturaGUI::GraphHolder::isOverBox(const glm::vec2& windowPoint) const
{
    //Each face is a convex quad on the screen; the point lies over the box when it lies inside one of them
    for(glm::length_t axis { 0 }; 3 > axis; ++axis)
    {
        const glm::length_t
            first { (axis + 1) % 3 },
            second { (axis + 2) % 3 };

        for(const f32 side : { -1.0f, 1.0f })
        {
            std::array<glm::vec2, 4> corners {};
            bool isOnScreen { true };
            const std::array<glm::vec2, 4> signs { glm::vec2(-1.0f, -1.0f), glm::vec2(1.0f, -1.0f), glm::vec2(1.0f, 1.0f), glm::vec2(-1.0f, 1.0f) };

            for(uSize corner { 0 }; 4 > corner; ++corner)
            {
                glm::vec3 point { _position };
                point[axis] += side * _size[axis];
                point[first] += signs[corner].x * _size[first];
                point[second] += signs[corner].y * _size[second];
                const std::optional<glm::vec2> onWindow { toWindow(toDrawn(point)) };
                isOnScreen = isOnScreen && onWindow.has_value();
                corners[corner] = onWindow.value_or(glm::vec2(0.0f));
            }

            if(!isOnScreen)
                continue;

            //Inside a convex quad, the point lies on the same side of every edge
            f32
                lowest { 0.0f },
                highest { 0.0f };

            for(uSize corner { 0 }; 4 > corner; ++corner)
            {
                const glm::vec2
                    edge { corners[(corner + 1) % 4] - corners[corner] },
                    toPoint { windowPoint - corners[corner] };
                const f32 turn { edge.x * toPoint.y - edge.y * toPoint.x };
                lowest = (std::min)(lowest, turn);
                highest = (std::max)(highest, turn);
            }

            if(0.0f <= lowest || 0.0f >= highest)
                return true;
        }
    }

    return false;
}

glm::vec3 RetroFuturaGUI::GraphHolder::toDrawn(const glm::vec3& layoutPoint)
{
    return glm::vec3(Shader::GetDrawFrame() * glm::vec4(layoutPoint, 1.0f));
}

std::optional<glm::vec2> RetroFuturaGUI::GraphHolder::toWindow(const glm::vec3& drawnPoint) const
{
    const glm::vec4 clip { _projection.GetProjectionMatrix() * glm::vec4(drawnPoint, 1.0f) };

    if(0.0001f >= clip.w)
        return std::nullopt;

    const glm::vec2 resolution { glm::max(_projection.GetResolution(), glm::vec2(1.0f)) };
    return (glm::vec2(clip) / clip.w * 0.5f + 0.5f) * resolution;
}

bool RetroFuturaGUI::GraphHolder::isBackFace(const glm::length_t axis, const f32 side) const
{
    glm::vec3
        normal { 0.0f },
        center { _position };
    normal[axis] = side;
    center[axis] += side * _size[axis];

    //Under perspective toward the eye, else straight out of the screen
    const glm::mat4& frame { Shader::GetDrawFrame() };
    const glm::vec3
        drawnCenter { frame * glm::vec4(center, 1.0f) },
        drawnNormal { glm::mat3(frame) * normal };
    const std::optional<glm::vec3> eye { _projection.GetEyePosition() };
    const glm::vec3 toEye { eye ? *eye - drawnCenter : glm::vec3(0.0f, 0.0f, 1.0f) };

    return 0.0f > glm::dot(drawnNormal, toEye);
}

void RetroFuturaGUI::GraphHolder::drawBoxFaces()
{
    if(!_areBoxFacesShown)
        return;

    for(glm::length_t axis { 0 }; 3 > axis; ++axis)
    {
        for(const f32 side : { -1.0f, 1.0f })
        {
            if(isBackFace(axis, side))
                drawBoxFace(axis, side);
        }
    }
}

void RetroFuturaGUI::GraphHolder::drawBoxFace(const glm::length_t axis, const f32 side)
{
    //A plane lies across x and y; turned so it lies across the face: an X face across z and y, a Y face across x and z
    static constexpr std::array<glm::vec3, 3> faceRotations { glm::vec3(0.0f, -90.0f, 0.0f), glm::vec3(90.0f, 0.0f, 0.0f), glm::vec3(0.0f) };
    const std::array<glm::vec2, 3> faceSizes { glm::vec2(_size._Z, _size._Y), glm::vec2(_size._X, _size._Z), glm::vec2(_size._X, _size._Y) };

    glm::vec3 center { _position };
    center[axis] += side * _size[axis];
    _boxFaces.SetSize(faceSizes[axis] * 2.0f);
    _boxFaces.SetRotation(faceRotations[axis]);
    _boxFaces.SetPosition(center);
    _boxFaces.Draw();
}

void RetroFuturaGUI::GraphHolder::layOutAxes()
{
    for(glm::length_t axis { 0 }; 3 > axis; ++axis)
    {
        AxisLayout& layout { _axisLayouts[axis] };
        layout._Numbers.clear();

        if(!getAxis(axis).IsShown())
            continue;

        pickAxisEdge(axis, layout);
        pickAxisNumbers(axis, layout);
    }
}

void RetroFuturaGUI::GraphHolder::pickAxisEdge(const glm::length_t axis, AxisLayout& layout) const
{
    const glm::length_t
        first { (axis + 1) % 3 },
        second { (axis + 2) % 3 };
    const std::optional<glm::vec2> centerOnWindow { toWindow(toDrawn(_position)) };
    f32 bestScore { std::numeric_limits<f32>::max() };
    f32 bestDepth { std::numeric_limits<f32>::lowest() };

    //The four edges along the axis
    for(const glm::vec2 signs : { glm::vec2(-1.0f, -1.0f), glm::vec2(1.0f, -1.0f), glm::vec2(1.0f, 1.0f), glm::vec2(-1.0f, 1.0f) })
    {
        glm::vec3 middle { _position };
        middle[first] += signs.x * _size[first];
        middle[second] += signs.y * _size[second];
        glm::vec3
            start { middle },
            end { middle };
        start[axis] -= _size[axis];
        end[axis] += _size[axis];

        const glm::vec3 drawnMiddle { toDrawn(middle) };
        const std::optional<glm::vec2>
            startOnWindow { toWindow(toDrawn(start)) },
            endOnWindow { toWindow(toDrawn(end)) },
            middleOnWindow { toWindow(drawnMiddle) };

        if(!startOnWindow || !endOnWindow || !middleOnWindow)
            continue;

        // An axis running up the screen goes on the leftmost edge, any other on the lowest; of two alike, the nearer one
        const glm::vec2 along { *endOnWindow - *startOnWindow };
        const bool runsUp { std::abs(along.y) > std::abs(along.x) };
        const f32 score { runsUp ? middleOnWindow->x : middleOnWindow->y };
        const bool isAlike { 1.0f > std::abs(score - bestScore) };

        if(isAlike ? drawnMiddle.z <= bestDepth : score > bestScore)
            continue;

        bestScore = score;
        bestDepth = drawnMiddle.z;
        layout._Start = start;
        layout._End = end;

        // Across the axis on the screen, away from the box's center
        const f32 alongLength { glm::length(along) };
        glm::vec2 outward { runsUp ? glm::vec2(-1.0f, 0.0f) : glm::vec2(0.0f, -1.0f) };

        if(0.0f < alongLength)
            outward = glm::vec2(-along.y, along.x) / alongLength;

        if(centerOnWindow && 0.0f > glm::dot(outward, *middleOnWindow - *centerOnWindow))
            outward = -outward;

        layout._Outward = outward;
    }
}

void RetroFuturaGUI::GraphHolder::pickAxisNumbers(const glm::length_t axis, AxisLayout& layout)
{
    DiagramAxis& diagramAxis { getAxis(axis) };
    const f64
        min { static_cast<f64>(getShownRange(axis).x) },
        max { static_cast<f64>(getShownRange(axis).y) },
        low { (std::min)(min, max) },
        high { (std::max)(min, max) };

    if(!std::isfinite(low) || !std::isfinite(high))
        return;

    const std::optional<glm::vec2>
        startOnWindow { toWindow(toDrawn(layout._Start)) },
        endOnWindow { toWindow(toDrawn(layout._End)) };

    if(!startOnWindow || !endOnWindow)
        return;

    // A number needs its width where the axis runs across the screen, its height where it runs up it
    const glm::vec2 along { *endOnWindow - *startOnWindow };
    const f32 length { glm::length(along) };

    if(1.0f > length)
        return; //seen end on, the axis has no room for numbers

    const glm::vec2 direction { glm::abs(along / length) };
    const f32
        glyphSize { diagramAxis._rangeNumbers.GetElement().GetGlyphSize() },
        widest { (std::max)(diagramAxis.measureNumber(std::format("{:.2f}", low)), diagramAxis.measureNumber(std::format("{:.2f}", high))) },
        needed { direction.x * widest + direction.y * glyphSize + _axisTextGap * 2.0f };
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
    for(glm::length_t axis { 0 }; 3 > axis; ++axis)
    {
        const DiagramAxis& diagramAxis { getAxis(axis) };

        if(!diagramAxis.IsShown() || !diagramAxis._areRangeLinesShown || 0.0f >= diagramAxis._rangeLineWidth)
            continue;

        _boxLine.SetColor(firstColorOf(diagramAxis._rangeLines));
        _boxLine.SetThickness(diagramAxis._rangeLineWidth);
        _boxLine.SetGlow(0.0f, glm::vec4(0.0f));

        //On each back face along the axis, a line across it at every number
        for(glm::length_t faceAxis { 0 }; 3 > faceAxis; ++faceAxis)
        {
            if(faceAxis == axis)
                continue;

            const glm::length_t acrossAxis { 3 - axis - faceAxis };

            for(const f32 side : { -1.0f, 1.0f })
            {
                if(!isBackFace(faceAxis, side))
                    continue;

                for(const AxisNumber& number : _axisLayouts[axis]._Numbers)
                {
                    glm::vec3 start { _position };
                    start[axis] += (number._Fraction * 2.0f - 1.0f) * _size[axis];
                    start[faceAxis] += side * (_size[faceAxis] - _rangeLineInset);
                    glm::vec3 end { start };
                    start[acrossAxis] -= _size[acrossAxis];
                    end[acrossAxis] += _size[acrossAxis];

                    const std::array<glm::vec3, 2> points { start, end };
                    _boxLine.SetPoints(points);
                    _boxLine.Draw();
                }
            }
        }
    }
}

void RetroFuturaGUI::GraphHolder::drawAxisLines()
{
    for(glm::length_t axis { 0 }; 3 > axis; ++axis)
    {
        const DiagramAxis& diagramAxis { getAxis(axis) };

        if(!diagramAxis.IsShown() || 0.0f >= diagramAxis._axisLineWidth)
            continue;

        const std::array<glm::vec3, 2> points { _axisLayouts[axis]._Start, _axisLayouts[axis]._End };
        _boxLine.SetColor(firstColorOf(diagramAxis._axisLine));
        _boxLine.SetThickness(diagramAxis._axisLineWidth);
        _boxLine.SetGlow(0.0f, glm::vec4(0.0f));
        _boxLine.SetPoints(points);
        _boxLine.Draw();
    }
}

void RetroFuturaGUI::GraphHolder::drawAxisTexts()
{
    _drawnTextBoxes.clear();

    for(glm::length_t axis { 0 }; 3 > axis; ++axis)
    {
        DiagramAxis& diagramAxis { getAxis(axis) };

        if(!diagramAxis.IsShown())
            continue;

        const AxisLayout& layout { _axisLayouts[axis] };
        const glm::vec2 outward { layout._Outward };
        const glm::vec3 drawnOutward { outward, 0.0f };
        const f32
            numberGlyphHalf { diagramAxis._rangeNumbers.GetElement().GetGlyphSize() * 0.5f },
            edgeGap { diagramAxis._axisLineWidth * 0.5f + _axisTextGap };
        f32 farthestReach { 0.0f };

        //Each number beside its place on the edge, as far out as half its upright box reaches across the edge
        for(const AxisNumber& number : layout._Numbers)
        {
            const f32
                width { diagramAxis.measureNumber(number._Text) },
                reach { std::abs(outward.x) * width * 0.5f + std::abs(outward.y) * numberGlyphHalf };
            const glm::vec3
                drawnPlace { toDrawn(glm::mix(layout._Start, layout._End, number._Fraction)) },
                drawnCenter { drawnPlace + drawnOutward * (edgeGap + reach) };
            farthestReach = (std::max)(farthestReach, reach * 2.0f);

            //Where two axes meet at a corner of the box, their end numbers would lie on each other: the later one is left out
            if(!takeTextBox(drawnCenter, glm::vec2(width * 0.5f, numberGlyphHalf)))
                continue;

            drawUprightText(diagramAxis._rangeNumbers, number._Text, drawnCenter);
        }

        //The title beyond the numbers, at the middle of the edge
        const std::string title { diagramAxis._title.GetString() };

        if(title.empty())
            continue;

        const f32 titleReach { std::abs(outward.x) * diagramAxis._title.GetWidth() * 0.5f + std::abs(outward.y) * diagramAxis._title.GetElement().GetGlyphSize() * 0.5f };
        const glm::vec3 drawnMiddle { toDrawn((layout._Start + layout._End) * 0.5f) };
        drawUprightText(diagramAxis._title, title, drawnMiddle + drawnOutward * (edgeGap + farthestReach + _axisTextGap + titleReach));
    }
}

void RetroFuturaGUI::GraphHolder::drawUprightText(WidgetText& text, const std::string& string, const glm::vec3& drawnCenter)
{
    if(string != text.GetString())
        text.SetString(string, false);

    Text& element { text.GetElement() };
    const f32 glyphSize { element.GetGlyphSize() };
    text.SetSize(glm::vec2(text.GetWidth() + 2.0f, glyphSize * 2.0f)); //a clip box that just holds it
    element.SetRotation(glm::vec3(0.0f));

    //Placed where the frame puts the point, then drawn without it, so it faces the screen
    const Shader::FrameScope upright { glm::mat4(1.0f), Shader::FrameComposition::Instead };
    text.SetPosition(drawnCenter + glm::vec3(0.0f, glyphSize * _textCenterOffset, 0.0f));
    text.Draw();
}

bool RetroFuturaGUI::GraphHolder::takeTextBox(const glm::vec3& drawnCenter, const glm::vec2& halfSize)
{
    const glm::vec4 box { glm::vec2(drawnCenter) - halfSize, glm::vec2(drawnCenter) + halfSize };

    for(const glm::vec4& taken : _drawnTextBoxes)
    {
        if(box.x < taken.z && taken.x < box.z && box.y < taken.w && taken.y < box.w)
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

    for(u32 decade { 0 }; 8 > decade; ++decade, power *= 10.0)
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

glm::vec4 RetroFuturaGUI::GraphHolder::firstColorOf(const IWidgetDecoration& part)
{
    const std::vector<glm::vec4>& colors { part.GetShownColors(ColorState::Enabled) };

    if(colors.empty())
        return glm::vec4(0.0f);

    return colors.front();
}

uSize RetroFuturaGUI::GraphHolder::indexOf(const GraphAxis axis)
{
    return (std::min)(static_cast<uSize>(axis), uSize { 2 });
}
