#include "Model.hpp"
#include "ResourceManager.hpp"
#include "ShaderManager.hpp"
#include "config.hpp"
#include <glm/gtc/matrix_transform.hpp>
#include <algorithm>
#include <cmath>
#include <limits>

RetroFuturaGUI::Model::Model(std::string_view name, Projection* projection, IWidget* parentWidget, const WidgetTypeID parentWidgetTypeID, GLFWwindow* parentWindow)
    : IWidget(name, projection, parentWidget, parentWidgetTypeID, parentWindow)
{
    _widgetTypeID = WidgetTypeID::Model;
    _wireframe.SetTransitionSettings(&_transitionSettings);
    _wireframe.GetGlow().SetTransitionSettings(&_transitionSettings);
}

void RetroFuturaGUI::Model::LoadModel(std::string_view path)
{
    _meshes = ResourceManager::GetModel(path);
    _parts.clear();
    _meshParts.assign(_meshes ? _meshes->size() : 0, nullptr);
}

void RetroFuturaGUI::Model::Draw()
{
    if(!_meshes)
        return;

    for(uSize i { 0 }; _meshes->size() > i; ++i)
        (*_meshes)[i].Draw(_projection.GetProjectionMatrix(), _translationMatrix, glm::mat4(1.0f), getMeshScaling(i)); //turned by the widget's frame.

    drawWireframe();
}

RetroFuturaGUI::ModelPart* RetroFuturaGUI::Model::GetPart(std::string_view name)
{
    if(!_meshes)
        return nullptr;

    for(const std::unique_ptr<ModelPart>& part : _parts)
    {
        if(name == part->GetName())
            return part.get();
    }

    //It turns around the middle of the box around all its meshes
    glm::vec3
        boundsMin { std::numeric_limits<f32>::max() },
        boundsMax { std::numeric_limits<f32>::lowest() };
    std::vector<uSize> meshIndices {};

    for(uSize i { 0 }; _meshes->size() > i; ++i)
    {
        const Mesh& mesh { (*_meshes)[i] };

        if(name != mesh.GetPartName())
            continue;

        boundsMin = glm::min(boundsMin, mesh.GetBoundsMin());
        boundsMax = glm::max(boundsMax, mesh.GetBoundsMax());
        meshIndices.push_back(i);
    }

    if(meshIndices.empty())
        return nullptr;

    ModelPart* part { _parts.emplace_back(std::make_unique<ModelPart>(name, (boundsMin + boundsMax) * 0.5f)).get() };

    for(const uSize meshIndex : meshIndices)
        _meshParts[meshIndex] = part;

    return part;
}

glm::mat4 RetroFuturaGUI::Model::getMeshScaling(const uSize meshIndex) const
{
    const ModelPart* part { getMeshPart(meshIndex) };

    if(!part)
        return _scalingMatrix;

    return _scalingMatrix * part->getPlacement();
}

const RetroFuturaGUI::ModelPart* RetroFuturaGUI::Model::getMeshPart(const uSize meshIndex) const
{
    if(_meshParts.size() <= meshIndex)
        return nullptr;

    return _meshParts[meshIndex];
}

RetroFuturaGUI::Wireframe& RetroFuturaGUI::Model::GetWireframe()
{
    return _wireframe;
}

const RetroFuturaGUI::Wireframe& RetroFuturaGUI::Model::GetWireframe() const
{
    return _wireframe;
}

void RetroFuturaGUI::Model::drawWireframe()
{
    if(!_wireframe.IsShown())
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

    Glow& glow { _wireframe._glow };
    const f32 glowWidth { glow.getDrawnWidth() };

    if(glow.isDrawn() && 0.0f < glowWidth && !glow.FillStyle::getShownColors().empty())
    {
        Shader& shader { ShaderManager::GetWireframeGlowShader(glow._fillType) };
        shader.UseProgram();
        glow.uploadFill(shader, 0);
        shader.SetUniformFloat("uGlowWidth", glowWidth);
        drawWireframeWith(shader);
    }

    if(0.0f < _wireframe.getShownWidth() && !_wireframe.FillStyle::getShownColors().empty())
    {
        Shader& shader { ShaderManager::GetWireframeShader(_wireframe._fillType) };
        shader.UseProgram();
        _wireframe.uploadFill(shader, 0);
        drawWireframeWith(shader);
    }

    if(!wasOffset)
        glDisable(GL_POLYGON_OFFSET_FILL);

    glDepthMask(writesDepth);
    glDepthFunc(static_cast<GLenum>(depthFunction));
}

void RetroFuturaGUI::Model::drawWireframeWith(Shader& shader)
{
    if(!_meshes)
        return;

    GLint viewport[4] { 0, 0, 1, 1 };
    glGetIntegerv(GL_VIEWPORT, viewport);
    shader.SetUniformVec4("uViewport", static_cast<f32>(viewport[0]), static_cast<f32>(viewport[1]), static_cast<f32>(viewport[2]), static_cast<f32>(viewport[3]));
    shader.SetUniformFloat("uLineWidth", _wireframe.getShownWidth());
    shader.SetUniformFloat("uPixelScale", getPixelScale(static_cast<f32>(viewport[3])));

    for(uSize i { 0 }; _meshes->size() > i; ++i)
        (*_meshes)[i].DrawWireframeWith(shader, _projection.GetProjectionMatrix(), _translationMatrix, glm::mat4(1.0f), getMeshScaling(i)); //turned by the widget's frame.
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

void RetroFuturaGUI::Model::applySize(const glm::vec3& size)
{
    IWidget::applySize(size);
    _scalingMatrix = glm::scale(glm::mat4(1.0f), size);
}

void RetroFuturaGUI::Model::applyPosition(const glm::vec3& position)
{
    IWidget::applyPosition(position);
    _translationMatrix = glm::translate(glm::mat4(1.0f), position);
}

void RetroFuturaGUI::Model::interact()
{
    const PointerState pointer { readPointer() };

    if(pointer._IsCaptured)
        return; //a ScrollView above has taken the pointer.

    const bool
        isPressed { pointer._LeftButtonPressed },
        isPressStart { isPressed && !_wasClicked },
        isRelease { !isPressed && _wasClicked },
        isInside { _isEnabledFlag && pointer._HasPosition && isOnModel(pointer._WindowPosition) };
    _wasClicked = isPressed;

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

bool RetroFuturaGUI::Model::isOnModel(const glm::vec2& windowPoint) const
{
    if(!_meshes)
        return false;

    if(glm::any(glm::equal(_size, glm::vec3(0.0f))))
        return false;

    //The model draws its file's units times its size around its position, so the view goes back to the file's units.
    const auto [rayStart, rayEnd] { toOwnLayoutRay(windowPoint) };
    const glm::vec3
        start { (rayStart - _position) / _size },
        direction { (rayEnd - rayStart) / _size };

    for(uSize i { 0 }; _meshes->size() > i; ++i)
    {
        const Mesh& mesh { (*_meshes)[i] };
        const ModelPart* part { getMeshPart(i) };
        const glm::mat4 toMesh { part ? glm::inverse(part->getPlacement()) : glm::mat4(1.0f) }; //undoes its part's turn
        const glm::vec3
            meshStart { toMesh * glm::vec4(start, 1.0f) },
            meshDirection { toMesh * glm::vec4(direction, 0.0f) };

        if(isLineThroughBox(meshStart, meshDirection, mesh.GetBoundsMin(), mesh.GetBoundsMax()))
            return true;
    }

    return false;
}

bool RetroFuturaGUI::Model::isLineThroughBox(const glm::vec3& start, const glm::vec3& direction, const glm::vec3& boxMin, const glm::vec3& boxMax)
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
                return false; //alongside the slab, outside it.

            continue;
        }

        const f32
            atMin { (boxMin[axis] - start[axis]) / direction[axis] },
            atMax { (boxMax[axis] - start[axis]) / direction[axis] };
        enter = std::max(enter, std::min(atMin, atMax));
        leave = std::min(leave, std::max(atMin, atMax));

        if(enter > leave)
            return false;
    }

    return true;
}
