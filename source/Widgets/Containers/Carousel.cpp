#include "Carousel.hpp"
#include "Surface.hpp"
#include "Math.hpp"
#include <algorithm>
#include <cmath>
#include <iterator>
#include <numbers>

RetroFuturaGUI::Carousel::Carousel(std::string_view name, Projection* projection, IHierarchyNode* parentWidget, const WidgetTypeID parentWidgetTypeID, Surface* parentWindow)
    : IWidget(name, projection, parentWidget, parentWidgetTypeID, parentWindow)
{
    _widgetTypeID = WidgetTypeID::Carousel;
    _turn.Jump(0.0f);
}

bool RetroFuturaGUI::Carousel::RemoveWidget(std::string_view name)
{
    EnvironmentEntry* entry { findEntry(name) };

    if(!entry)
        return false;

    //Kept alive until the next Interact, which closes the ring up
    _removedWidgets.push_back(std::move(entry->_Widget));
    return true;
}

RetroFuturaGUI::IWidget* RetroFuturaGUI::Carousel::GetWidget(std::string_view name) const
{
    const EnvironmentEntry* entry { findEntry(name) };

    if(!entry)
        return nullptr;

    return entry->_Widget.get();
}

RetroFuturaGUI::IWidget* RetroFuturaGUI::Carousel::GetWidget(const uSize index) const
{
    if(_entries.size() <= index)
        return nullptr;

    return _entries[index]._Widget.get();
}

uSize RetroFuturaGUI::Carousel::GetWidgetCount() const
{
    return _entries.size();
}

bool RetroFuturaGUI::Carousel::SetPlacement(std::string_view name, const EnvironmentPlacement& placement)
{
    EnvironmentEntry* entry { findEntry(name) };

    if(!entry)
        return false;

    entry->_Placement = placement;
    placeWidgets();
    return true;
}

const RetroFuturaGUI::EnvironmentPlacement* RetroFuturaGUI::Carousel::GetPlacement(std::string_view name) const
{
    const EnvironmentEntry* entry { findEntry(name) };

    if(!entry)
        return nullptr;

    return &entry->_Placement;
}

void RetroFuturaGUI::Carousel::ShowWidget(std::string_view name, const bool show)
{
    EnvironmentEntry* entry { findEntry(name) };

    if(!entry)
        return;

    entry->_Show = show;
}

bool RetroFuturaGUI::Carousel::IsWidgetShown(std::string_view name) const
{
    const EnvironmentEntry* entry { findEntry(name) };

    if(!entry)
        return false;

    return entry->_Show;
}

void RetroFuturaGUI::Carousel::SetAxis(const Axis axis)
{
    _axis = axis;
    placeWidgets();
}

RetroFuturaGUI::Carousel::Axis RetroFuturaGUI::Carousel::GetAxis() const
{
    return _axis;
}

void RetroFuturaGUI::Carousel::bringChildIntoView(const IWidget& child, [[maybe_unused]] const IWidget& widget)
{
    const auto entry { std::ranges::find_if(_entries, [&child](const EnvironmentEntry& candidate) { return &child == candidate._Widget.get(); }) };

    if(_entries.end() == entry)
        return;

    SetFrontIndex(static_cast<uSize>(std::distance(_entries.begin(), entry)), true);
}

RetroFuturaGUI::IWidget* RetroFuturaGUI::Carousel::stepSelectionInside(const IWidget& selected, const SelectionDirection direction)
{
    //The next place lies to the right of the front one, above it around the X axis
    const bool isUpright { Axis::X == _axis };
    const SelectionDirection
        forward { isUpright ? SelectionDirection::Up : SelectionDirection::Right },
        backward { isUpright ? SelectionDirection::Down : SelectionDirection::Left };

    if(forward != direction && backward != direction)
        return nullptr;

    const uSize
        count { _entries.size() },
        place { findPlaceOf(selected) };

    if(count <= place)
        return nullptr;

    for(uSize step { 1 }; step < count; ++step)
    {
        const uSize index { (place + (forward == direction ? step : count - step)) % count };

        if(!_entries[index]._Show)
            continue;

        IWidget* next { findSelectableIn(_entries[index]._Widget.get()) };

        if(!next)
            continue;

        //Turned here, as bringing it into view would take the shorter way round, against the direction after a long step
        const i32 places { static_cast<i32>(step) };
        SetFrontIndex(place, false);
        turnBy(forward == direction ? places : -places, true);
        return next;
    }

    return nullptr;
}

uSize RetroFuturaGUI::Carousel::findPlaceOf(const IWidget& widget) const
{
    for(const IHierarchyNode* node { &widget }; node; node = node->GetParent())
    {
        const auto entry { std::ranges::find_if(_entries, [node](const EnvironmentEntry& candidate) { return node == candidate._Widget.get(); }) };

        if(_entries.end() != entry)
            return static_cast<uSize>(std::distance(_entries.begin(), entry));
    }

    return _entries.size();
}

void RetroFuturaGUI::Carousel::SetFrontIndex(const uSize index, const bool emitSignal)
{
    const i32 count { static_cast<i32>(_entries.size()) };

    if(static_cast<uSize>(count) <= index)
        return;

    //The shorter way round
    i32 places { static_cast<i32>(index) - static_cast<i32>(GetFrontIndex()) };

    if(count / 2 < places)
        places -= count;
    else if(-count / 2 > places)
        places += count;

    turnBy(places, emitSignal);
}

uSize RetroFuturaGUI::Carousel::GetFrontIndex() const
{
    const i32 count { static_cast<i32>(_entries.size()) };

    if(0 == count)
        return 0;

    const i32 turned { static_cast<i32>(std::lround(_turn.GetTarget())) % count };
    return static_cast<uSize>(0 > turned ? turned + count : turned);
}

void RetroFuturaGUI::Carousel::SetTurnTransition(const Transition& transition)
{
    _turnTransition = transition;
}

const RetroFuturaGUI::Transition& RetroFuturaGUI::Carousel::GetTurnTransition() const
{
    return _turnTransition;
}

void RetroFuturaGUI::Carousel::Next(const bool emitSignal)
{
    turnBy(1, emitSignal);
}

void RetroFuturaGUI::Carousel::Previous(const bool emitSignal)
{
    turnBy(-1, emitSignal);
}

void RetroFuturaGUI::Carousel::Connect_OnFrontChanged(const typename Signal<>::Slot& slot, const bool async)
{
    if(async)
        _onFrontChangedAsync.Connect(slot);
    else
        _onFrontChanged.Connect(slot);
}

void RetroFuturaGUI::Carousel::Disconnect_OnFrontChanged(const typename Signal<>::Slot& slot)
{
    _onFrontChanged.Disconnect(slot);
    _onFrontChangedAsync.Disconnect(slot);
}

void RetroFuturaGUI::Carousel::Draw()
{
    for(const uSize index : _drawOrder)
    {
        if(_entries.size() <= index)
            continue;

        IWidget* widget { _entries[index]._Widget.get() };

        if(!widget || !_entries[index]._Show)
            continue;

        widget->DrawAtOpacity();
    }
}

void RetroFuturaGUI::Carousel::applySize(const Vector3& size)
{
    IWidget::applySize(size);
    placeWidgets();
}

void RetroFuturaGUI::Carousel::applyPosition(const Vector3& position)
{
    IWidget::applyPosition(position);
    placeWidgets();
}

void RetroFuturaGUI::Carousel::interact()
{
    _removedWidgets.clear(); //No slot of the removed widgets runs between frames!

    if(std::erase_if(_entries, [](const EnvironmentEntry& entry) { return !entry._Widget; }))
        placeWidgets();

    //Only the near half takes the pointer, so a click on a widget at the front never reaches one behind it. The selected widget
    //takes the keys while the ring still turns to it, or the next press would find nothing selected
    for(uSize index { 0 }; index < _entries.size(); ++index)
    {
        IWidget* widget { _entries[index]._Widget.get() };

        if(!widget || !_entries[index]._Show)
            continue;

        const bool isNear { index < _nearHalf.size() && _nearHalf[index] };

        if(!isNear && !isSelectionInside(*widget))
            continue;

        widget->Interact();
    }
}

void RetroFuturaGUI::Carousel::update()
{
    placeWidgets();

    for(uSize index { 0 }; index < _entries.size(); ++index)
    {
        IWidget* widget { _entries[index]._Widget.get() };

        if(!widget)
            continue;

        widget->Update();
    }
}

RetroFuturaGUI::EnvironmentEntry* RetroFuturaGUI::Carousel::findEntry(std::string_view name)
{
    return const_cast<EnvironmentEntry*>(std::as_const(*this).findEntry(name));
}

const RetroFuturaGUI::EnvironmentEntry* RetroFuturaGUI::Carousel::findEntry(std::string_view name) const
{
    const auto entryIterator { std::ranges::find_if(_entries, [name](const EnvironmentEntry& entry) { return entry._Widget && name == entry._Widget->GetName(); }) };

    if(entryIterator == _entries.end())
        return nullptr;

    return &*entryIterator;
}

void RetroFuturaGUI::Carousel::placeWidgets()
{
    //Read before the InstantScope, inside which the turn would show its target at once
    const f32 turn { _turn.Get() };
    const Transitions::InstantScope instant { true };
    std::vector<f32> eyeDistances(_entries.size(), 0.0f);
    _nearHalf.assign(_entries.size(), false);
    _drawOrder.clear();

    for(uSize index { 0 }; index < _entries.size(); ++index)
    {
        const EnvironmentEntry& entry { _entries[index] };

        if(!entry._Widget)
            continue;

        //Size goes first, because some widgets lay out their parts from their size when they are moved
        const auto [ringOffset, towardFront] { getRingOffset(index, turn) };
        const EnvironmentPlacement shown { getShownPlacement(entry) };
        const Vector3 position { _position + ringOffset + shown._Position * _size._Y };
        entry._Widget->SetSize(shown._Size * _size._Y);
        entry._Widget->SetRotation(getFacingRotation(position, shown._Rotation));
        entry._Widget->SetPosition(position);

        _nearHalf[index] = Axis::Z == _axis || -0.01f <= towardFront;
        eyeDistances[index] = getEyeDistance(position);
        _drawOrder.push_back(index);
    }

    std::ranges::stable_sort(_drawOrder, [&eyeDistances](const uSize first, const uSize second) { return eyeDistances[first] > eyeDistances[second]; });
}

std::pair<RetroFuturaGUI::Vector3, f32> RetroFuturaGUI::Carousel::getRingOffset(const uSize index, const f32 turn) const
{
    if(_entries.empty())
        return { Vector3(0.0f), 1.0f };

    //The place at the front sits at angle 0. Turning on by one brings the place to its right (above for X) there
    const f32 angle { 2.0f * std::numbers::pi_v<f32> * (static_cast<f32>(index) - turn) / static_cast<f32>(_entries.size()) };
    const Vector3 radius { _size * 0.5f };
    const f32 sine { std::sin(angle) };
    const f32 cosine { std::cos(angle) };

    switch(_axis)
    {
        case Axis::X:
            return { Vector3(0.0f, sine * radius._Y, cosine * radius._Z), cosine };
        case Axis::Z:
            return { Vector3(sine * radius._X, -cosine * radius._Y, 0.0f), cosine };
        case Axis::Y:
        default:
            return { Vector3(sine * radius._X, 0.0f, cosine * radius._Z), cosine };
    }
}

RetroFuturaGUI::Vector3 RetroFuturaGUI::Carousel::getFacingRotation(const Vector3& position, const Vector3& ownRotation) const
{
    //The eye is known where the Carousel last drew, so the direction to it is brought back into the Carousel's own frame, in
    //which its widgets are placed. A widget's front faces +z, and its top stays as upright on the screen as it can
    const Matrix3 toCarousel { getFrame().GetMatrix3().GetInverse() };
    const Vector3 inLayout { (getFrame() * Vector4(position, 1.0f)).GetXYZ() };
    const Vector3 towardEye { toCarousel * _projection.GetTowardEye(inLayout) };

    if(1e-6f >= towardEye.GetLength())
        return ownRotation;

    const Vector3 forward { towardEye.GetNormalized() };
    Vector3 right { (toCarousel * Vector3(0.0f, 1.0f, 0.0f)).CrossProduct(forward) };

    if(1e-6f >= right.GetLength())
        right = toCarousel * Vector3(1.0f, 0.0f, 0.0f); //seen straight from above or below

    right = right.GetNormalized();
    const Vector3 up { forward.CrossProduct(right) };

    //Its own rotation on top, in the same Z * Y * X order IWidget::getTilt turns it in, and read back the same way
    return (Matrix4(Matrix3(right, up, forward)) * Matrix4::Rotation(ownRotation)).GetRotation();
}

f32 RetroFuturaGUI::Carousel::getEyeDistance(const Vector3& position) const
{
    const Vector3 inLayout { (getFrame() * Vector4(position, 1.0f)).GetXYZ() };
    const Vector3 towardEye { _projection.GetTowardEye(inLayout) };

    //Under perspective the direction reaches the eye itself. Orthographic, it only points where the eye looks from
    if(_projection.GetEyePosition())
        return towardEye.GetLength();

    if(1e-6f >= towardEye.GetLength())
        return 0.0f;

    return -inLayout.DotProduct(towardEye.GetNormalized());
}

void RetroFuturaGUI::Carousel::turnBy(const i32 places, const bool emitSignal)
{
    if(_entries.empty() || 0 == places)
        return;

    const uSize formerFront { GetFrontIndex() };
    _turn.Set(_turn.GetTarget() + static_cast<f32>(places), _turnTransition);

    if(!emitSignal || formerFront == GetFrontIndex())
        return;

    _onFrontChanged.Emit();
    _onFrontChangedAsync.EmitAsync();
}

RetroFuturaGUI::EnvironmentPlacement RetroFuturaGUI::Carousel::getShownPlacement(const EnvironmentEntry& entry)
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