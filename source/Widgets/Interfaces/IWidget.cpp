#include "IWidget.hpp"
#include "Math.hpp"
#include "Surface.hpp"
#include "Scene.hpp"
#include "EnvironmentView.hpp"
#include "PlatformBridge.hpp"
#include "IDropDown.hpp"
#include "Tooltip.hpp"
#include "ContextMenu.hpp"
#include "WidgetRegistry.hpp"
#include "IWidgetDecoration.hpp"
#include "WidgetText.hpp"
#include "StyledPart.hpp"
#include <algorithm>
#include "FillStyle.hpp"
#include "Background.hpp"
#include "Border.hpp"
#include "Window.hpp"
#include "Shader.hpp"
#include <algorithm>
#include <cmath>
#include <limits>
#include <memory>


RetroFuturaGUI::IWidget::IWidget(std::string_view name, Projection* projection, IHierarchyNode* parentWidget, const WidgetTypeID parentWidgetTypeID, Surface* parentWindow)
    : _name(name), _parentWidget(parentWidget), _parentWidgetTypeID(parentWidgetTypeID), _projection(*projection)
{
    _parentWindow = parentWindow;
    WidgetRegistry::add(this);
}

RetroFuturaGUI::IWidget::~IWidget()
{
    WidgetRegistry::remove(this);
}

void RetroFuturaGUI::IWidget::Connect_OnEnable(const typename Signal<>::Slot& slot, const bool async)
{
    if (async)
        _onEnableAsync.Connect(slot);
    else
        _onEnable.Connect(slot);
}

void RetroFuturaGUI::IWidget::Connect_OnDisable(const typename Signal<>::Slot& slot, const bool async)
{
    if (async)
        _onDisableAsync.Connect(slot);
    else
        _onDisable.Connect(slot);
}

void RetroFuturaGUI::IWidget::Disconnect_OnEnable(const typename Signal<>::Slot& slot)
{
    _onEnable.Disconnect(slot);
    _onEnableAsync.Disconnect(slot);
}

void RetroFuturaGUI::IWidget::Disconnect_OnDisable(const typename Signal<>::Slot& slot)
{
    _onDisable.Disconnect(slot);
    _onDisableAsync.Disconnect(slot);
}

void RetroFuturaGUI::IWidget::SetSize(const Vector3& size)
{
    _isSizeSet = true;
    resize(size);
}

void RetroFuturaGUI::IWidget::resize(const Vector3& size)
{
    const Transition transition { Transitions::Resolve(_transitionSettings, TransitionProperty::Size) };

    //Before the first frame, without a transition, inside an InstantScope (a container laying the widget out) or with nothing to move, it applies at once, as a plain setter would
    if(!_hasUpdated || 0 >= transition._Duration.count() || (!_isResizing && size == _size))
    {
        _isResizing = false;
        _sizeTransition.Jump(size);
        const Transitions::InstantScope instant { true };
        applySize(size);
        return;
    }

    if(!_isResizing)
        _sizeTransition.Jump(_size); //from where it is now

    _sizeTransition.Set(size, transition);
    _isResizing = true;
}

RetroFuturaGUI::Vector3 RetroFuturaGUI::IWidget::GetSize() const
{
    return _size;
}

void RetroFuturaGUI::IWidget::SetPosition(const Vector3& position)
{
    const Transition transition { Transitions::Resolve(_transitionSettings, TransitionProperty::Position) };

    if(!_hasUpdated || 0 >= transition._Duration.count() || (!_isMoving && position == _position))
    {
        _isMoving = false;
        _positionTransition.Jump(position);
        const Transitions::InstantScope instant { true };
        applyPosition(position);
        return;
    }

    if(!_isMoving)
        _positionTransition.Jump(_position);

    _positionTransition.Set(position, transition);
    _isMoving = true;
}

RetroFuturaGUI::Vector3 RetroFuturaGUI::IWidget::GetPosition() const
{
    return _position;
}

void RetroFuturaGUI::IWidget::SetRotation(const Vector3& rotation)
{
    const Transition transition { Transitions::Resolve(_transitionSettings, TransitionProperty::Rotation) };

    if(!_hasUpdated || 0 >= transition._Duration.count() || (!_isTurning && rotation == _rotation))
    {
        _isTurning = false;
        _rotationTransition.Jump(rotation);
        const Transitions::InstantScope instant { true };
        applyRotation(rotation);
        return;
    }

    if(!_isTurning)
        _rotationTransition.Jump(_rotation);

    _rotationTransition.Set(rotation, transition);
    _isTurning = true;
}

void RetroFuturaGUI::IWidget::applySize(const Vector3& size)
{
    _size = size;
}

void RetroFuturaGUI::IWidget::applyPosition(const Vector3& position)
{
    _position = position;
}

void RetroFuturaGUI::IWidget::applyRotation(const Vector3& rotation)
{
    _rotation = rotation;
}

void RetroFuturaGUI::IWidget::updateGeometry()
{
    //Each value is read before the InstantScope, inside which it would read as arrived
    if(_isResizing)
    {
        const Vector3 size { _sizeTransition.Get() };
        _isResizing = _sizeTransition.IsRunning();
        const Transitions::InstantScope instant { true };
        applySize(size);
    }

    if(_isMoving)
    {
        const Vector3 position { _positionTransition.Get() };
        _isMoving = _positionTransition.IsRunning();
        const Transitions::InstantScope instant { true };
        applyPosition(position);
    }

    if(_isTurning)
    {
        const Vector3 rotation { _rotationTransition.Get() };
        _isTurning = _rotationTransition.IsRunning();
        const Transitions::InstantScope instant { true };
        applyRotation(rotation);
    }

    if(_isFading)
    {
        _opacity = _opacityTransition.Get();
        _isFading = _opacityTransition.IsRunning();
    }
}

void RetroFuturaGUI::IWidget::DrawAtOpacity()
{
    if(0.0f >= _opacity)
        return; //nothing of it would show

    followStyleScope(); //a widget made after this frame's Update draws with its scope from the start
    const Shader::OpacityScope opacity { _opacity };
    const Shader::FrameScope frame { getTilt(), Shader::FrameComposition::Inside };
    _frame = Shader::GetDrawFrame();
    Draw();
}

RetroFuturaGUI::Matrix4 RetroFuturaGUI::IWidget::getTilt() const
{
    if(Vector3() == _rotation)
        return Matrix4();

    // Turned around the center in the same Z * Y * X order every element composes its own rotation in
    return Matrix4::Translation(_position) * Matrix4::Rotation(_rotation) * Matrix4::Translation(-_position);
}

std::optional<RetroFuturaGUI::Vector2> RetroFuturaGUI::IWidget::toLayoutPoint(const Vector2& windowPoint, const Matrix4& frame) const
{
    const auto [rayStart, rayEnd] { toLayoutRay(windowPoint, frame) };

    if(std::abs(rayEnd._Z - rayStart._Z) < 1e-6f)
        return std::nullopt; //the layout's plane is edge-on to the view

    // Where the ray meets the layout's plane at the widget's depth
    const f32 along { (_position._Z - rayStart._Z) / (rayEnd._Z - rayStart._Z) };
    return (rayStart + (rayEnd - rayStart) * along).GetXY();
}

std::optional<RetroFuturaGUI::Vector2> RetroFuturaGUI::IWidget::toOwnLayoutPoint(const Vector2& windowPoint) const
{
    return toLayoutPoint(windowPoint, _frame);
}

std::pair<RetroFuturaGUI::Vector3, RetroFuturaGUI::Vector3> RetroFuturaGUI::IWidget::toOwnLayoutRay(const Vector2& windowPoint) const
{
    return toLayoutRay(windowPoint, _frame);
}

std::pair<RetroFuturaGUI::Vector3, RetroFuturaGUI::Vector3> RetroFuturaGUI::IWidget::toLayoutRay(const Vector2& windowPoint, const Matrix4& frame) const
{
    // The view through the window point from the near to the far end of the view-span. Taken back into the untilted layout
    const Vector2 resolution { Vector2::Maximum(_projection.GetResolution(), Vector2(1.0f)) };
    const Vector2 clip { windowPoint / resolution * 2.0f - 1.0f };
    const Matrix4 toLayout { (_projection.GetProjectionMatrix() * frame).GetInverse() };
    const Vector4
        nearPoint { toLayout * Vector4(clip, -1.0f, 1.0f) },
        farPoint { toLayout * Vector4(clip, 1.0f, 1.0f) };
    return { nearPoint.GetXYZ() / nearPoint._W, farPoint.GetXYZ() / farPoint._W };
}

void RetroFuturaGUI::IWidget::SetOpacity(const f32 opacity)
{
    const f32 target { std::clamp(opacity, 0.0f, 1.0f) };
    const Transition transition { Transitions::Resolve(_transitionSettings, TransitionProperty::Opacity) };

    if(!_hasUpdated || 0 >= transition._Duration.count())
    {
        _isFading = false;
        _opacityTransition.Jump(target);
        _opacity = target;
        return;
    }

    if(!_isFading)
        _opacityTransition.Jump(_opacity); //from where it is now

    _opacityTransition.Set(target, transition);
    _isFading = true;
}

f32 RetroFuturaGUI::IWidget::GetOpacity() const
{
    return _opacity;
}

RetroFuturaGUI::Vector3 RetroFuturaGUI::IWidget::GetRotation() const
{
    return _rotation;
}

void RetroFuturaGUI::IWidget::RotateX(const MotionRun& run)
{
    _motions.Add(MotionKind::Rotate, MotionAxis::X, run);
}

void RetroFuturaGUI::IWidget::RotateX(const MotionRun& run, const ColorState state)
{
    _motions.Add(MotionKind::Rotate, MotionAxis::X, run, state);
}

void RetroFuturaGUI::IWidget::RotateY(const MotionRun& run)
{
    _motions.Add(MotionKind::Rotate, MotionAxis::Y, run);
}

void RetroFuturaGUI::IWidget::RotateY(const MotionRun& run, const ColorState state)
{
    _motions.Add(MotionKind::Rotate, MotionAxis::Y, run, state);
}

void RetroFuturaGUI::IWidget::RotateZ(const MotionRun& run)
{
    _motions.Add(MotionKind::Rotate, MotionAxis::Z, run);
}

void RetroFuturaGUI::IWidget::RotateZ(const MotionRun& run, const ColorState state)
{
    _motions.Add(MotionKind::Rotate, MotionAxis::Z, run, state);
}

void RetroFuturaGUI::IWidget::ScaleX(const MotionRun& run)
{
    _motions.Add(MotionKind::Scale, MotionAxis::X, run);
}

void RetroFuturaGUI::IWidget::ScaleX(const MotionRun& run, const ColorState state)
{
    _motions.Add(MotionKind::Scale, MotionAxis::X, run, state);
}

void RetroFuturaGUI::IWidget::ScaleY(const MotionRun& run)
{
    _motions.Add(MotionKind::Scale, MotionAxis::Y, run);
}

void RetroFuturaGUI::IWidget::ScaleY(const MotionRun& run, const ColorState state)
{
    _motions.Add(MotionKind::Scale, MotionAxis::Y, run, state);
}

void RetroFuturaGUI::IWidget::ScaleZ(const MotionRun& run)
{
    _motions.Add(MotionKind::Scale, MotionAxis::Z, run);
}

void RetroFuturaGUI::IWidget::ScaleZ(const MotionRun& run, const ColorState state)
{
    _motions.Add(MotionKind::Scale, MotionAxis::Z, run, state);
}

void RetroFuturaGUI::IWidget::MoveX(const MotionRun& run)
{
    _motions.Add(MotionKind::Move, MotionAxis::X, run);
}

void RetroFuturaGUI::IWidget::MoveX(const MotionRun& run, const ColorState state)
{
    _motions.Add(MotionKind::Move, MotionAxis::X, run, state);
}

void RetroFuturaGUI::IWidget::MoveY(const MotionRun& run)
{
    _motions.Add(MotionKind::Move, MotionAxis::Y, run);
}

void RetroFuturaGUI::IWidget::MoveY(const MotionRun& run, const ColorState state)
{
    _motions.Add(MotionKind::Move, MotionAxis::Y, run, state);
}

void RetroFuturaGUI::IWidget::MoveZ(const MotionRun& run)
{
    _motions.Add(MotionKind::Move, MotionAxis::Z, run);
}

void RetroFuturaGUI::IWidget::MoveZ(const MotionRun& run, const ColorState state)
{
    _motions.Add(MotionKind::Move, MotionAxis::Z, run, state);
}

void RetroFuturaGUI::IWidget::ClearMotions()
{
    _motions.Clear();

    //Back to the placement as it was given; an Environment places its widgets anew each frame.
    const Transitions::InstantScope instant { true };
    applySize(_sizeTransition.GetTarget());
    applyRotation(_rotationTransition.GetTarget());
    applyPosition(_positionTransition.GetTarget());
}

void RetroFuturaGUI::IWidget::StopMotions()
{
    _motions.Pause();
}

void RetroFuturaGUI::IWidget::StartMotions()
{
    _motions.Resume();
}

void RetroFuturaGUI::IWidget::SetMotionsStopped(const bool stopped)
{
    if(stopped)
    {
        _motions.Pause();
        return;
    }

    _motions.Resume();
}

bool RetroFuturaGUI::IWidget::AreMotionsStopped() const
{
    return _motions.IsPaused();
}

const RetroFuturaGUI::Motions& RetroFuturaGUI::IWidget::GetMotions() const
{
    return _motions;
}

void RetroFuturaGUI::IWidget::Follow(const WidgetFollow& follow)
{
    _follow = follow;
}

const RetroFuturaGUI::WidgetFollow& RetroFuturaGUI::IWidget::GetFollow() const
{
    return _follow;
}

void RetroFuturaGUI::IWidget::LookAt(const LookAtTarget& target, const LookAtInversionMask inversion)
{
    _lookAtTarget = target;
    _lookAtInversion = inversion;
}

const RetroFuturaGUI::LookAtTarget& RetroFuturaGUI::IWidget::GetLookAtTarget() const
{
    return _lookAtTarget;
}

RetroFuturaGUI::LookAtInversionMask RetroFuturaGUI::IWidget::GetLookAtInversion() const
{
    return _lookAtInversion;
}

bool RetroFuturaGUI::IWidget::isPlacedEachFrame(const IWidget& widget)
{
    return !widget._motions.IsEmpty() || !widget._follow._Widget.empty() || isLooking(widget);
}

bool RetroFuturaGUI::IWidget::isLooking(const IWidget& widget)
{
    return LookAtKind::Camera == widget._lookAtTarget._Kind || !widget._lookAtTarget._Widget.empty();
}

RetroFuturaGUI::Vector3 RetroFuturaGUI::IWidget::getLookingRotation(const Vector3& direction, const Vector3& ownRotation, const LookAtInversionMask inversion)
{
    if(1e-6f >= direction.GetLength())
        return ownRotation;

    const Vector3 looked
    {
        HasLookAtInversion(inversion, LookAtInversionMask::X) ? -direction._X : direction._X,
        HasLookAtInversion(inversion, LookAtInversionMask::Y) ? -direction._Y : direction._Y,
        HasLookAtInversion(inversion, LookAtInversionMask::Z) ? -direction._Z : direction._Z
    };

    //Turned around Y toward it, then tipped around X, so +z points along it and no roll keeps it upright
    const f32
        yaw { std::atan2(looked._X, looked._Z) },
        pitch { -std::atan2(looked._Y, Vector2(looked._X, looked._Z).GetLength()) };

    //Its own rotation inside, in the same Z * Y * X order getTilt turns it in, and read back the same way
    return (Matrix4::Rotation(Math::RadiansToDegrees(Vector3(pitch, yaw, 0.0f))) * Matrix4::Rotation(ownRotation)).GetRotation();
}

void RetroFuturaGUI::IWidget::applyMotions()
{
    if(_motions.IsEmpty())
        return;

    if(WidgetTypeID::Environment == _parentWidgetTypeID || WidgetTypeID::Node == _parentWidgetTypeID || WidgetTypeID::Carousel == _parentWidgetTypeID || WidgetTypeID::GraphHolder == _parentWidgetTypeID)
        return;

    //On top of what the widget was given, the transitions' targets, which motions never change. A Move counts from there.
    const Transitions::InstantScope instant { true };

    if(_motions.Has(MotionKind::Scale))
        applySize(_motions.Apply(MotionKind::Scale, _sizeTransition.GetTarget(), false));

    if(_motions.Has(MotionKind::Rotate))
        applyRotation(_motions.ApplyRotation(_rotationTransition.GetTarget()));

    if(_motions.Has(MotionKind::Move))
        applyPosition(_motions.Apply(MotionKind::Move, _positionTransition.GetTarget(), true));
}

const std::string& RetroFuturaGUI::IWidget::GetName() const
{
    return _name;
}

const RetroFuturaGUI::IHierarchyNode* RetroFuturaGUI::IWidget::GetParent() const
{
    return _parentWidget;
}

void RetroFuturaGUI::IWidget::SetName(std::string_view name)
{
    _name = name;
    WidgetRegistry::markChanged(); //this path changed, and with it those of everything inside
}

u32 RetroFuturaGUI::IWidget::GetPathHash() const
{
    return WidgetRegistry::getPathHash(*this);
}

RetroFuturaGUI::WidgetTypeID RetroFuturaGUI::IWidget::GetWidgetTypeID() const
{
    return _widgetTypeID;
}

RetroFuturaGUI::Surface* RetroFuturaGUI::IWidget::GetParentWindow() const
{
    return _parentWindow;
}

void RetroFuturaGUI::IWidget::SetEnabled(const bool enable, const bool emitSignal)
{
    _isOwnEnabled = enable;
    const Scene* scene { findScene() };
    applyEnabled(enable && (!scene || scene->IsEnabled()), emitSignal);
}

void RetroFuturaGUI::IWidget::followSceneEnabled()
{
    const Scene* scene { findScene() };

    if(!scene)
        return;

    const bool enabled { _isOwnEnabled && scene->IsEnabled() };

    if(enabled == _isEnabledFlag)
        return;

    applyEnabled(enabled, scene->IsEnabledSignalEmitted());
}

void RetroFuturaGUI::IWidget::applyEnabled(const bool enabled, const bool emitSignal)
{
    const bool changed { enabled != _isEnabledFlag };
    _isEnabledFlag = enabled;

    if(emitSignal && _isEnabledFlag)
    {
        _onEnableAsync.EmitAsync();
        _onEnable.Emit();
    }
    else if(emitSignal)
    {
        _onDisableAsync.EmitAsync();
        _onDisable.Emit();
    }

    setColors(getRestingColorState());

    if(changed)
        enabledChanged();
}

void RetroFuturaGUI::IWidget::setColors(const ColorState state)
{
    _colorState = state;
    _motions.FollowState(state);
    applyColors(state);
}

const RetroFuturaGUI::Scene* RetroFuturaGUI::IWidget::findScene() const
{
    for(const IHierarchyNode* node { _parentWidget }; node; node = node->GetParent())
    {
        const Scene* scene { dynamic_cast<const Scene*>(node) };

        if(scene)
            return scene;
    }

    return nullptr;
}

RetroFuturaGUI::ColorState RetroFuturaGUI::IWidget::getRestingColorState() const
{
    return _isEnabledFlag ? ColorState::Enabled : ColorState::Disabled;
}

bool RetroFuturaGUI::IWidget::IsEnabled() const
{
    return _isEnabledFlag;
}

void RetroFuturaGUI::IWidget::SetInvalid(const bool isInvalid)
{
    if(isInvalid == _isInvalidFlag)
        return;

    _isInvalidFlag = isInvalid;

    //Each part decides for itself. Only a part with Invalid colors shows them
    for(IWidgetDecoration* part : { _styledBackground, _styledBorder })
    {
        if(part)
            part->setInvalid(isInvalid);
    }

    if(_styledText)
        _styledText->setInvalid(isInvalid);

    for(IWidgetDecoration* part : _styledSubParts)
        part->setInvalid(isInvalid);

    for(WidgetText* text : _styledSubTexts)
        text->setInvalid(isInvalid);
}

bool RetroFuturaGUI::IWidget::IsInvalid() const
{
    return _isInvalidFlag;
}

void RetroFuturaGUI::IWidget::SetSelectable(const bool selectable)
{
    _isSelectableFlag = selectable;
}

bool RetroFuturaGUI::IWidget::IsSelectable() const
{
    return _isSelectableFlag;
}

bool RetroFuturaGUI::IWidget::isSelected() const
{
    return Window::isSelectionShownOn(*this);
}

bool RetroFuturaGUI::IWidget::isSelectionInside(const IWidget& widget)
{
    return Window::isSelectionShownInside(widget);
}

RetroFuturaGUI::IWidget* RetroFuturaGUI::IWidget::findSelectableIn(IWidget* widget)
{
    if(!widget)
        return nullptr;

    if(widget->_isSelectableFlag && widget->IsEnabled())
        return widget;

    return widget->findSelectableChild();
}

RetroFuturaGUI::SelectionPress RetroFuturaGUI::IWidget::readSelectionPress() const
{
    return Window::readSelectionPress(*this);
}

RetroFuturaGUI::Vector2 RetroFuturaGUI::IWidget::readSelectionMotion() const
{
    return Window::readSelectionMotion(*this);
}

RetroFuturaGUI::Vector4 RetroFuturaGUI::IWidget::getSelectionArea() const
{
    const Vector2 size { getShapeSize() };
    return Vector4(_position.GetXY() - size * 0.5f, size);
}

void RetroFuturaGUI::IWidget::offerForSelection()
{
    if(!_isSelectableFlag || !IsEnabled())
        return;

    for(IWidget* container { dynamic_cast<IWidget*>(_parentWidget) }; container; container = dynamic_cast<IWidget*>(container->_parentWidget))
        if(container->keepSelectionCandidate(*this))
            return;

    const std::optional<SelectionArea> area { getWindowArea() };

    if(!area)
        return;

    //The innermost prefab around it which stands in for it when it is the only one to select in there
    const IWidget* prefab { nullptr };

    for(const IHierarchyNode* ancestor { _parentWidget }; ancestor && !prefab; ancestor = ancestor->GetParent())
    {
        const IWidget* widget { dynamic_cast<const IWidget*>(ancestor) };

        if(widget && WidgetTypeID::Prefab == widget->_widgetTypeID)
            prefab = widget;
    }

    const std::optional<SelectionArea> prefabArea { prefab ? prefab->getWindowArea() : std::nullopt };
    const SelectionView view { findSelectionView(*area) };
    Window::addSelectionCandidate(*this, findScene(), view.Clip(*area), prefabArea ? prefab : nullptr, view.Clip(prefabArea.value_or(*area)), view);
}

RetroFuturaGUI::SelectionView RetroFuturaGUI::IWidget::findSelectionView(const SelectionArea& area) const
{
    SelectionView view {};
    const Vector2 center { (area._Min + area._Max) * 0.5f };
    const IWidget* child { this };

    for(const IHierarchyNode* ancestor { _parentWidget }; ancestor; ancestor = ancestor->GetParent())
    {
        const IWidget* container { dynamic_cast<const IWidget*>(ancestor) };

        if(!container)
            continue;

        view._IsCovered = view._IsCovered || container->isChildCoveredAt(*child, center);
        child = container;

        if(WidgetTypeID::ScrollView != container->_widgetTypeID)
            continue;

        if(!view._Innermost)
            view._Innermost = container;

        const std::optional<SelectionArea> shown { container->getWindowArea() };

        if(!shown)
            continue;

        const bool isShown { area._Min._X < shown->_Max._X && area._Max._X > shown->_Min._X && area._Min._Y < shown->_Max._Y && area._Max._Y > shown->_Min._Y };

        if(!isShown)
            view._HiddenBy = container;

        view._Clip = SelectionArea { ._Min = Vector2::Maximum(view._Clip._Min, shown->_Min), ._Max = Vector2::Minimum(view._Clip._Max, shown->_Max) };
    }

    return view;
}

std::optional<RetroFuturaGUI::SelectionArea> RetroFuturaGUI::IWidget::getWindowArea() const
{
    //Its corners as the window shows them, through the frame it is drawn in, tilt and perspective included
    const Matrix4 toClip { _projection.GetProjectionMatrix() * _frame };
    const Vector4 area { getSelectionArea() };
    const Vector2
        resolution { _projection.GetResolution() },
        lower { area._X, area._Y },
        upper { area._X + area._Z, area._Y + area._W };
    Vector2
        windowMin { std::numeric_limits<f32>::max() },
        windowMax { std::numeric_limits<f32>::lowest() };

    for(const Vector2& corner : { lower, Vector2(upper._X, lower._Y), Vector2(lower._X, upper._Y), upper })
    {
        const Vector4 clip { toClip * Vector4(corner, _position._Z, 1.0f) };

        if(0.0f >= clip._W)
            return std::nullopt; //behind the eye

        const Vector2 windowPoint { (clip.GetXY() / clip._W * 0.5f + 0.5f) * resolution };
        windowMin = Vector2::Minimum(windowMin, windowPoint);
        windowMax = Vector2::Maximum(windowMax, windowPoint);
    }

    return SelectionArea { ._Min = windowMin, ._Max = windowMax };
}

bool RetroFuturaGUI::IWidget::isPointInsideRect(const Vector2& point, const Vector3& size, const Vector3& position, const Vector3& rotation) const
{
    // The point is in the widget's untilted layout (readPointer), so only a part's own turn within it applies here
    const Vector2 translatedPoint { point - position.GetXY() };
    const f32 radians { Math::DegreesToRadians(-rotation._Z) };
    const Vector2 rotatedPoint
    {
        translatedPoint._X * std::cos(radians) - translatedPoint._Y * std::sin(radians),
        translatedPoint._X * std::sin(radians) + translatedPoint._Y * std::cos(radians)
    };
    return rotatedPoint._X >= -size._X * 0.5f &&
           rotatedPoint._X <= size._X * 0.5f &&
           rotatedPoint._Y >= -size._Y * 0.5f &&
           rotatedPoint._Y <= size._Y * 0.5f;
}

bool RetroFuturaGUI::IWidget::isPointInside(const Vector2& point) const
{
    //A skewed shape leans its top to the right, so the point slides back along the lean, into the rectangle before the skew
    const f32 lean { std::tan(Math::DegreesToRadians(getShapeSkew())) * (point._Y - _position._Y) };
    return isPointInsideRect(Vector2(point._X - lean, point._Y), Vector3(getShapeSize(), 0.0f), _position, Vector3()); //the widget's own rotation is in its frame
}

RetroFuturaGUI::Vector2 RetroFuturaGUI::IWidget::getShapeSize() const
{
    return _size.GetXY();
}

f32 RetroFuturaGUI::IWidget::getShapeSkew() const
{
    return 0.0f;
}

RetroFuturaGUI::PointerState RetroFuturaGUI::IWidget::readPointer() const
{
    const std::optional<EnvironmentView::ViewPointer>& viewPointer { EnvironmentView::getViewPointer() };

    if(viewPointer && isInside(viewPointer->_World))
        return readPointerThroughView(viewPointer->_WindowPoint, viewPointer->_World);

    PointerState pointer {};

    //A window turned in a tab reads the cursor through its host, since its native window can't turn with the content
    if(!Window::readTurnedTabPointer(_parentWindow, pointer))
    {
        i32
            mouseX { 0 },
            mouseY { 0 };

        pointer._HasPosition = nullptr != _parentWindow && _parentWindow->GetMousePosition(mouseX, mouseY);

        // PlatformBridge reports native, top-down window coordinates; the library's world space runs bottom-up
        pointer._WindowPosition = Vector2(static_cast<f32>(mouseX), _projection.GetResolution()._Y - static_cast<f32>(mouseY));
    }

    // The widget sees the point where the pointer meets its untilted layout. For an untilted widget in an orthographic view, it's the same point
    //While the keys or a controller are in the foreground the selection shows instead, and the pointer hovers nothing
    const std::optional<Vector2> layoutPoint { toOwnLayoutPoint(pointer._WindowPosition) };
    pointer._HasPosition = pointer._HasPosition && layoutPoint.has_value() && !Window::isPointerHidden();
    pointer._Position = layoutPoint.value_or(pointer._WindowPosition);
    pointer._LeftButtonPressed = PlatformBridge::Input::IsMouseButtonDown(PlatformBridge::MouseButton::Left);
    pointer._RightButtonPressed = PlatformBridge::Input::IsMouseButtonDown(PlatformBridge::MouseButton::Right);
    Window::ReadWheel(_parentWindow, pointer);

    filterThroughAncestors(_parentWidget, this, pointer, nullptr);
    IDropDown::CaptureUnderOpenList(this, _parentWindow, pointer);
    return pointer;
}

void RetroFuturaGUI::IWidget::requestCursorIcon(const PlatformBridge::CursorIcon icon) const
{
    Window::RequestCursorIcon(_parentWindow, icon);
}

RetroFuturaGUI::PointerState RetroFuturaGUI::IWidget::readPointerThroughView(const Vector2& windowPoint, const IHierarchyNode* world) const
{
    PointerState pointer {};
    pointer._WindowPosition = windowPoint;
    const std::optional<Vector2> layoutPoint { toOwnLayoutPoint(windowPoint) }; //through the projection the camera stands in for
    pointer._HasPosition = layoutPoint.has_value() && !Window::isPointerHidden();
    pointer._Position = layoutPoint.value_or(windowPoint);
    pointer._LeftButtonPressed = PlatformBridge::Input::IsMouseButtonDown(PlatformBridge::MouseButton::Left);
    pointer._RightButtonPressed = PlatformBridge::Input::IsMouseButtonDown(PlatformBridge::MouseButton::Right);
    Window::ReadWheel(_parentWindow, pointer); //the view's window's wheel

    filterThroughAncestors(_parentWidget, this, pointer, world);
    IDropDown::CaptureUnderOpenList(this, _parentWindow, pointer);
    return pointer;
}

bool RetroFuturaGUI::IWidget::isInside(const IHierarchyNode* node) const
{
    for(const IHierarchyNode* ancestor { _parentWidget }; ancestor; ancestor = ancestor->GetParent())
    {
        if(ancestor == node)
            return true;
    }

    return false;
}

void RetroFuturaGUI::IWidget::filterThroughAncestors(const IHierarchyNode* node, const IHierarchyNode* reader, PointerState& pointer, const IHierarchyNode* top)
{
    if(!node)
        return;

    if(node != top)
        filterThroughAncestors(node->GetParent(), reader, pointer, top);

    const IPointerFilter* filter { dynamic_cast<const IPointerFilter*>(node) };

    if(!filter)
        return;

    filter->FilterPointer(pointer, reader);
}

void RetroFuturaGUI::IWidget::SetTooltipText(std::string_view text)
{
    if(!_tooltip)
        _tooltip = std::make_unique<Tooltip>(&_projection, this);

    if(!_tooltip)
        return;

    _tooltip->GetText().SetString(text, false);
}

std::string_view RetroFuturaGUI::IWidget::GetTooltipText() const
{
    if(!_tooltip)
        return {};

    return _tooltip->GetText().GetString();
}

void RetroFuturaGUI::IWidget::ShowTooltip(const bool show)
{
    _enableTooltip = show;
}

bool RetroFuturaGUI::IWidget::IsTooltipShown() const
{
    return _enableTooltip;
}

RetroFuturaGUI::Tooltip* RetroFuturaGUI::IWidget::GetTooltip() const
{
    return _tooltip.get();
}

void RetroFuturaGUI::IWidget::Interact()
{
    followSceneEnabled(); //before the input, so a widget in a scene disabled this frame takes none
    const Shader::FrameScope frame { getTilt(), Shader::FrameComposition::Inside };
    _frame = Shader::GetDrawFrame();
    offerForSelection(); //where this frame shows it, so the next frame's directions choose among what can be seen
    updateTooltip();
    interact();
}

void RetroFuturaGUI::IWidget::Update()
{
    followSceneEnabled(); //hidden widgets don't interact, so they follow here
    followStyleScope();
    followFlavors(); //before the first frame counts, so flavors taken at the start show at once.
    _hasUpdated = true;
    updateGeometry();
    applyMotions();
    updateBorderGap();
    update();
}

void RetroFuturaGUI::IWidget::updateTooltip()
{
    if(_enableTooltip && _tooltip)
        _tooltip->Update();

    updateContextMenu();
}

void RetroFuturaGUI::IWidget::AddContextMenuItem(std::string_view itemName, std::string_view node, std::string_view imagePath, std::string_view text, std::string_view note)
{
    if(!_contextMenu)
        _contextMenu = std::make_unique<ContextMenu>(&_projection, this);

    if(!_contextMenu)
        return;

    _contextMenu->AddItem(itemName, node, imagePath, text, note);
}

void RetroFuturaGUI::IWidget::AddContextMenuNode(std::string_view newNodeName, std::string_view node)
{
    if(!_contextMenu)
        _contextMenu = std::make_unique<ContextMenu>(&_projection, this);

    if(!_contextMenu)
        return;

    _contextMenu->AddNode(newNodeName, node);
}

void RetroFuturaGUI::IWidget::SetTransition(const TransitionProperty properties, const Transition& transition)
{
    Transitions::Override(_ownTransitions, properties, transition);
    resolveTransitions();
}

void RetroFuturaGUI::IWidget::ResetTransition(const TransitionProperty properties)
{
    Transitions::Reset(_ownTransitions, properties);
    resolveTransitions();
}

RetroFuturaGUI::Transition RetroFuturaGUI::IWidget::GetTransition(const TransitionProperty property) const
{
    return Transitions::Resolve(_transitionSettings, property);
}

void RetroFuturaGUI::IWidget::useTransitions(std::initializer_list<FillStyle*> elements)
{
    for(FillStyle* element : elements)
    {
        if(!element)
            continue;

        element->SetTransitionSettings(&_transitionSettings);
    }
}

RetroFuturaGUI::ContextMenu* RetroFuturaGUI::IWidget::GetContextMenu() const
{
    return _contextMenu.get();
}

void RetroFuturaGUI::IWidget::updateContextMenu()
{
    if(!_contextMenu)
        return;

    _contextMenu->Update();
}

void RetroFuturaGUI::IWidget::SetBorderGap(const Vector4& gap)
{
    _ownBorderGap = gap;
    _borderGap = gap;
    _hasBorderGap = true;
    setBackgroundInset(true);
    updateBorderInwardGlow();
}

void RetroFuturaGUI::IWidget::ResetBorderGap()
{
    _ownBorderGap.reset();
    resolveBorderGap();
}

const RetroFuturaGUI::Vector4& RetroFuturaGUI::IWidget::GetBorderGap() const
{
    return _borderGap;
}

RetroFuturaGUI::StyleKey RetroFuturaGUI::IWidget::styleKey()
{
    return StyleKey {};
}

void RetroFuturaGUI::IWidget::useFlavors(IWidgetDecoration* background, IWidgetDecoration* border, WidgetText* text)
{
    composeFlavors(); //the widget's constructor has set its type by now, so its parts start with its scope's entries.
    _styledBackground = background;
    _styledBorder = border;
    _styledText = text;

    if(_styledBackground)
        _styledBackground->setStyleSource(&_flavorHashes, StylePart::Background);

    if(_styledBorder)
        _styledBorder->setStyleSource(&_flavorHashes, StylePart::Border);

    if(_styledText)
        _styledText->setStyleSource(&_flavorHashes, StylePart::Text);
}

void RetroFuturaGUI::IWidget::useSubPartFlavors(IWidgetDecoration& part, const StylePart stylePart)
{
    _styledSubParts.push_back(&part);
    part.setStyleSource(&_flavorHashes, stylePart);
}

void RetroFuturaGUI::IWidget::useSubPartFlavors(WidgetText& text, const StylePart stylePart)
{
    _styledSubTexts.push_back(&text);
    text.setStyleSource(&_flavorHashes, stylePart);
}

void RetroFuturaGUI::IWidget::useSubPartFlavors(IStyledPart& part, const StylePart stylePart)
{
    _styledOtherParts.push_back(&part);
    part.setStyleSource(&_flavorHashes, stylePart);
}

void RetroFuturaGUI::IWidget::AddFlavor(std::string_view name)
{
    if(HasFlavor(name))
        return;

    _flavorNames.emplace_back(name);
    composeFlavors();
    restyleParts();
}

void RetroFuturaGUI::IWidget::RemoveFlavor(std::string_view name)
{
    const u32 removedHash { StylingManager::GetFlavorHash(name) };
    const auto found { std::ranges::find_if(_flavorNames, [removedHash](const std::string& flavor) { return StylingManager::GetFlavorHash(flavor) == removedHash; }) };

    if(_flavorNames.end() == found)
        return;

    _flavorNames.erase(found);
    composeFlavors();
    restyleParts();
}

bool RetroFuturaGUI::IWidget::HasFlavor(std::string_view name) const
{
    const u32 hash { StylingManager::GetFlavorHash(name) };
    return std::ranges::any_of(_flavorNames, [hash](const std::string& flavor) { return StylingManager::GetFlavorHash(flavor) == hash; });
}

const std::vector<std::string>& RetroFuturaGUI::IWidget::GetFlavors() const
{
    return _flavorNames;
}

void RetroFuturaGUI::IWidget::SetStyleAccessors(const StyleAccessor accessors)
{
    if(accessors == _styleAccessors)
        return;

    _styleAccessors = accessors;
    followStyleScope();
}

RetroFuturaGUI::StyleAccessor RetroFuturaGUI::IWidget::GetStyleAccessors() const
{
    return _styleAccessors;
}

void RetroFuturaGUI::IWidget::followStyleScope()
{
    //A widget lies in its window's scope. The type is known only once the widget's own constructor set it, so this runs again.
    const Window* window { Window::FromSurface(_parentWindow) };
    const StyleScope scope { window ? window->_styleScope : StyleScope::None };

    if(_isFlavorComposed && scope == _composedScope && findAestheticHash() == _composedAesthetic && _widgetTypeID == _composedType && _styleAccessors == _composedAccessors)
        return;

    composeFlavors();
    restyleParts();
}

void RetroFuturaGUI::IWidget::composeFlavors()
{
    const Window* window { Window::FromSurface(_parentWindow) };
    _composedScope = window ? window->_styleScope : StyleScope::None;
    _composedAesthetic = findAestheticHash();
    _composedType = _widgetTypeID;
    _composedAccessors = _styleAccessors;
    _isFlavorComposed = true;
    StylingManager::composeFlavorHashes(_composedScope, _composedAesthetic, _composedType, _composedAccessors, _flavorNames, _flavorHashes);
}

u32 RetroFuturaGUI::IWidget::findAestheticHash() const
{
    const Scene* scene { findScene() };

    if(scene && !scene->GetAesthetic().empty())
        return StylingManager::GetAestheticHash(scene->GetAesthetic());

    const Window* window { Window::FromSurface(_parentWindow) };
    return window ? StylingManager::GetAestheticHash(window->GetAesthetic()) : 0;
}

void RetroFuturaGUI::IWidget::restyleParts()
{
    _styleGeneration = StylingManager::GetGeneration();
    resolveTransitions();
    resolveBorderGap();
    resolveFlavorSize();
    resolveFlavorMotions();
    resolveWidgetSettings();

    for(IWidgetDecoration* part : _styledSubParts)
        part->restyle();

    for(WidgetText* text : _styledSubTexts)
        text->setStyleSource(&_flavorHashes, text->_stylePart);

    for(IStyledPart* part : _styledOtherParts)
        part->setStyleSource(&_flavorHashes, part->getStylePart());

    if(_styledBackground)
        _styledBackground->restyle();

    if(_styledBorder)
        _styledBorder->restyle();

    if(_styledText)
        _styledText->setStyleSource(&_flavorHashes, StylePart::Text);
}

void RetroFuturaGUI::IWidget::useBorderGap(Background* background, Border* border)
{
    if(!background)
        return;

    if(!border)
        return;

    _gapBackground = background;
    _gapBorder = border;
    background->_linkedBorder = border;
    border->_linkedBackground = background;
}

void RetroFuturaGUI::IWidget::updateBorderGap()
{
    if(!_gapBackground)
        return;

    if(_hasBorderGap && getGapBorderWidth() != _gapBorderWidth)
        setBackgroundInset(false); //border widths change at once, so the gap follows them at once.

    if(!_isInsetMoving)
        return;

    const Vector4 inset { _backgroundInset.Get() };
    _isInsetMoving = _backgroundInset.IsRunning();
    _gapBackground->setInset(inset);
}

void RetroFuturaGUI::IWidget::setBackgroundInset(const bool animate)
{
    if(!_gapBackground)
        return;

    _gapBorderWidth = getGapBorderWidth();
    const Vector4 target { _hasBorderGap ? Vector4(_gapBorderWidth) + _borderGap : Vector4(0.0f) }; //without a gap it spans the whole widget.
    const Transition transition { Transitions::Resolve(_transitionSettings, TransitionProperty::BorderGap) };

    //Before the first frame, without a transition or inside an InstantScope it applies at once, as a plain setter would
    if(!animate || !_hasUpdated || 0 >= transition._Duration.count())
    {
        _isInsetMoving = false;
        _backgroundInset.Jump(target);
        _gapBackground->setInset(target);
        return;
    }

    if(!_isInsetMoving)
        _backgroundInset.Jump(_gapBackground->_inset); //from where it is now, the whole widget the first time

    _backgroundInset.Set(target, transition);
    _isInsetMoving = true;
}

f32 RetroFuturaGUI::IWidget::getGapBorderWidth() const
{
    if(!_gapBorder)
        return 0.0f;

    return _gapBorder->GetWidth();
}

void RetroFuturaGUI::IWidget::updateBorderInwardGlow()
{
    if(!_gapBorder)
        return;

    _gapBorder->_hasBackgroundGap = _hasBorderGap && !_borderGap.IsAtMost(Vector4(0.0f));
}
void RetroFuturaGUI::IWidget::followFlavors()
{
    if(StylingManager::GetGeneration() == _styleGeneration)
        return;

    _styleGeneration = StylingManager::GetGeneration();
    resolveTransitions();
    resolveBorderGap();
    resolveFlavorSize();
    resolveFlavorMotions();
    resolveWidgetSettings();
}

void RetroFuturaGUI::IWidget::resolveTransitions()
{
    StylingManager::ResolveTransitions(_ownTransitions, _flavorHashes, _transitionSettings);
}

void RetroFuturaGUI::IWidget::resolveFlavorSize()
{
    if(_isSizeSet)
        return;

    const std::optional<Vector3> size { StylingManager::FindFirst<std::optional<Vector3>>(_flavorHashes, [](const Flavor& flavor) -> const std::optional<Vector3>& { return flavor.GetSize(); }) };

    if(!size)
        return;

    resize(*size);
}

void RetroFuturaGUI::IWidget::resolveFlavorMotions()
{
    _motions.SetFlavorMotions(StylingManager::CollectMotions(_flavorHashes));
}

void RetroFuturaGUI::IWidget::resolveBorderGap()
{
    const std::optional<Vector4> gap { _ownBorderGap ? _ownBorderGap : StylingManager::FindFirst<std::optional<Vector4>>(_flavorHashes, [](const Flavor& flavor) -> const std::optional<Vector4>& { return flavor.GetBorderGap(); }) };

    if(gap.has_value() == _hasBorderGap && (!gap || *gap == _borderGap))
        return;

    _borderGap = gap.value_or(Vector4(0.0f));
    _hasBorderGap = gap.has_value();
    setBackgroundInset(true);
    updateBorderInwardGlow();
}