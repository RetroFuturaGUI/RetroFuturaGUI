#include "Model.hpp"
#include "Surface.hpp"
#include "ResourceManager.hpp"
#include <algorithm>
#include <cmath>
#include <limits>

RetroFuturaGUI::Model::Model(std::string_view name, Projection* projection, IWidget* parentWidget, const WidgetTypeID parentWidgetTypeID, Surface* parentWindow)
    : IWidget(name, projection, parentWidget, parentWidgetTypeID, parentWindow)
{
    _widgetTypeID = WidgetTypeID::Model;
    _wireframe.SetTransitionSettings(&_transitionSettings);
    _wireframe.GetGlow().SetTransitionSettings(&_transitionSettings);
}

void RetroFuturaGUI::Model::LoadModel(std::string_view path)
{
    _meshes = ResourceManager::GetModel(path);
    _modelMeshes.clear(); //their references empty themselves
    _meshOwners.assign(_meshes ? _meshes->size() : 0, nullptr);
}

void RetroFuturaGUI::Model::Draw()
{
    if(!_meshes)
        return;

    for(const std::unique_ptr<ModelMesh>& modelMesh : _modelMeshes)
        modelMesh->followFlavors();

    for(uSize i { 0 }; _meshes->size() > i; ++i)
    {
        if(!isMeshShown(i))
            continue;

        const MeshPaint paint { getMeshPaint(i) };

        if(paint._UsesTexture || paint._Color)
        {
            (*_meshes)[i].Draw(_projection.GetProjectionMatrix(), _translationMatrix, Matrix4(), getMeshScaling(i), paint); //turned by the widget's frame
            continue;
        }

        //Drawn as lines alone
        const Wireframe* wireframe { getMeshWireframe(i) };

        if(!wireframe || WireframeEdges::All == wireframe->GetEdges())
            continue;

        drawInvisibly(i);
    }

    //A mesh's own wireframe covers it instead of the model's
    drawWireframe(_wireframe, nullptr);

    for(const std::unique_ptr<ModelMesh>& modelMesh : _modelMeshes)
        drawWireframe(modelMesh->_wireframe, modelMesh.get());
}

RetroFuturaGUI::ModelMesh* RetroFuturaGUI::Model::GetMesh(std::string_view name)
{
    if(!_meshes)
        return nullptr;

    for(const std::unique_ptr<ModelMesh>& modelMesh : _modelMeshes)
    {
        if(name == modelMesh->GetName())
            return modelMesh.get();
    }

    //It turns around the middle of the box around all its meshes
    Vector3
        boundsMin { std::numeric_limits<f32>::max() },
        boundsMax { std::numeric_limits<f32>::lowest() };
    std::vector<uSize> meshIndices {};

    for(uSize i { 0 }; _meshes->size() > i; ++i)
    {
        const Mesh& mesh { (*_meshes)[i] };

        if(name != mesh.GetObjectName())
            continue;

        boundsMin = Vector3::Minimum(boundsMin, mesh.GetBoundsMin());
        boundsMax = Vector3::Maximum(boundsMax, mesh.GetBoundsMax());
        meshIndices.push_back(i);
    }

    if(meshIndices.empty())
        return nullptr;

    ModelMesh* modelMesh { _modelMeshes.emplace_back(std::make_unique<ModelMesh>(name, (boundsMin + boundsMax) * 0.5f, &_transitionSettings)).get() };

    for(const uSize meshIndex : meshIndices)
        _meshOwners[meshIndex] = modelMesh;

    return modelMesh;
}

void RetroFuturaGUI::Model::SetDrawMask(const ModelDrawMask mask)
{
    _drawMask = WithModelDrawMode(mask, ModelDrawMask::Wireframe, false);
    _wireframe.Show(HasModelDrawMode(mask, ModelDrawMask::Wireframe));
}

RetroFuturaGUI::ModelDrawMask RetroFuturaGUI::Model::GetDrawMask() const
{
    return WithModelDrawMode(_drawMask, ModelDrawMask::Wireframe, _wireframe.IsShown());
}

void RetroFuturaGUI::Model::SetColor(const Vector4& color)
{
    _color = color;
}

const RetroFuturaGUI::Vector4& RetroFuturaGUI::Model::GetColor() const
{
    return _color;
}

RetroFuturaGUI::MeshPaint RetroFuturaGUI::Model::getMeshPaint(const uSize meshIndex) const
{
    const ModelMesh* owner { getMeshOwner(meshIndex) };
    const ModelDrawMask mask { owner && owner->_drawMask ? *owner->_drawMask : _drawMask };
    const Vector4 color { owner && owner->_color ? *owner->_color : _color };

    return MeshPaint
    {
        ._UsesTexture = HasModelDrawMode(mask, ModelDrawMask::Texture),
        ._Color = HasModelDrawMode(mask, ModelDrawMask::Color) ? std::optional<Vector4>(color) : std::nullopt
    };
}

const RetroFuturaGUI::Wireframe* RetroFuturaGUI::Model::getMeshWireframe(const uSize meshIndex) const
{
    const ModelMesh* owner { getMeshOwner(meshIndex) };

    if(owner && !owner->IsShown())
        return nullptr;

    //A mesh with its own mask decides on its wireframe itself, as does one showing its own
    if(owner && (owner->_drawMask || owner->_wireframe.IsShown()))
        return owner->_wireframe.IsShown() ? &owner->_wireframe : nullptr;

    return _wireframe.IsShown() ? &_wireframe : nullptr;
}

RetroFuturaGUI::Matrix4 RetroFuturaGUI::Model::getMeshScaling(const uSize meshIndex) const
{
    const ModelMesh* owner { getMeshOwner(meshIndex) };

    if(!owner)
        return _scalingMatrix;

    return _scalingMatrix * owner->getPlacement();
}

RetroFuturaGUI::ModelMesh* RetroFuturaGUI::Model::getMeshOwner(const uSize meshIndex) const
{
    if(_meshOwners.size() <= meshIndex)
        return nullptr;

    return _meshOwners[meshIndex];
}

bool RetroFuturaGUI::Model::isMeshShown(const uSize meshIndex) const
{
    const ModelMesh* owner { getMeshOwner(meshIndex) };

    if(!owner)
        return true;

    return owner->IsShown();
}

RetroFuturaGUI::Wireframe& RetroFuturaGUI::Model::GetWireframe()
{
    return _wireframe;
}

const RetroFuturaGUI::Wireframe& RetroFuturaGUI::Model::GetWireframe() const
{
    return _wireframe;
}

bool RetroFuturaGUI::Model::isWireframeOn(const uSize meshIndex, const ModelMesh* owner) const
{
    return getMeshWireframe(meshIndex) == (owner ? &owner->_wireframe : &_wireframe);
}

void RetroFuturaGUI::Model::applyColors(const ColorState state)
{
    _wireframe.SetColorState(state);
}

void RetroFuturaGUI::Model::applySize(const Vector3& size)
{
    IWidget::applySize(size);
    _scalingMatrix = Matrix4::Scaling(size);
}

void RetroFuturaGUI::Model::applyPosition(const Vector3& position)
{
    IWidget::applyPosition(position);
    _translationMatrix = Matrix4::Translation(position);
}

void RetroFuturaGUI::Model::interact()
{
    const PointerState pointer { readPointer() };

    if(pointer._IsCaptured)
        return; //a ScrollView above has taken the pointer.

    const std::optional<uSize> meshUnderPointer { _isEnabledFlag && pointer._HasPosition ? findMeshAt(pointer._WindowPosition) : std::nullopt };
    const ModelMesh* ownerUnderPointer { meshUnderPointer ? getMeshOwner(*meshUnderPointer) : nullptr };
    const bool
        isPressed { pointer._LeftButtonPressed },
        isPressStart { isPressed && !_wasClicked },
        isRelease { !isPressed && _wasClicked },
        isInside { meshUnderPointer.has_value() };
    _wasClicked = isPressed;

    //Each of its meshes as the model, by the one the pointer reaches first.
    for(const std::unique_ptr<ModelMesh>& modelMesh : _modelMeshes)
        modelMesh->interact(modelMesh.get() == ownerUnderPointer, isPressed);

    if(!isInside)
    {
        if(isRelease)
            _pressStartedInside = false;

        if(!_mouseEnteredFlag)
            return;

        _mouseEnteredFlag = false;
        _onMouseLeaveAsync.EmitAsync();
        _onMouseLeave.Emit();
        setColors(getRestingColorState());
        return;
    }

    requestCursorIcon(PlatformBridge::CursorIcon::Hand);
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

std::optional<uSize> RetroFuturaGUI::Model::findMeshAt(const Vector2& windowPoint) const
{
    if(!_meshes)
        return std::nullopt;

    if(0.0f == _size._X || 0.0f == _size._Y || 0.0f == _size._Z)
        return std::nullopt;

    //The model draws its file's units times its size around its position, so the view goes back to the file's units.
    const auto [rayStart, rayEnd] { toOwnLayoutRay(windowPoint) };
    const Vector3
        start { (rayStart - _position) / _size },
        direction { (rayEnd - rayStart) / _size };
    std::optional<uSize> nearestMesh {};
    f32 nearestEntry { std::numeric_limits<f32>::max() };

    for(uSize i { 0 }; _meshes->size() > i; ++i)
    {
        if(!isMeshShown(i))
            continue;

        const Mesh& mesh { (*_meshes)[i] };
        const ModelMesh* owner { getMeshOwner(i) };
        const Matrix4 toMesh { owner ? owner->getPlacement().GetInverse() : Matrix4() }; //undoes its ModelMesh's placement
        const Vector3
            meshStart { (toMesh * Vector4(start, 1.0f)).GetXYZ() },
            meshDirection { (toMesh * Vector4(direction, 0.0f)).GetXYZ() };
        const std::optional<f32> entry { getLineEntry(meshStart, meshDirection, mesh.GetBoundsMin(), mesh.GetBoundsMax()) };

        if(!entry || *entry >= nearestEntry)
            continue;

        nearestEntry = *entry;
        nearestMesh = i;
    }

    return nearestMesh;
}

std::optional<f32> RetroFuturaGUI::Model::getLineEntry(const Vector3& start, const Vector3& direction, const Vector3& boxMin, const Vector3& boxMax)
{
    //Where the line enters and leaves the slab between the box's two sides, axis by axis. It passes through where all overlap
    f32
        enter { 0.0f },
        leave { 1.0f };

    for(uSize axis { 0 }; 3 > axis; ++axis)
    {
        if(1e-9f > std::abs(direction[axis]))
        {
            if(start[axis] < boxMin[axis] || start[axis] > boxMax[axis])
                return std::nullopt; //alongside the slab, outside it.

            continue;
        }

        const f32
            atMin { (boxMin[axis] - start[axis]) / direction[axis] },
            atMax { (boxMax[axis] - start[axis]) / direction[axis] };
        enter = std::max(enter, std::min(atMin, atMax));
        leave = std::min(leave, std::max(atMin, atMax));

        if(enter > leave)
            return std::nullopt;
    }

    return enter;
}