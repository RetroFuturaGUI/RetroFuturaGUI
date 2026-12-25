#include "ModelMesh.hpp"
#include "StylingManager.hpp"
#include "Math.hpp"

RetroFuturaGUI::ModelMesh::ModelMesh(std::string_view name, const Vector3& center, const TransitionSettings* transitionSettings)
    : _name(name), _center(center)
{
    _wireframe.SetTransitionSettings(transitionSettings);
    _wireframe.GetGlow().SetTransitionSettings(transitionSettings);
}

const std::string& RetroFuturaGUI::ModelMesh::GetName() const
{
    return _name;
}

void RetroFuturaGUI::ModelMesh::Show(const bool show)
{
    _isShown = show;
}

bool RetroFuturaGUI::ModelMesh::IsShown() const
{
    return _isShown;
}

void RetroFuturaGUI::ModelMesh::SetPosition(const Vector3& position)
{
    _position = position;
}

const RetroFuturaGUI::Vector3& RetroFuturaGUI::ModelMesh::GetPosition() const
{
    return _position;
}

void RetroFuturaGUI::ModelMesh::SetRotation(const Vector3& rotation)
{
    _rotation = rotation;
}

const RetroFuturaGUI::Vector3& RetroFuturaGUI::ModelMesh::GetRotation() const
{
    return _rotation;
}

void RetroFuturaGUI::ModelMesh::SetSize(const Vector3& size)
{
    _size = size;
}

const RetroFuturaGUI::Vector3& RetroFuturaGUI::ModelMesh::GetSize() const
{
    return _size;
}

void RetroFuturaGUI::ModelMesh::RotateX(const MotionRun& run)
{
    _motions.Add(MotionKind::Rotate, MotionAxis::X, run);
}

void RetroFuturaGUI::ModelMesh::RotateX(const MotionRun& run, const ColorState state)
{
    _motions.Add(MotionKind::Rotate, MotionAxis::X, run, state);
}

void RetroFuturaGUI::ModelMesh::RotateY(const MotionRun& run)
{
    _motions.Add(MotionKind::Rotate, MotionAxis::Y, run);
}

void RetroFuturaGUI::ModelMesh::RotateY(const MotionRun& run, const ColorState state)
{
    _motions.Add(MotionKind::Rotate, MotionAxis::Y, run, state);
}

void RetroFuturaGUI::ModelMesh::RotateZ(const MotionRun& run)
{
    _motions.Add(MotionKind::Rotate, MotionAxis::Z, run);
}

void RetroFuturaGUI::ModelMesh::RotateZ(const MotionRun& run, const ColorState state)
{
    _motions.Add(MotionKind::Rotate, MotionAxis::Z, run, state);
}

void RetroFuturaGUI::ModelMesh::ScaleX(const MotionRun& run)
{
    _motions.Add(MotionKind::Scale, MotionAxis::X, run);
}

void RetroFuturaGUI::ModelMesh::ScaleX(const MotionRun& run, const ColorState state)
{
    _motions.Add(MotionKind::Scale, MotionAxis::X, run, state);
}

void RetroFuturaGUI::ModelMesh::ScaleY(const MotionRun& run)
{
    _motions.Add(MotionKind::Scale, MotionAxis::Y, run);
}

void RetroFuturaGUI::ModelMesh::ScaleY(const MotionRun& run, const ColorState state)
{
    _motions.Add(MotionKind::Scale, MotionAxis::Y, run, state);
}

void RetroFuturaGUI::ModelMesh::ScaleZ(const MotionRun& run)
{
    _motions.Add(MotionKind::Scale, MotionAxis::Z, run);
}

void RetroFuturaGUI::ModelMesh::ScaleZ(const MotionRun& run, const ColorState state)
{
    _motions.Add(MotionKind::Scale, MotionAxis::Z, run, state);
}

void RetroFuturaGUI::ModelMesh::MoveX(const MotionRun& run)
{
    _motions.Add(MotionKind::Move, MotionAxis::X, run);
}

void RetroFuturaGUI::ModelMesh::MoveX(const MotionRun& run, const ColorState state)
{
    _motions.Add(MotionKind::Move, MotionAxis::X, run, state);
}

void RetroFuturaGUI::ModelMesh::MoveY(const MotionRun& run)
{
    _motions.Add(MotionKind::Move, MotionAxis::Y, run);
}

void RetroFuturaGUI::ModelMesh::MoveY(const MotionRun& run, const ColorState state)
{
    _motions.Add(MotionKind::Move, MotionAxis::Y, run, state);
}

void RetroFuturaGUI::ModelMesh::MoveZ(const MotionRun& run)
{
    _motions.Add(MotionKind::Move, MotionAxis::Z, run);
}

void RetroFuturaGUI::ModelMesh::MoveZ(const MotionRun& run, const ColorState state)
{
    _motions.Add(MotionKind::Move, MotionAxis::Z, run, state);
}

void RetroFuturaGUI::ModelMesh::StopMotions()
{
    _motions.Pause();
}

void RetroFuturaGUI::ModelMesh::StartMotions()
{
    _motions.Resume();
}

void RetroFuturaGUI::ModelMesh::SetMotionsStopped(const bool stopped)
{
    if(stopped)
    {
        _motions.Pause();
        return;
    }

    _motions.Resume();
}

bool RetroFuturaGUI::ModelMesh::AreMotionsStopped() const
{
    return _motions.IsPaused();
}

void RetroFuturaGUI::ModelMesh::AddFlavor(std::string_view name)
{
    _flavorNames.emplace_back(name);
    _styleGeneration = StylingManager::GetGeneration() - 1; //taken again before the next draw.
}

const std::vector<std::string>& RetroFuturaGUI::ModelMesh::GetFlavors() const
{
    return _flavorNames;
}

RetroFuturaGUI::Wireframe& RetroFuturaGUI::ModelMesh::GetWireframe()
{
    return _wireframe;
}

const RetroFuturaGUI::Wireframe& RetroFuturaGUI::ModelMesh::GetWireframe() const
{
    return _wireframe;
}

void RetroFuturaGUI::ModelMesh::SetDrawMask(const ModelDrawMask mask)
{
    _drawMask = WithModelDrawMode(mask, ModelDrawMask::Wireframe, false);
    _wireframe.Show(HasModelDrawMode(mask, ModelDrawMask::Wireframe));
}

std::optional<RetroFuturaGUI::ModelDrawMask> RetroFuturaGUI::ModelMesh::GetDrawMask() const
{
    if(!_drawMask)
        return std::nullopt;

    return WithModelDrawMode(*_drawMask, ModelDrawMask::Wireframe, _wireframe.IsShown());
}

void RetroFuturaGUI::ModelMesh::FollowModelDrawMask()
{
    _drawMask.reset();
}

void RetroFuturaGUI::ModelMesh::SetColor(const Vector4& color)
{
    _color = color;
}

const std::optional<RetroFuturaGUI::Vector4>& RetroFuturaGUI::ModelMesh::GetColor() const
{
    return _color;
}

void RetroFuturaGUI::ModelMesh::FollowModelColor()
{
    _color.reset();
}

RetroFuturaGUI::Matrix4 RetroFuturaGUI::ModelMesh::getPlacement() const
{
    //Moves count from its position, absolute as a widget's in an Environment; scales are factors of its size.
    const Vector3
        position { _motions.Apply(MotionKind::Move, _position, false) },
        size { _motions.Apply(MotionKind::Scale, _size, false) };

    return Matrix4::Translation(position + _center) * Matrix4::Rotation(_motions.ApplyRotation(_rotation)) * Matrix4::Scaling(size)
        * Matrix4::Translation(-_center);
}

void RetroFuturaGUI::ModelMesh::followFlavors()
{
    if(_flavorNames.empty())
        return;

    if(StylingManager::GetGeneration() == _styleGeneration)
        return;

    _styleGeneration = StylingManager::GetGeneration();
    std::vector<u32> flavorHashes {};
    flavorHashes.reserve(_flavorNames.size());

    for(const std::string& name : _flavorNames)
        flavorHashes.push_back(StylingManager::GetFlavorHash(name));

    _motions.SetFlavorMotions(StylingManager::CollectMotions(flavorHashes));
}

void RetroFuturaGUI::ModelMesh::interact(const bool isUnderPointer, const bool isPressed)
{
    const bool
        isPressStart { isPressed && !_wasClicked },
        isRelease { !isPressed && _wasClicked };
    _wasClicked = isPressed;

    if(!isUnderPointer)
    {
        if(isRelease)
            _pressStartedInside = false;

        if(!_mouseEnteredFlag)
            return;

        _mouseEnteredFlag = false;
        _onMouseLeaveAsync.EmitAsync();
        _onMouseLeave.Emit();
        setColors(ColorState::Enabled);
        return;
    }

    _whileHoverAsync.EmitAsync();
    _whileHover.Emit();

    if(!_mouseEnteredFlag)
    {
        _mouseEnteredFlag = true;
        _onMouseEnterAsync.EmitAsync();
        _onMouseEnter.Emit();
        setColors(ColorState::Hover);
    }

    if(isPressStart)
    {
        _pressStartedInside = true;
        _onClickAsync.EmitAsync();
        _onClick.Emit();
        setColors(ColorState::Clicked);
    }
    else if(isRelease && _pressStartedInside)
    {
        _pressStartedInside = false;
        _onReleaseAsync.EmitAsync();
        _onRelease.Emit();
        setColors(ColorState::Hover);
    }
}

void RetroFuturaGUI::ModelMesh::setColors(const ColorState state)
{
    _motions.FollowState(state);
    _wireframe.SetColorState(state);
}

RetroFuturaGUI::ModelMeshReference::ModelMeshReference(ModelMesh* mesh)
    : _mesh { mesh }
{
    if(!mesh)
        return;

    _lifetime = mesh->_lifetimeToken;
}

RetroFuturaGUI::ModelMesh* RetroFuturaGUI::ModelMeshReference::Get() const
{
    return _lifetime.expired() ? nullptr : _mesh;
}

RetroFuturaGUI::ModelMesh* RetroFuturaGUI::ModelMeshReference::operator->() const
{
    return Get();
}

RetroFuturaGUI::ModelMesh& RetroFuturaGUI::ModelMeshReference::operator*() const
{
    return *Get();
}

RetroFuturaGUI::ModelMeshReference::operator bool() const
{
    return !_lifetime.expired();
}

void RetroFuturaGUI::ModelMeshReference::Reset()
{
    _mesh = nullptr;
    _lifetime.reset();
}