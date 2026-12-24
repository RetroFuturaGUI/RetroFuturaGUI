#include "Model.hpp"
#include "Surface.hpp"
#include "ResourceManager.hpp"
#include "ShaderManager.hpp"
#include "config.hpp"
#include <glm/gtc/matrix_transform.hpp>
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
            (*_meshes)[i].Draw(_projection.GetProjectionMatrix(), _translationMatrix, glm::mat4(1.0f), getMeshScaling(i), paint); //turned by the widget's frame
            continue;
        }

        //Drawn as lines alone
        const Wireframe* wireframe { getMeshWireframe(i) };

        if(!wireframe || WireframeEdges::All == wireframe->GetEdges())
            continue;

        glColorMask(GL_FALSE, GL_FALSE, GL_FALSE, GL_FALSE);
        (*_meshes)[i].Draw(_projection.GetProjectionMatrix(), _translationMatrix, glm::mat4(1.0f), getMeshScaling(i), paint);
        glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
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
    glm::vec3
        boundsMin { std::numeric_limits<f32>::max() },
        boundsMax { std::numeric_limits<f32>::lowest() };
    std::vector<uSize> meshIndices {};

    for(uSize i { 0 }; _meshes->size() > i; ++i)
    {
        const Mesh& mesh { (*_meshes)[i] };

        if(name != mesh.GetObjectName())
            continue;

        boundsMin = glm::min(boundsMin, mesh.GetBoundsMin());
        boundsMax = glm::max(boundsMax, mesh.GetBoundsMax());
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

void RetroFuturaGUI::Model::SetColor(const glm::vec4& color)
{
    _color = color;
}

const glm::vec4& RetroFuturaGUI::Model::GetColor() const
{
    return _color;
}

RetroFuturaGUI::MeshPaint RetroFuturaGUI::Model::getMeshPaint(const uSize meshIndex) const
{
    const ModelMesh* owner { getMeshOwner(meshIndex) };
    const ModelDrawMask mask { owner && owner->_drawMask ? *owner->_drawMask : _drawMask };
    const glm::vec4 color { owner && owner->_color ? *owner->_color : _color };

    return MeshPaint
    {
        ._UsesTexture = HasModelDrawMode(mask, ModelDrawMask::Texture),
        ._Color = HasModelDrawMode(mask, ModelDrawMask::Color) ? std::optional<glm::vec4>(color) : std::nullopt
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

glm::mat4 RetroFuturaGUI::Model::getMeshScaling(const uSize meshIndex) const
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

void RetroFuturaGUI::Model::drawWireframe(Wireframe& wireframe, const ModelMesh* owner)
{
    if(!wireframe.IsShown())
        return;

    if(owner && !owner->IsShown())
        return;

    //The lines lie on the surface drawn before, so they win where the depth is the same, and leave it as it is
    i32 depthFunction { GL_LESS };
    uChar writesDepth { GL_TRUE };
    glGetIntegerv(GL_DEPTH_FUNC, &depthFunction);
    glGetBooleanv(GL_DEPTH_WRITEMASK, &writesDepth);
    const bool wasOffset { GL_TRUE == glIsEnabled(GL_POLYGON_OFFSET_FILL) };
    glDepthFunc(GL_LEQUAL);
    glDepthMask(GL_FALSE);
    glEnable(GL_POLYGON_OFFSET_FILL);
    glPolygonOffset(-1.0f, -1.0f);

    Glow& glow { wireframe._glow };
    const f32 glowWidth { glow.getDrawnWidth() };

    if(glow.isDrawn() && 0.0f < glowWidth && !glow.FillStyle::getShownColors().empty())
    {
        Shader& shader { ShaderManager::GetWireframeGlowShader(glow._fillType) };
        shader.UseProgram();
        glow.uploadFill(shader, 0);
        shader.SetUniformFloat("uGlowWidth", glowWidth);
        drawWireframeWith(shader, wireframe, owner);
    }

    if(0.0f < wireframe.getShownWidth() && !wireframe.FillStyle::getShownColors().empty())
    {
        Shader& shader { ShaderManager::GetWireframeShader(wireframe._fillType) };
        shader.UseProgram();
        wireframe.uploadFill(shader, 0);
        drawWireframeWith(shader, wireframe, owner);
    }

    if(!wasOffset)
        glDisable(GL_POLYGON_OFFSET_FILL);

    glDepthMask(writesDepth);
    glDepthFunc(static_cast<GLenum>(depthFunction));
}

void RetroFuturaGUI::Model::drawWireframeWith(Shader& shader, Wireframe& wireframe, const ModelMesh* owner)
{
    if(!_meshes)
        return;

    GLint viewport[4] { 0, 0, 1, 1 };
    glGetIntegerv(GL_VIEWPORT, viewport);
    shader.SetUniformVec4("uViewport", static_cast<f32>(viewport[0]), static_cast<f32>(viewport[1]), static_cast<f32>(viewport[2]), static_cast<f32>(viewport[3]));
    shader.SetUniformFloat("uLineWidth", wireframe.getShownWidth());
    shader.SetUniformFloat("uPixelScale", getPixelScale(static_cast<f32>(viewport[3])));

    for(uSize i { 0 }; _meshes->size() > i; ++i)
    {
        if(!isWireframeOn(i, owner))
            continue;

        (*_meshes)[i].DrawWireframeWith(shader, _projection.GetProjectionMatrix(), _translationMatrix, glm::mat4(1.0f), getMeshScaling(i)); //turned by the widget's frame
    }
}

bool RetroFuturaGUI::Model::isWireframeOn(const uSize meshIndex, const ModelMesh* owner) const
{
    return getMeshWireframe(meshIndex) == (owner ? &owner->_wireframe : &_wireframe);
}

f32 RetroFuturaGUI::Model::getPixelScale(const f32 viewportHeight) const
{
    //How far up the screen a step of one pixel goes. What a vanishing point off the middle adds along the view is left out.
    const glm::mat4& projection { _projection.GetProjectionMatrix() };
    const glm::vec3 alongView { projection[0][3], projection[1][3], projection[2][3] };
    glm::vec3 up { projection[0][1], projection[1][1], projection[2][1] };
    const f32 alongViewSquared { glm::dot(alongView, alongView) };

    if(0.0f < alongViewSquared)
        up -= alongView * (glm::dot(up, alongView) / alongViewSquared);

    return glm::length(up) * 0.5f * viewportHeight;
}

void RetroFuturaGUI::Model::applyColors(const ColorState state)
{
    _wireframe.SetColorState(state);
}

void RetroFuturaGUI::Model::applySize(const Vector3& size)
{
    IWidget::applySize(size);
    _scalingMatrix = glm::scale(glm::mat4(1.0f), glm::vec3(size));
}

void RetroFuturaGUI::Model::applyPosition(const Vector3& position)
{
    IWidget::applyPosition(position);
    _translationMatrix = glm::translate(glm::mat4(1.0f), glm::vec3(position));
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

std::optional<uSize> RetroFuturaGUI::Model::findMeshAt(const glm::vec2& windowPoint) const
{
    if(!_meshes)
        return std::nullopt;

    if(0.0f == _size._X || 0.0f == _size._Y || 0.0f == _size._Z)
        return std::nullopt;

    //The model draws its file's units times its size around its position, so the view goes back to the file's units.
    const auto [rayStart, rayEnd] { toOwnLayoutRay(windowPoint) };
    const glm::vec3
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
        const glm::mat4 toMesh { owner ? glm::inverse(owner->getPlacement()) : glm::mat4(1.0f) }; //undoes its ModelMesh's placement
        const glm::vec3
            meshStart { toMesh * glm::vec4(start, 1.0f) },
            meshDirection { toMesh * glm::vec4(direction, 0.0f) };
        const std::optional<f32> entry { getLineEntry(meshStart, meshDirection, mesh.GetBoundsMin(), mesh.GetBoundsMax()) };

        if(!entry || *entry >= nearestEntry)
            continue;

        nearestEntry = *entry;
        nearestMesh = i;
    }

    return nearestMesh;
}

std::optional<f32> RetroFuturaGUI::Model::getLineEntry(const glm::vec3& start, const glm::vec3& direction, const glm::vec3& boxMin, const glm::vec3& boxMax)
{
    //Where the line enters and leaves the slab between the box's two sides, axis by axis; it passes through where all overlap.
    f32
        enter { 0.0f },
        leave { 1.0f };

    for(glm::length_t axis { 0 }; 3 > axis; ++axis)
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