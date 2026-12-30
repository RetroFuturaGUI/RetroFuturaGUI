#include "Node.hpp"
#include "Surface.hpp"
#include <algorithm>

RetroFuturaGUI::Node::Node(std::string_view name, Projection* projection, IHierarchyNode* parentWidget, const WidgetTypeID parentWidgetTypeID, Surface* parentWindow)
    : IWidget(name, projection, parentWidget, parentWidgetTypeID, parentWindow)
{
    _widgetTypeID = WidgetTypeID::Node;
}

bool RetroFuturaGUI::Node::RemoveWidget(std::string_view name)
{
    EnvironmentEntry* entry { findEntry(name) };

    if(!entry)
        return false;

    //Kept alive until the next Interact
    _removedWidgets.push_back(std::move(entry->_Widget));
    return true;
}

RetroFuturaGUI::IWidget* RetroFuturaGUI::Node::GetWidget(std::string_view name) const
{
    const EnvironmentEntry* entry { findEntry(name) };

    if(!entry)
        return nullptr;

    return entry->_Widget.get();
}

RetroFuturaGUI::IWidget* RetroFuturaGUI::Node::GetWidget(const uSize index) const
{
    if(_entries.size() <= index)
        return nullptr;

    return _entries[index]._Widget.get();
}

uSize RetroFuturaGUI::Node::GetWidgetCount() const
{
    return _entries.size();
}

bool RetroFuturaGUI::Node::SetPlacement(std::string_view name, const EnvironmentPlacement& placement)
{
    EnvironmentEntry* entry { findEntry(name) };

    if(!entry)
        return false;

    entry->_Placement = placement;
    placeWidget(*entry);
    return true;
}

const RetroFuturaGUI::EnvironmentPlacement* RetroFuturaGUI::Node::GetPlacement(std::string_view name) const
{
    const EnvironmentEntry* entry { findEntry(name) };

    if(!entry)
        return nullptr;

    return &entry->_Placement;
}

void RetroFuturaGUI::Node::ShowWidget(std::string_view name, const bool show)
{
    EnvironmentEntry* entry { findEntry(name) };

    if(!entry)
        return;

    entry->_Show = show;
}

bool RetroFuturaGUI::Node::IsWidgetShown(std::string_view name) const
{
    const EnvironmentEntry* entry { findEntry(name) };

    if(!entry)
        return false;

    return entry->_Show;
}

void RetroFuturaGUI::Node::Draw()
{
    for(uSize index { 0 }; index < _entries.size(); ++index)
    {
        IWidget* widget { _entries[index]._Widget.get() };

        if(!widget || !_entries[index]._Show)
            continue;

        widget->DrawAtOpacity();
    }
}

void RetroFuturaGUI::Node::applySize(const Vector3& size)
{
    IWidget::applySize(size);

    for(const EnvironmentEntry& entry : _entries)
        placeWidget(entry);
}

void RetroFuturaGUI::Node::applyPosition(const Vector3& position)
{
    IWidget::applyPosition(position);

    for(const EnvironmentEntry& entry : _entries)
        placeWidget(entry);
}

void RetroFuturaGUI::Node::interact()
{
    _removedWidgets.clear(); //No slot of the removed widgets runs between frames!
    std::erase_if(_entries, [](const EnvironmentEntry& entry) { return !entry._Widget; });

    for(uSize index { 0 }; index < _entries.size(); ++index)
    {
        IWidget* widget { _entries[index]._Widget.get() };

        if(!widget || !_entries[index]._Show)
            continue;

        widget->Interact();
    }
}

RetroFuturaGUI::IWidget* RetroFuturaGUI::Node::findSelectableChild()
{
    for(const EnvironmentEntry& entry : _entries)
    {
        if(!entry._Show)
            continue;

        if(IWidget* found { findSelectableIn(entry._Widget.get()) })
            return found;
    }

    return nullptr;
}

void RetroFuturaGUI::Node::update()
{
    for(const EnvironmentEntry& entry : _entries)
    {
        if(!entry._Widget)
            continue;

        if(isPlacedEachFrame(*entry._Widget))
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

RetroFuturaGUI::EnvironmentEntry* RetroFuturaGUI::Node::findEntry(std::string_view name)
{
    return const_cast<EnvironmentEntry*>(std::as_const(*this).findEntry(name));
}

const RetroFuturaGUI::EnvironmentEntry* RetroFuturaGUI::Node::findEntry(std::string_view name) const
{
    const auto entryIterator { std::ranges::find_if(_entries, [name](const EnvironmentEntry& entry) { return entry._Widget && name == entry._Widget->GetName(); }) };

    if(entryIterator == _entries.end())
        return nullptr;

    return &*entryIterator;
}

void RetroFuturaGUI::Node::placeWidget(const EnvironmentEntry& entry) const
{
    const Transitions::InstantScope instant { true };
    if(!entry._Widget)
        return;

    //The Node's size is its Environment's units times its own factor, in pixels, so a unit in here spans it on each axis. Size
    //goes first, because some widgets lay out their parts from their size when they are moved
    const EnvironmentPlacement shown { getShownPlacement(entry) };
    entry._Widget->SetSize(shown._Size * _size);
    entry._Widget->SetRotation(shown._Rotation);
    entry._Widget->SetPosition(_position + shown._Position * _size);
}

RetroFuturaGUI::EnvironmentPlacement RetroFuturaGUI::Node::getShownPlacement(const EnvironmentEntry& entry, const uSize depth) const
{
    EnvironmentPlacement shown { entry._Placement };

    if(!entry._Widget)
        return shown;

    const Motions& motions { entry._Widget->GetMotions() };
    shown._Size = motions.Apply(MotionKind::Scale, shown._Size, false);
    shown._Position = motions.Apply(MotionKind::Move, shown._Position, false);

    if(isLooking(*entry._Widget))
        shown._Rotation = getLookingRotation(getLookDirection(entry, shown._Position, depth), entry._Placement._Rotation, entry._Widget->GetLookAtInversion());

    shown._Rotation = motions.ApplyRotation(shown._Rotation);
    return shown;
}

RetroFuturaGUI::Vector3 RetroFuturaGUI::Node::getLookDirection(const EnvironmentEntry& entry, const Vector3& position, const uSize depth) const
{
    if(!entry._Widget)
        return Vector3(0.0f);

    const LookAtTarget& target { entry._Widget->GetLookAtTarget() };

    //A unit spans the Node's size on each axis, so the direction is turned in its pixels
    if(LookAtKind::Widget == target._Kind)
    {
        const EnvironmentEntry* looked { 8 <= depth ? nullptr : findEntry(target._Widget) };

        if(!looked || looked == &entry)
            return Vector3(0.0f);

        return (getShownPlacement(*looked, depth + 1)._Position - position) * _size;
    }

    //The eye is known through the frame the Node last drew in. If flat, it looks straight out of the screen
    const Matrix4& frame { getFrame() };
    const Vector3 drawn { (frame * Vector4(_position + position * _size, 1.0f)).GetXYZ() };
    const Vector3 towardEye { _projection.GetEyePosition() ? _projection.GetTowardEye(drawn) : Vector3(0.0f, 0.0f, 1.0f) };
    return frame.GetMatrix3().GetInverse() * towardEye;
}