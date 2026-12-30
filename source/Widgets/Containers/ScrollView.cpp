#include "ScrollView.hpp"
#include "Surface.hpp"
#include "IDropDown.hpp"
#include "IWidget.hpp"
#include "IncludeHelper.hpp"
#include "PlatformBridge.hpp"
#include "Shader.hpp"
#include "Window.hpp"
#include <memory>
#include <algorithm>
#include <cmath>
#include <utility>


RetroFuturaGUI::ScrollView::ScrollView(std::string_view name, Projection* projection, IHierarchyNode* parentWidget, const WidgetTypeID parentWidgetTypeID, Surface* parentWindow)
    : IWidget(name, projection, parentWidget, parentWidgetTypeID, parentWindow)
{
    _widgetTypeID = WidgetTypeID::ScrollView;
    _background.SetTransitionSettings(&_transitionSettings);
    _border.SetTransitionSettings(&_transitionSettings);
    useBorderGap(&_background, &_border);
    useFlavors(&_background, &_border, nullptr);
}

void RetroFuturaGUI::ScrollView::Draw()
{
    const Vector3 viewSize { getInnerSize() };
    const auto draw = [this](ScrollViewCell& cell)
    {
        if(cell._PendingRemoval)
            return;

        if(!cell._Widget)
            return;

        if(!isCellInDepth(cell))
            return;

        cell._Widget->DrawAtOpacity();
    };

    {
        const Shader::ClipScope clip { Vector4(_position._X - viewSize._X * 0.5f, _position._Y - viewSize._Y * 0.5f, viewSize._X, viewSize._Y), _position._Z, _projection }; //content scrolled past the border is cut away.

        // A stack along Z draws from the back, so a cell's see-through edges blend over the cells behind it
        if(ScrollAxis::Z == _alignmentDirection)
            std::for_each(_items.rbegin(), _items.rend(), draw);
        else
            std::for_each(_items.begin(), _items.end(), draw);
    }

    if(_showBackground)
        _background.Draw();

    if(_showBorder)
        _border.Draw();
}

void RetroFuturaGUI::ScrollView::interact()
{
    performPendingRemoval();
    followPointer();
    findPointerCell();

    for(ScrollViewCell& cell : _items)
    {
        // A cell removed during this loop, by the slot of a widget earlier in it, is skipped but stays alive until the next frame.
        if(cell._PendingRemoval)
            continue;

        if(!cell._Widget)
            continue;

        if(!isCellInDepth(cell))
            continue;

        cell._Widget->Interact();
    }

    scrollByWheel();
}

bool RetroFuturaGUI::ScrollView::isCellInDepth(const ScrollViewCell& cell) const
{
    if(!isScrollEnabled(ScrollEnable::Z))
        return true; //nothing scrolls along Z, so every cell keeps its depth

    if(!cell._Widget)
        return false;

    // Scrolled past the view's front, a cell would come toward the viewer. Beyond its back it lies outside the view
    const f32
        depth { cell._Widget->GetPosition()._Z },
        halfDepth { getInnerSize()._Z * 0.5f };
    return _position._Z - halfDepth <= depth && _position._Z + halfDepth >= depth;
}

void RetroFuturaGUI::ScrollView::findPointerCell()
{
    _pointerCell = nullptr;

    if(ScrollAxis::Z != _alignmentDirection)
        return;

    const PointerState pointer { readPointer() };

    if(!pointer._HasPosition)
        return;

    // From the front: the first cell under the pointer covers the ones behind it
    for(const ScrollViewCell& cell : _items)
    {
        if(cell._PendingRemoval)
            continue;

        if(!cell._Widget)
            continue;

        if(!isCellInDepth(cell))
            continue;

        const std::optional<Vector2> cellPoint { cell._Widget->toOwnLayoutPoint(pointer._WindowPosition) };

        if(!cellPoint || !cell._Widget->isPointInside(*cellPoint))
            continue;

        _pointerCell = cell._Widget.get();
        return;
    }
}

void RetroFuturaGUI::ScrollView::SetAlignmentDirection(const ScrollAxis direction)
{
    _alignmentDirection = direction;
    layoutCells();
}

RetroFuturaGUI::ScrollView::ScrollAxis RetroFuturaGUI::ScrollView::GetAlignmentDirection() const
{
    return _alignmentDirection;
}

void RetroFuturaGUI::ScrollView::SetCellPadding(const f32 padding)
{
    _cellPadding = padding;
    layoutCells();
}

f32 RetroFuturaGUI::ScrollView::GetCellPadding() const
{
    return _cellPadding;
}

RetroFuturaGUI::IWidget* RetroFuturaGUI::ScrollView::findSelectableChild()
{
    for(const ScrollViewCell& cell : _items)
    {
        if(cell._PendingRemoval)
            continue;

        if(IWidget* found { findSelectableIn(cell._Widget.get()) })
            return found;
    }

    return nullptr;
}

void RetroFuturaGUI::ScrollView::update()
{
    bool isResized { false };

    for(ScrollViewCell& cell : _items)
    {
        if(cell._PendingRemoval)
            continue;

        if(!cell._Widget)
            continue;

        cell._Widget->Update();
        isResized = isResized || cell._Widget->GetSize() != cell._Size;
    }

    //A widget resized since the cells were laid out moves the ones after it
    if(isResized)
        layoutCells();
}

void RetroFuturaGUI::ScrollView::SetWheelScrollStep(const f32 step)
{
    _wheelScrollStep = step;
}

f32 RetroFuturaGUI::ScrollView::GetWheelScrollStep() const
{
    return _wheelScrollStep;
}

void RetroFuturaGUI::ScrollView::scrollByWheel()
{
    const PointerState pointer { readPointer() };

    if(pointer._IsCaptured)
        return;

    if(!_isEnabledFlag)
        return;

    if(!pointer._HasPosition || !isPointInside(pointer._Position))
        return;

    const u32 linesPerNotch { PlatformBridge::Input::GetWheelScrollLines() };
    const Vector3 innerSize { getInnerSize() };
    //0 lines means a page per notch: as far as the view shows
    const Vector2 notchDistance { 0 == linesPerNotch ? innerSize.GetXY() : Vector2(static_cast<f32>(linesPerNotch) * _wheelScrollStep) };
    Vector3 scrollPosition { _scrollPosition };
    WheelParts takenParts { WheelParts::None };

    if(0.0f != pointer._Wheel._X && canScrollAlong(ScrollEnable::X))
    {
        scrollPosition._X += pointer._Wheel._X * notchDistance._X;
        takenParts = takenParts | WheelParts::Horizontal;
    }

    if(0.0f != pointer._Wheel._Y && canScrollAlong(ScrollEnable::Y))
    {
        scrollPosition._Y -= pointer._Wheel._Y * notchDistance._Y; //away from the user scrolls up, toward the start of the content
        takenParts = takenParts | WheelParts::Vertical;
    }
    else if(0.0f != pointer._Wheel._Y && !isScrollEnabled(ScrollEnable::Y) && canScrollAlong(ScrollEnable::Z))
    {
        // A view that scrolls only in depth takes the plain wheel for it
        const f32 depthNotch { 0 == linesPerNotch ? innerSize._Z : static_cast<f32>(linesPerNotch) * _wheelScrollStep };
        scrollPosition._Z += pointer._Wheel._Y * depthNotch;
        takenParts = takenParts | WheelParts::Vertical;
    }

    //A finger dragging on a touch screen: the content follows it, as when it's dragged with a held press (dragScroll)
    if(0.0f != pointer._Drag._X && canScrollAlong(ScrollEnable::X))
    {
        scrollPosition._X -= pointer._Drag._X;
        takenParts = takenParts | WheelParts::Horizontal;
    }

    if(0.0f != pointer._Drag._Y && canScrollAlong(ScrollEnable::Y))
    {
        scrollPosition._Y += pointer._Drag._Y; //window y counts upward
        takenParts = takenParts | WheelParts::Vertical;
    }

    if(1.0f != pointer._PinchScale && canScrollAlong(ScrollEnable::Z))
    {
        scrollPosition._Z += std::log2(pointer._PinchScale) * innerSize._Z; //spreading the fingers to twice the distance goes one view deeper
        takenParts = takenParts | WheelParts::Pinch;
    }

    //A part it can't scroll by stays for the containers around it, even over the view
    if(WheelParts::None == takenParts)
        return;

    Window::TakeWheel(_parentWindow, takenParts);
    applyScrollPosition(scrollPosition);
}

bool RetroFuturaGUI::ScrollView::RemoveWidget(std::string_view name)
{
    ScrollViewCell* cell { findCell(name) };

    if(!cell)
        return false;

    // A widget mustn't be destroyed right now since one or more of its slot might be running 
    cell->_PendingRemoval = true;
    _hasPendingRemovals = true;
    layoutCells();
    return true;
}

void RetroFuturaGUI::ScrollView::adoptWidget(std::unique_ptr<IWidget> widget)
{
    if(!widget)
        return;

    const Vector3 size { widget->GetSize() };
    _items.push_back(ScrollViewCell { ._Position = Vector3(0.0f), ._Size = size, ._Widget = std::move(widget), ._PendingRemoval = false });
    layoutCells();
}

RetroFuturaGUI::ScrollView::ScrollViewCell* RetroFuturaGUI::ScrollView::findCell(std::string_view name)
{
    return const_cast<ScrollViewCell*>(std::as_const(*this).findCell(name));
}

const RetroFuturaGUI::ScrollView::ScrollViewCell* RetroFuturaGUI::ScrollView::findCell(std::string_view name) const
{
    const auto cellIterator { std::ranges::find_if(_items, [name](const ScrollViewCell& cell)
    {
        if(!cell._Widget)
            return false;

        return !cell._PendingRemoval && name == cell._Widget->GetName();
    }) };

    if(cellIterator == _items.end())
        return nullptr;

    return &*cellIterator;
}

void RetroFuturaGUI::ScrollView::applySize(const Vector3& size)
{
    IWidget::applySize(size);
    _background.SetSize(size.GetXY());
    _border.SetSize(size.GetXY());
    layoutCells();
}

void RetroFuturaGUI::ScrollView::applyPosition(const Vector3& position)
{
    IWidget::applyPosition(position);
    _background.SetPosition(position + Vector3(0.0f, 0.0f, 0.01f));
    _border.SetPosition(position + Vector3(0.0f, 0.0f, 0.02f));
    layoutCells();
}

void RetroFuturaGUI::ScrollView::EnableScrolling(const ScrollEnable enableMask)
{
    _enableMask = enableMask;
}

RetroFuturaGUI::ScrollView::ScrollEnable RetroFuturaGUI::ScrollView::GetEnabledScrolling() const
{
    return _enableMask;
}

f32 RetroFuturaGUI::ScrollView::GetScrollPosition(const ScrollAxis axis) const
{
    switch(axis)
    {
        case ScrollAxis::Y:
            return _scrollPosition._Y;
        case ScrollAxis::Z:
            return _scrollPosition._Z;
        default:
            return _scrollPosition._X;
    }
}

f32 RetroFuturaGUI::ScrollView::GetMaxScrollPosition(const ScrollAxis axis) const
{
    // ScrollAxis counts X, Y, Z from 0, as a vector's axes are numbered
    const Vector3 overflow { _contentExtent - getInnerSize() };
    return std::max(0.0f, overflow[static_cast<uSize>(axis)]);
}

void RetroFuturaGUI::ScrollView::SetScrollPosition(const ScrollAxis axis, const f32 scrollPosition)
{
    // ScrollAxis counts X, Y, Z from 0, as a vector's axes are numbered.
    Vector3 newScrollPosition { _scrollPosition };
    newScrollPosition[static_cast<uSize>(axis)] = scrollPosition;
    applyScrollPosition(newScrollPosition);
}

void RetroFuturaGUI::ScrollView::followPointer()
{
    const PointerState pointer { readPointer() };

    if(pointer._IsCaptured)
        return; //enclosing ScrollView has taken the pointer

    const bool //drop presses that started outside and were dragged into this view
        isMouseInside { pointer._HasPosition && isPointInside(pointer._Position) },
        isPressStart { pointer._LeftButtonPressed && !_wasClicked };
    _wasClicked = pointer._LeftButtonPressed;

    // A press keeps going when the pointer leaves the view and ends only when the button is released, so it is advanced before the hover state
    updatePress(pointer, isMouseInside);

    if(!_isEnabledFlag || !isMouseInside)
    {
        if(_mouseEnteredFlag)
        {
            _mouseEnteredFlag = false;
            _onMouseLeaveAsync.EmitAsync();
            _onMouseLeave.Emit();

            // A press that left the view stays in its Clicked colors until the button is released.
            if(_pressPhase == PressPhase::None)
                setColors(getRestingColorState());
        }

        return;
    }

    _whileHoverAsync.EmitAsync();
    _whileHover.Emit();

    if(!_mouseEnteredFlag)
    {
        _mouseEnteredFlag = true;
        _onMouseEnterAsync.EmitAsync();
        _onMouseEnter.Emit();

        if(_pressPhase == PressPhase::None)
            setColors(ColorState::Hover);
    }

    if(isPressStart)
    {
        // Anywhere inside the view, on a widget or between them, the press is held back while the view decides whether it is a click or a scroll.
        _pressPhase = canScrollAlong(ScrollEnable::X) || canScrollAlong(ScrollEnable::Y) ? PressPhase::Deciding : PressPhase::HandedOver;
        _pressPosition = pointer._Position;
        _previousMousePosition = pointer._Position;
        _onClickAsync.EmitAsync();
        _onClick.Emit();
        setColors(ColorState::Clicked);
    }
}

void RetroFuturaGUI::ScrollView::updatePress(const PointerState& pointer, const bool isMouseInside)
{
    switch(_pressPhase)
    {
        case PressPhase::Deciding:
        {
            // Only movement decides, never time: a press held still for a while can still turn into a scroll
            const Vector2 travel { pointer._Position - _pressPosition };

            // The threshold is checked before the release, so a quick flick that ends within one frame still counts as a move.
            if(pointer._HasPosition && _dragThreshold < travel.GetLength())
            {
                // The axis the pointer mostly moved along decides
                const ScrollEnable movedAxis { std::abs(travel._Y) < std::abs(travel._X) ? ScrollEnable::X : ScrollEnable::Y };

                if(canScrollAlong(movedAxis))
                {
                    _pressPhase = PressPhase::Scrolling;
                    dragScroll(pointer._Position);
                }
                else
                    _pressPhase = PressPhase::HandedOver;
            }
            else if(!pointer._LeftButtonPressed) // Released before it moved, so it was a click
            {
                _pressPhase = PressPhase::Replaying;
                releasePress(isMouseInside);
            }
        }
        break;
        case PressPhase::Scrolling:
            if(!pointer._LeftButtonPressed)
            {
                _pressPhase = PressPhase::None;
                releasePress(isMouseInside);
            }
            else if(pointer._HasPosition && _isEnabledFlag)
            {
                dragScroll(pointer._Position);
            }
        break;
        case PressPhase::Replaying:
            _pressPhase = PressPhase::None;
        break;
        case PressPhase::HandedOver:
            if(!pointer._LeftButtonPressed)
            {
                _pressPhase = PressPhase::None;
                releasePress(isMouseInside);
            }
        break;
        default:
        break;
    }
}

void RetroFuturaGUI::ScrollView::FilterPointer(PointerState& pointer, const IHierarchyNode* reader) const
{
    // Content cut away past the border takes no pointer either
    const std::optional<Vector2> viewPoint { toOwnLayoutPoint(pointer._WindowPosition) };
    const bool isInView { viewPoint.has_value() && isPointInsideRect(*viewPoint, getInnerSize(), _position, Vector3(0.0f)) };

    if(!isInView && !IDropDown::IsOpenListAt(_parentWindow, pointer._WindowPosition))
        pointer._HasPosition = false;

    // In a stack along Z only the frontmost cell under the pointer has it. The cells behind it are covered
    if(ScrollAxis::Z == _alignmentDirection && !isInsidePointerCell(reader))
        pointer._HasPosition = false;

    switch(_pressPhase)
    {
        case PressPhase::Deciding:
            pointer._LeftButtonPressed = false;
        break;
        case PressPhase::Scrolling:
            pointer._LeftButtonPressed = false;
            pointer._IsCaptured = true;
        break;
        case PressPhase::Replaying:
            pointer._LeftButtonPressed = true;
        break;
        default:
        break;
    }
}

bool RetroFuturaGUI::ScrollView::isInsidePointerCell(const IHierarchyNode* reader) const
{
    if(!_pointerCell)
        return false;

    for(const IHierarchyNode* node { reader }; node; node = node->GetParent())
    {
        if(node == _pointerCell)
            return true;
    }

    return false;
}

bool RetroFuturaGUI::ScrollView::canScrollAlong(const ScrollEnable axis) const
{
    if(!isScrollEnabled(axis))
        return false;

    const Vector3 overflow { _contentExtent - getInnerSize() };

    switch(axis)
    {
        case ScrollEnable::X:
            return 0.0f < overflow._X;
        case ScrollEnable::Y:
            return 0.0f < overflow._Y;
        case ScrollEnable::Z:
            return 0.0f < overflow._Z;
        default:
            return false;
    }
}

void RetroFuturaGUI::ScrollView::dragScroll(const Vector2& mousePosition)
{
    const Vector2 mouseDelta { mousePosition - _previousMousePosition };
    _previousMousePosition = mousePosition;

    // The content sticks to the pointer, so dragging pulls it along. The scroll position counts how far the view has moved
    // right and down into the content, so dragging right or down lowers it.
    Vector3 scrollPosition { _scrollPosition };

    if(isScrollEnabled(ScrollEnable::X))
        scrollPosition._X -= mouseDelta._X; //dragging right gives a positive delta

    if(isScrollEnabled(ScrollEnable::Y))
        scrollPosition._Y += mouseDelta._Y; //window y counts upward, so dragging down gives a negative delta

    applyScrollPosition(scrollPosition);
}

void RetroFuturaGUI::ScrollView::releasePress(const bool isMouseInside)
{
    _onReleaseAsync.EmitAsync();
    _onRelease.Emit();
    setColors(isMouseInside ? ColorState::Hover : ColorState::Enabled);
}

void RetroFuturaGUI::ScrollView::applyScrollPosition(const Vector3& scrollPosition)
{
    const Vector3 previousScrollPosition { _scrollPosition };
    _scrollPosition = scrollPosition;

    // Clamps the scroll position to the content and moves every widget to where it now shows.
    layoutCells();

    // Only an axis that actually moved emits, so dragging against the end of the content stays silent.
    if(previousScrollPosition._X != _scrollPosition._X)
    {
        _onXScrolledAsync.EmitAsync();
        _onXScrolled.Emit();
    }

    if(previousScrollPosition._Y != _scrollPosition._Y)
    {
        _onYScrolledAsync.EmitAsync();
        _onYScrolled.Emit();
    }

    if(previousScrollPosition._Z != _scrollPosition._Z)
    {
        _onZScrolledAsync.EmitAsync();
        _onZScrolled.Emit();
    }
}

void RetroFuturaGUI::ScrollView::Connect_OnXScrolled(const typename Signal<>::Slot& slot, const bool async)
{
    if(async)
        _onXScrolledAsync.Connect(slot);
    else
        _onXScrolled.Connect(slot);
}

void RetroFuturaGUI::ScrollView::Disconnect_OnXScrolled(const typename Signal<>::Slot& slot)
{
    _onXScrolled.Disconnect(slot);
    _onXScrolledAsync.Disconnect(slot);
}

void RetroFuturaGUI::ScrollView::Connect_OnYScrolled(const typename Signal<>::Slot& slot, const bool async)
{
    if(async)
        _onYScrolledAsync.Connect(slot);
    else
        _onYScrolled.Connect(slot);
}

void RetroFuturaGUI::ScrollView::Disconnect_OnYScrolled(const typename Signal<>::Slot& slot)
{
    _onYScrolled.Disconnect(slot);
    _onYScrolledAsync.Disconnect(slot);
}

void RetroFuturaGUI::ScrollView::Connect_OnZScrolled(const typename Signal<>::Slot& slot, const bool async)
{
    if(async)
        _onZScrolledAsync.Connect(slot);
    else
        _onZScrolled.Connect(slot);
}

void RetroFuturaGUI::ScrollView::Disconnect_OnZScrolled(const typename Signal<>::Slot& slot)
{
    _onZScrolled.Disconnect(slot);
    _onZScrolledAsync.Disconnect(slot);
}

bool RetroFuturaGUI::ScrollView::isScrollEnabled(const ScrollEnable axis) const
{
    return 0 != (static_cast<u32>(_enableMask) & static_cast<u32>(axis));
}

void RetroFuturaGUI::ScrollView::bringChildIntoView(const IWidget& child, const IWidget& widget)
{
    const auto cell { std::ranges::find_if(_items, [&child](const ScrollViewCell& item) { return &child == item._Widget.get(); }) };

    if(_items.end() == cell)
        return;

    const Vector3
        viewSize { getInnerSize() },
        contentOrigin { contentToWindow(Vector3(0.0f)) },
        widgetSize { widget.GetSize() },
        widgetPosition { widget.GetPosition() };
    const Vector2 widgetStart { widgetPosition._X - widgetSize._X * 0.5f - contentOrigin._X, contentOrigin._Y - widgetPosition._Y - widgetSize._Y * 0.5f }; //in the content, whose y runs downward.
    Vector3 scrollPosition { _scrollPosition };

    for(uSize axis { 0 }; 3 > axis; ++axis)
    {
        if(!canScrollAlong(static_cast<ScrollEnable>(1u << axis))) //the bits run X, Y, Z, as a vector's axes are numbered
            continue;

        //A cell larger than the view can't show whole, so the widget in it decides. A layer always counts whole along Z
        const bool isWidgetShown { 2 > axis && cell->_Size[axis] > viewSize[axis] };
        const f32
            start { !isWidgetShown ? cell->_Position[axis] : 0 == axis ? widgetStart._X : widgetStart._Y },
            end { start + (isWidgetShown ? widgetSize[axis] : cell->_Size[axis]) };

        if(end > scrollPosition[axis] + viewSize[axis])
            scrollPosition[axis] = end - viewSize[axis];

        if(start < scrollPosition[axis])
            scrollPosition[axis] = start; //its start wins over its end when it is larger than the view
    }

    if(scrollPosition == _scrollPosition)
        return;

    applyScrollPosition(scrollPosition);
}

bool RetroFuturaGUI::ScrollView::isChildCoveredAt(const IWidget& child, const Vector2& windowPoint) const
{
    if(ScrollAxis::Z != _alignmentDirection)
        return false;

    for(const ScrollViewCell& cell : _items)
    {
        if(&child == cell._Widget.get())
            return false; //the ones after it lie behind

        if(cell._PendingRemoval)
            continue;

        if(!cell._Widget)
            continue;

        if(!isCellInDepth(cell))
            continue;

        const std::optional<Vector2> cellPoint { cell._Widget->toOwnLayoutPoint(windowPoint) };

        if(cellPoint && cell._Widget->isPointInside(*cellPoint))
            return true;
    }

    return false;
}

void RetroFuturaGUI::ScrollView::EnableBackground(const bool enable)
{
    _showBackground = enable;
}

bool RetroFuturaGUI::ScrollView::IsBackgroundEnabled() const
{
    return _showBackground;
}

void RetroFuturaGUI::ScrollView::EnableBorder(const bool enable)
{
    _showBorder = enable;
    layoutCells();
}

bool RetroFuturaGUI::ScrollView::IsBorderEnabled() const
{
    return _showBorder;
}

void RetroFuturaGUI::ScrollView::layoutCells()
{
    const Transitions::InstantScope instant { true }; //a container lays its widgets out at once, whatever transitions they have
    const uSize stackAxis { static_cast<uSize>(_alignmentDirection) };
    const Vector3 viewSize { getInnerSize() };

    // First pass, measuring: the cells add up along the stacking axis. Across it, every cell spans the view,
    // or the widest widget when that is wider, so each widget can be aligned within the same span.
    Vector3 contentExtent { viewSize };
    contentExtent[stackAxis] = 0.0f;
    uSize cellCount { 0 };

    for(ScrollViewCell& cell : _items)
    {
        if(cell._PendingRemoval)
            continue;

        if(!cell._Widget)
            continue;

        cell._Size = cell._Widget->GetSize();

        for(uSize axis { 0 }; 3 > axis; ++axis)
        {
            if(axis == stackAxis)
                contentExtent[axis] += cell._Size[axis];
            else
                contentExtent[axis] = std::max(contentExtent[axis], cell._Size[axis]);
        }

        ++cellCount;
    }

    if(1 < cellCount)
        contentExtent[stackAxis] += _cellPadding * static_cast<f32>(cellCount - 1);

    _contentExtent = contentExtent;

    // Content that shrank, after a removal or a resize, can leave the view scrolled past its end, so the scroll position is pulled back within reach.
    _scrollPosition = Vector3::Clamp(_scrollPosition, Vector3(0.0f), Vector3::Maximum(contentExtent - viewSize, Vector3(0.0f)));

    // Second pass, placing: each widget follows the previous one along the stacking axis, and sits in its span by the cell span alignment across it.
    const Vector3 alignment { getSpanAlignmentFactors() };
    f32 offset { 0.0f };

    for(ScrollViewCell& cell : _items)
    {
        if(cell._PendingRemoval)
            continue;

        if(!cell._Widget)
            continue;

        cell._Position = (contentExtent - cell._Size) * alignment;
        cell._Position[stackAxis] = offset;
        offset += cell._Size[stackAxis] + _cellPadding;

        cell._Widget->SetPosition(contentToWindow(cell._Position + cell._Size * 0.5f));
    }
}

RetroFuturaGUI::Vector3 RetroFuturaGUI::ScrollView::getInnerSize() const
{
    if(!_showBorder)
        return _size;

    // The border is drawn inside the widget's rectangle, so the cells scroll through what is left inside it
    const f32 inset { 2.0f * _border.GetWidth() };
    return Vector3(std::max(_size._X - inset, 0.0f), std::max(_size._Y - inset, 0.0f), _size._Z);
}

RetroFuturaGUI::Vector3 RetroFuturaGUI::ScrollView::contentToWindow(const Vector3& point) const
{
    // Content starts at the view's top-left front corner and runs rightward, downward and away from the
    //  camera. Scrolling moves it the opposite way, which brings what lies further along into view
    const Vector3 viewSize { getInnerSize() };
    const Vector3 scrolledPoint { point - _scrollPosition };

    return Vector3(_position._X - viewSize._X * 0.5f + scrolledPoint._X,
                     _position._Y + viewSize._Y * 0.5f - scrolledPoint._Y,
                     _position._Z + viewSize._Z * 0.5f - scrolledPoint._Z);
}

RetroFuturaGUI::Vector3 RetroFuturaGUI::ScrollView::getSpanAlignmentFactors() const
{
    Vector3 factors { 0.5f };

    switch(_cellSpanAlignment._Horizontal)
    {
        case HorizontalSpanAlignment::Left:
            factors._X = 0.0f;
        break;
        case HorizontalSpanAlignment::Right:
            factors._X = 1.0f;
        break;
        default:
        break;
    }

    switch(_cellSpanAlignment._Vertical)
    {
        case VerticalSpanAlignment::Top:
            factors._Y = 0.0f;
        break;
        case VerticalSpanAlignment::Bottom:
            factors._Y = 1.0f;
        break;
        default:
        break;
    }

    switch(_cellSpanAlignment._Applicatal)
    {
        case ApplicatalSpanAlignment::Front:
            factors._Z = 0.0f;
        break;
        case ApplicatalSpanAlignment::Back:
            factors._Z = 1.0f;
        break;
        default:
        break;
    }

    return factors;
}

void RetroFuturaGUI::ScrollView::applyColors(const ColorState state)
{
    _background.SetColorState(state);
    _border.SetColorState(state);
}

void RetroFuturaGUI::ScrollView::performPendingRemoval()
{
    if(!_hasPendingRemovals)
        return;

    std::erase_if(_items, [](const ScrollViewCell& cell) { return cell._PendingRemoval; });
    _hasPendingRemovals = false;
}

RetroFuturaGUI::Background& RetroFuturaGUI::ScrollView::GetBackground()
{
    return _background;
}

const RetroFuturaGUI::Background& RetroFuturaGUI::ScrollView::GetBackground() const
{
    return _background;
}

RetroFuturaGUI::Border& RetroFuturaGUI::ScrollView::GetBorder()
{
    return _border;
}

const RetroFuturaGUI::Border& RetroFuturaGUI::ScrollView::GetBorder() const
{
    return _border;
}