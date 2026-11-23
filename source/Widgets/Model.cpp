#include "Model.hpp"
#include "ResourceManager.hpp"
#include <glm/gtc/matrix_transform.hpp>
#include <algorithm>
#include <cmath>

RetroFuturaGUI::Model::Model(std::string_view name, Projection* projection, IWidget* parentWidget, const WidgetTypeID parentWidgetTypeID, GLFWwindow* parentWindow)
    : IWidget(name, projection, parentWidget, parentWidgetTypeID, parentWindow)
{
    _widgetTypeID = WidgetTypeID::Model;
}

void RetroFuturaGUI::Model::LoadModel(std::string_view path)
{
    _meshes = ResourceManager::GetModel(path);
}

void RetroFuturaGUI::Model::Draw()
{
    if(!_meshes)
        return;

    for(Mesh& mesh : *_meshes)
        mesh.Draw(_projection.GetProjectionMatrix(), _translationMatrix, glm::mat4(1.0f), _scalingMatrix); //turned by the widget's frame.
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

    for(const Mesh& mesh : *_meshes)
    {
        if(isLineThroughBox(start, direction, mesh.GetBoundsMin(), mesh.GetBoundsMax()))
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
