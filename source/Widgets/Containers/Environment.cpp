#include "Environment.hpp"
#include "Surface.hpp"
#include "Shader.hpp"
#include "Window.hpp"
#include "EnvironmentView.hpp"
#include "IDropDown.hpp"
#include "PlatformBridge.hpp"
#include "Math.hpp"
#include <algorithm>
#include <cmath>
#include <optional>
#include <print>
#include <utility>

RetroFuturaGUI::Environment::Environment(std::string_view name, Projection* projection, IHierarchyNode* parentWidget, const WidgetTypeID parentWidgetTypeID, Surface* parentWindow)
    : IWidget(name, projection, parentWidget, parentWidgetTypeID, parentWindow), _viewProjection(_projection)
{
    _widgetTypeID = WidgetTypeID::Environment;
    _size = Vector3(_projection.GetResolution()._X, _projection.GetResolution()._Y, _projection.GetDepth());
    _position = Vector3(_size._X * 0.5f, _size._Y * 0.5f, 0.0f);

    if(!SetExtent(Vector3(1.0f)))
    {
        std::println("ERROR::ENVIRONMENT::INVALID_EXTENT::{}::falling back to 1 on every axis", name);
        applyTransform();
    }

    _debugBox = std::make_unique<Frame>(&_viewProjection);

    if(!_debugBox)
        return;

    _debugBox->SetColors(_debugBoxColor);
    _debugBox->SetBorderWidth(2.0f);
}

bool RetroFuturaGUI::Environment::RemoveWidget(std::string_view name)
{
    EnvironmentEntry* entry { findEntry(name) };

    if(!entry)
        return false;

    //Kept alive until the next Interact, since one of its own slots may be running right now. The emptied entry goes then too,
    //as Draw may be walking the entries at this moment
    _removedWidgets.push_back(std::move(entry->_Widget));
    return true;
}

bool RetroFuturaGUI::Environment::SetPlacement(std::string_view name, const EnvironmentPlacement& placement)
{
    EnvironmentEntry* entry { findEntry(name) };

    if(!entry)
        return false;

    entry->_Placement = placement;
    placeWidget(*entry);
    return true;
}

const RetroFuturaGUI::EnvironmentPlacement* RetroFuturaGUI::Environment::GetPlacement(std::string_view name) const
{
    const EnvironmentEntry* entry { findEntry(name) };

    if(!entry)
        return nullptr;

    return &entry->_Placement;
}

void RetroFuturaGUI::Environment::ShowWidget(std::string_view name, const bool show)
{
    EnvironmentEntry* entry { findEntry(name) };

    if(!entry)
        return;

    entry->_Show = show;
}

bool RetroFuturaGUI::Environment::IsWidgetShown(std::string_view name) const
{
    const EnvironmentEntry* entry { findEntry(name) };

    if(!entry)
        return false;

    return entry->_Show;
}

bool RetroFuturaGUI::Environment::SetExtent(const Vector3& extent)
{
    if(0.0f >= extent._X || 0.0f >= extent._Y || 0.0f >= extent._Z)
        return false;

    _extent = extent;
    applyTransform();
    return true;
}

const RetroFuturaGUI::Vector3& RetroFuturaGUI::Environment::GetExtent() const
{
    return _extent;
}

void RetroFuturaGUI::Environment::SetFit(const EnvironmentFit fit)
{
    _fit = fit;
    applyTransform();
}

RetroFuturaGUI::EnvironmentFit RetroFuturaGUI::Environment::GetFit() const
{
    return _fit;
}

f32 RetroFuturaGUI::Environment::GetScale() const
{
    return _scale;
}

RetroFuturaGUI::Vector3 RetroFuturaGUI::Environment::ToWindow(const Vector3& point) const
{
    return _position + _orientation * (point * _scale);
}

void RetroFuturaGUI::Environment::EnableClipping(const bool enable)
{
    _clippingOn = enable;
}

bool RetroFuturaGUI::Environment::IsClippingEnabled() const
{
    return _clippingOn;
}

void RetroFuturaGUI::Environment::SetPerspective(const f32 viewingDistance)
{
    _hasOwnProjection = true;
    _viewingDistance = std::max(viewingDistance, 1.0f);
    applyPerspective();
}

f32 RetroFuturaGUI::Environment::GetPerspective() const
{
    if(!_hasOwnProjection || ProjectionMode::Perspective != _viewProjection.GetMode())
        return 0.0f;

    return _viewingDistance;
}

void RetroFuturaGUI::Environment::SetEyeOffset(const Vector3& offset)
{
    _eyeOffset = offset;

    if(!_hasOwnProjection || ProjectionMode::Perspective != _viewProjection.GetMode())
        return;

    applyPerspective();
}

const RetroFuturaGUI::Vector3& RetroFuturaGUI::Environment::GetEyeOffset() const
{
    return _eyeOffset;
}

void RetroFuturaGUI::Environment::SetWindowTilt(const f32 degrees, const f32 axisHeight)
{
    _windowTilt = degrees;
    _windowTiltHeight = axisHeight;
}

f32 RetroFuturaGUI::Environment::GetWindowTilt() const
{
    return _windowTilt;
}

RetroFuturaGUI::Matrix4 RetroFuturaGUI::Environment::getWindowTiltFrame() const
{
    if(0.0f == _windowTilt)
        return Matrix4();

    //A window leaning back sees the level room's up come toward it, so the room turns its top toward the viewer
    const Vector3 axisPoint { 0.0f, _windowTiltHeight, 0.0f };
    return Matrix4::Translation(axisPoint)
        * Matrix4::Rotation(Vector3(_windowTilt, 0.0f, 0.0f))
        * Matrix4::Translation(-axisPoint);
}

void RetroFuturaGUI::Environment::applyPerspective()
{
    //The far end stays where it lies at rest, so an eye coming closer still sees all of the room
    const f32 viewingDistance { std::max(_viewingDistance + _eyeOffset._Z, 1.0f) };
    _viewProjection.SetPerspective(viewingDistance, _position.GetXY() + _eyeOffset.GetXY(), _viewingDistance * _farDistanceFactor + _eyeOffset._Z);
}

void RetroFuturaGUI::Environment::SetOrthographic()
{
    _hasOwnProjection = true;
    _viewProjection.SetOrthographic();
}

bool RetroFuturaGUI::Environment::IsOrthographic() const
{
    return _hasOwnProjection && ProjectionMode::Orthographic == _viewProjection.GetMode();
}

void RetroFuturaGUI::Environment::FollowWindowProjection()
{
    _hasOwnProjection = false;
    followProjection();
}

void RetroFuturaGUI::Environment::ShowDebugBox(const bool show)
{
    _drawDebugBox = show;
}

bool RetroFuturaGUI::Environment::IsDebugBoxShown() const
{
    return _drawDebugBox;
}

void RetroFuturaGUI::Environment::Draw()
{
    followProjection();
    std::optional<Shader::ClipViewScope> clipView;
    std::optional<Shader::ClipScope> clip;

    if(_hasOwnProjection)
        clipView.emplace(_viewProjection); //what cuts around the Environment, such as its window, cuts as its own eye sees it

    if(_clippingOn)
        clip.emplace(Vector4(_position._X - _size._X * 0.5f, _position._Y - _size._Y * 0.5f, _size._X, _size._Y), _position._Z, _viewProjection); //its own box, tilted with it.

    //Under a perspective the window's layers lie a pixel apart, so a model reaching back would vanish behind the layers behind
    //this one. Those are drawn already, since containers draw back to front, so the widgets here only test against each other
    if(_hasOwnProjection)
        Shader::ClearDepth();

    {
        const Shader::FrameScope windowTilt { getWindowTiltFrame(), Shader::FrameComposition::Inside }; //inside the cut, which stays at the window.
        drawWidgets();

        if(_drawDebugBox)
            drawDebugBox();
    }

    //What draws next lies in front of the Environment, so the widgets here that reach toward the eye mustn't hide it
    if(_hasOwnProjection)
        Shader::ClearDepth();
}

void RetroFuturaGUI::Environment::drawWidgets()
{
    //By index, since a slot that runs while a widget draws, like a Video's, may attach another one
    for(uSize index { 0 }; index < _entries.size(); ++index)
    {
        IWidget* widget { _entries[index]._Widget.get() };

        if(!widget || !_entries[index]._Show)
            continue;

        widget->DrawAtOpacity();
    }
}

void RetroFuturaGUI::Environment::drawThrough(const Matrix4& camera)
{
    if(0.0f >= _scale)
        return;

    //The lists open in the world go into the view's picture too, apart from those the view's window waits to draw
    std::vector<IDropDown*> windowLists { IDropDown::takeShown() };
    _viewProjection._viewOverride = camera * getUnitsFromLayout();
    drawWidgets();
    IDropDown::DrawShown();
    _viewProjection._viewOverride.reset();
    IDropDown::restoreShown(std::move(windowLists));
}

void RetroFuturaGUI::Environment::interactThrough(const Matrix4& camera)
{
    if(0.0f >= _scale)
        return;

    const Shader::FrameScope frame { Matrix4(), Shader::FrameComposition::Instead }; //as the view draws them
    _viewProjection._viewOverride = camera * getUnitsFromLayout();
    interactWidgets();
    _viewProjection._viewOverride.reset();
}

RetroFuturaGUI::Matrix4 RetroFuturaGUI::Environment::getUnitsFromLayout() const
{
    return Matrix4::Scaling(Vector3(1.0f / _scale)) * Matrix4::Translation(-_position);
}

void RetroFuturaGUI::Environment::interact()
{
    followProjection(); //the widgets take the pointer through the projection they draw through

    //No slot of the removed widgets runs between frames
    _removedWidgets.clear();
    std::erase_if(_entries, [](const EnvironmentEntry& entry) { return !entry._Widget; });

    //Once a frame only, so hover and presses don't flip between two pointers. A held press stays where it began: here, or on
    //a view, which keeps it anywhere until it is let go. Otherwise through a view the pointer is over, if any
    const bool isPressHeld { PlatformBridge::Input::IsMouseButtonDown(PlatformBridge::MouseButton::Left) || PlatformBridge::Input::IsMouseButtonDown(PlatformBridge::MouseButton::Right) };

    if(!isPressHeld)
    {
        _heldView = nullptr;
        _isPressHeldInWindow = false;
    }

    //In the window the widgets take the pointer in the frame they draw in. A view passes it through its own camera instead
    if(_isPressHeldInWindow)
    {
        const Shader::FrameScope windowTilt { getWindowTiltFrame(), Shader::FrameComposition::Inside };
        interactWidgets();
        return;
    }

    const bool isHeldViewHere { _heldView && _views.end() != std::find(_views.begin(), _views.end(), _heldView) };

    if(isHeldViewHere && _heldView->interactWorld(true))
        return;

    _heldView = nullptr;

    for(EnvironmentView* view : _views)
    {
        if(!view || !view->interactWorld(false))
            continue;

        _heldView = isPressHeld ? view : nullptr;
        return;
    }

    _isPressHeldInWindow = isPressHeld;
    const Shader::FrameScope windowTilt { getWindowTiltFrame(), Shader::FrameComposition::Inside };
    interactWidgets();
}

void RetroFuturaGUI::Environment::interactWidgets()
{
    //By index, since a widget's slot may attach another one, which can move the entries
    for(uSize index { 0 }; index < _entries.size(); ++index)
    {
        IWidget* widget { _entries[index]._Widget.get() };

        if(!widget || !_entries[index]._Show)
            continue;

        widget->Interact();
    }
}

void RetroFuturaGUI::Environment::update()
{
    for(const EnvironmentEntry& entry : _entries)
    {
        if(!entry._Widget)
            continue;

        if(isPlacedEachFrame(*entry._Widget))
            placeWidget(entry);
    }

    //By index, since a widget's slot may attach another one, which can move the entries
    for(uSize index { 0 }; index < _entries.size(); ++index)
    {
        IWidget* widget { _entries[index]._Widget.get() };

        if(!widget)
            continue;

        widget->Update();
    }
}

void RetroFuturaGUI::Environment::applySize(const Vector3& size)
{
    IWidget::applySize(size);
    applyTransform();
}

void RetroFuturaGUI::Environment::applyPosition(const Vector3& position)
{
    IWidget::applyPosition(position);
    applyTransform();
}

void RetroFuturaGUI::Environment::applyRotation(const Vector3& rotation)
{
    IWidget::applyRotation(rotation);
    applyTransform();
}

RetroFuturaGUI::EnvironmentEntry* RetroFuturaGUI::Environment::findEntry(std::string_view name)
{
    return const_cast<EnvironmentEntry*>(std::as_const(*this).findEntry(name));
}

const RetroFuturaGUI::EnvironmentEntry* RetroFuturaGUI::Environment::findEntry(std::string_view name) const
{
    const auto entryIterator { std::ranges::find_if(_entries, [name](const EnvironmentEntry& entry) { return entry._Widget && name == entry._Widget->GetName(); }) };

    if(entryIterator == _entries.end())
        return nullptr;

    return &*entryIterator;
}

void RetroFuturaGUI::Environment::applyTransform()
{
    const f32
        widthScale { _size._X / (2.0f * _extent._X) },
        heightScale { _size._Y / (2.0f * _extent._Y) };

    switch(_fit)
    {
        case EnvironmentFit::Cover:
            _scale = std::max(widthScale, heightScale);
        break;
        case EnvironmentFit::KeepHeight:
            _scale = heightScale;
        break;
        case EnvironmentFit::KeepWidth:
            _scale = widthScale;
        break;
        case EnvironmentFit::Contain:
        default:
            _scale = std::min(widthScale, heightScale);
        break;
    }

    _orientation = Matrix4::Rotation(_rotation).GetMatrix3();

    for(const EnvironmentEntry& entry : _entries)
        placeWidget(entry);
}

void RetroFuturaGUI::Environment::placeWidget(const EnvironmentEntry& entry) const
{
    const Transitions::InstantScope instant { true }; //a container lays its widgets out at once, whatever transitions they have
    if(!entry._Widget)
        return;

    // Placed untilted with its own rotation only. The Environment's frame turns every widget around the box's center. Size
    // goes first, because some widgets lay out their parts from their size when they are moved!!
    const EnvironmentPlacement shown { getShownPlacement(entry) };
    entry._Widget->SetSize(shown._Size * _scale);
    entry._Widget->SetRotation(shown._Rotation);
    entry._Widget->SetPosition(_position + shown._Position * _scale);
}

RetroFuturaGUI::EnvironmentPlacement RetroFuturaGUI::Environment::getShownPlacement(const EnvironmentEntry& entry, const uSize depth) const
{
    EnvironmentPlacement shown { entry._Placement };

    if(!entry._Widget)
        return shown;

    //On the followed widget as it shows now, turned like it, the offset in its own frame.
    const WidgetFollow& follow { entry._Widget->GetFollow() };
    const EnvironmentEntry* followed { follow._Widget.empty() || 8 <= depth ? nullptr : findEntry(follow._Widget) };

    if(followed && followed != &entry)
    {
        const EnvironmentPlacement leader { getShownPlacement(*followed, depth + 1) };
        shown._Position = leader._Position + Matrix4::Rotation(leader._Rotation).GetMatrix3() * follow._Offset;
        shown._Rotation = leader._Rotation;
    }

    //Inside an Environment a Move's places are its units, absolute like the placement.
    const Motions& motions { entry._Widget->GetMotions() };
    shown._Size = motions.Apply(MotionKind::Scale, shown._Size, false);
    shown._Position = motions.Apply(MotionKind::Move, shown._Position, false);

    //Turned from where it shows toward what it looks at. Its own rotation inside, and its rotating motions on top
    if(isLooking(*entry._Widget))
        shown._Rotation = getLookingRotation(getLookDirection(entry, shown._Position, depth), entry._Placement._Rotation, entry._Widget->GetLookAtInversion());

    shown._Rotation = motions.ApplyRotation(shown._Rotation);
    return shown;
}

RetroFuturaGUI::Vector3 RetroFuturaGUI::Environment::getLookDirection(const EnvironmentEntry& entry, const Vector3& position, const uSize depth) const
{
    if(!entry._Widget)
        return Vector3(0.0f);

    const LookAtTarget& target { entry._Widget->GetLookAtTarget() };

    if(LookAtKind::Widget == target._Kind)
    {
        const EnvironmentEntry* looked { 8 <= depth ? nullptr : findEntry(target._Widget) };

        if(!looked || looked == &entry)
            return Vector3(0.0f);

        return getShownPlacement(*looked, depth + 1)._Position - position;
    }

    //The eye is known through the frame the widgets last drew in, so the direction to it is brought back into the untilted
    //layout they are placed in. If flat, the eye looks straight out of the screen
    const Matrix4 frame { getFrame() * getWindowTiltFrame() };
    const Vector3 drawn { (frame * Vector4(_position + position * _scale, 1.0f)).GetXYZ() };
    const Vector3 towardEye { _viewProjection.GetEyePosition() ? _viewProjection.GetTowardEye(drawn) : Vector3(0.0f, 0.0f, 1.0f) };
    return frame.GetMatrix3().GetInverse() * towardEye;
}

void RetroFuturaGUI::Environment::followProjection()
{
    if(!_hasOwnProjection)
    {
        _viewProjection = _projection;
        return;
    }

    const Vector2 resolution { _projection.GetResolution() };

    if(resolution != _viewProjection.GetResolution())
        _viewProjection.UpdateProjectionMatrix(resolution._X, resolution._Y);

    //Flat, nothing vanishes anywhere
    if(ProjectionMode::Perspective != _viewProjection.GetMode())
        return;

    applyPerspective(); //vanishing at its center wherever it moved
}

void RetroFuturaGUI::Environment::drawDebugBox()
{
    if(!_debugBox)
        return;

    _debugBox->SetPosition(_position); //untilted: the Environment's frame turns it
    _debugBox->SetSize(_extent.GetXY() * (2.0f * _scale));

    
    const bool depthTestWasEnabled { static_cast<bool>(glIsEnabled(GL_DEPTH_TEST)) };
    glDisable(GL_DEPTH_TEST); //Draw debug lines over everything
    _debugBox->Draw();

    if(depthTestWasEnabled)
        glEnable(GL_DEPTH_TEST);
}