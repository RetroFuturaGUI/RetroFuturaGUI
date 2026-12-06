#include "PointMarker.hpp"
#include <cmath>
#include <numbers>

RetroFuturaGUI::PointMarker::PointMarker(Projection* projection)
    : IWidgetDecoration(projection, {})
{
    _builtInColors[static_cast<uSize>(ColorState::Enabled)] = { glm::vec4(1.0f) };
    _plane = std::make_unique<Plane>(_projection);
    setShader();
}

void RetroFuturaGUI::PointMarker::SetShape(const PointMarkerShape shape)
{
    _shape = shape;
}

RetroFuturaGUI::PointMarkerShape RetroFuturaGUI::PointMarker::GetShape() const
{
    return _shape;
}

void RetroFuturaGUI::PointMarker::SetStrokeWidth(const f32 width)
{
    _strokeWidth = glm::max(width, 0.0f);
}

f32 RetroFuturaGUI::PointMarker::GetStrokeWidth() const
{
    return _strokeWidth;
}

void RetroFuturaGUI::PointMarker::EnableLineColor(const bool enable)
{
    _isLineColorEnabled = enable;
}

bool RetroFuturaGUI::PointMarker::IsLineColorEnabled() const
{
    return _isLineColorEnabled;
}

void RetroFuturaGUI::PointMarker::Draw()
{
    drawAt(_position, _rotation.z, {}, 0.0f);
}

void RetroFuturaGUI::PointMarker::SetSize(const glm::vec2& size)
{
    _size = glm::max(size, glm::vec2(0.0f));
}

void RetroFuturaGUI::PointMarker::SetPosition(const glm::vec3& position)
{
    _position = position;
}

void RetroFuturaGUI::PointMarker::SetRotation(const glm::vec3& rotation)
{
    _rotation = rotation;
}

glm::vec2 RetroFuturaGUI::PointMarker::GetSize() const
{
    return _size;
}

glm::vec3 RetroFuturaGUI::PointMarker::GetPosition() const
{
    return _position;
}

glm::vec3 RetroFuturaGUI::PointMarker::GetRotation() const
{
    return _rotation;
}

void RetroFuturaGUI::PointMarker::drawAt(const glm::vec3& position, const f32 degrees, std::span<const glm::vec4> lineColors, const f32 growth)
{
    if(!_plane)
        return;

    followStyles();
    _position = position;
    _rotation = glm::vec3(0.0f, 0.0f, degrees);
    _plane->SetColors(_isLineColorEnabled && !lineColors.empty() ? lineColors : std::span<const glm::vec4>(GetShownColors(getShownState())));
    drawShape(position, degrees, _size + glm::vec2(growth));
}

void RetroFuturaGUI::PointMarker::drawShape(const glm::vec3& position, const f32 degrees, const glm::vec2& size)
{
    const f32 side { glm::min(size.x, size.y) };
    _plane->SetPosition(position);

    switch(_shape)
    {
        case PointMarkerShape::Circle:
            _plane->SetCornerRadii(glm::vec4(side * 0.5f));
            _plane->SetSize(glm::vec2(side));
            _plane->SetRotation(glm::vec3(0.0f, 0.0f, degrees));
            _plane->Draw();
            return;
        case PointMarkerShape::Square:
            _plane->SetCornerRadii(glm::vec4(0.0f));
            _plane->SetSize(size);
            _plane->SetRotation(glm::vec3(0.0f, 0.0f, degrees));
            _plane->Draw();
            return;
        case PointMarkerShape::Diamond:
            _plane->SetCornerRadii(glm::vec4(0.0f));
            _plane->SetSize(glm::vec2(side / std::numbers::sqrt2_v<f32>)); //its corners touch the box's edges
            _plane->SetRotation(glm::vec3(0.0f, 0.0f, degrees + 45.0f));
            _plane->Draw();
            return;
        case PointMarkerShape::TriangleLeft:
            drawTriangle(glm::vec2(size.y, size.x), degrees + 90.0f); //on its side, so the box's sides swap.
            return;
        case PointMarkerShape::TriangleRight:
            drawTriangle(glm::vec2(size.y, size.x), degrees - 90.0f);
            return;
        case PointMarkerShape::TriangleUp:
            drawTriangle(size, degrees);
            return;
        case PointMarkerShape::TriangleDown:
            drawTriangle(size, degrees + 180.0f);
            return;
        default: //Cross
        {
            //Two arms along the box's diagonals, drawn at the same depth, so a see-through color doesn't double where they cross.
            const f32 stroke { glm::min(_strokeWidth, side) };
            _plane->SetCornerRadii(glm::vec4(stroke * 0.5f));
            _plane->SetSize(glm::vec2(glm::max(side * std::numbers::sqrt2_v<f32> - stroke, stroke), stroke));
            _plane->SetRotation(glm::vec3(0.0f, 0.0f, degrees + 45.0f));
            _plane->Draw();
            _plane->SetRotation(glm::vec3(0.0f, 0.0f, degrees - 45.0f));
            _plane->Draw();
            return;
        }
    }
}

void RetroFuturaGUI::PointMarker::drawTriangle(const glm::vec2& size, const f32 degrees)
{
    if(!_plane)
        return;

    _plane->ShowTriangle(true);
    _plane->SetCornerRadii(glm::vec4(0.0f));
    _plane->SetSize(size);
    _plane->SetRotation(glm::vec3(0.0f, 0.0f, degrees));
    _plane->Draw();
    _plane->ShowTriangle(false); //the other shapes share the plane.
}

void RetroFuturaGUI::PointMarker::setColors()
{
    followStateRasterAnimationSpeed();
}

void RetroFuturaGUI::PointMarker::setCornerShape()
{
}

void RetroFuturaGUI::PointMarker::setShader()
{
    if(!_plane)
        return;

    _shader.Apply(*_plane, getFlavors(), nullptr != _flavors, _stylePart);
    followStateRasterAnimationSpeed();
}
