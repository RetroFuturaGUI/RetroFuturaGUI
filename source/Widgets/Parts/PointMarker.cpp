#include "PointMarker.hpp"
#include <cmath>
#include <numbers>
#include <algorithm>

RetroFuturaGUI::PointMarker::PointMarker(Projection* projection)
    : IWidgetDecoration(projection, {})
{
    _builtInColors[static_cast<uSize>(ColorState::Enabled)] = { Vector4(1.0f) };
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
    _strokeWidth = std::max(width, 0.0f);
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
    drawAt(_position, _rotation._Z, {}, 0.0f);
}

void RetroFuturaGUI::PointMarker::SetSize(const Vector2& size)
{
    _size = Vector2::Maximum(size, Vector2(0.0f));
}

void RetroFuturaGUI::PointMarker::SetPosition(const Vector3& position)
{
    _position = position;
}

void RetroFuturaGUI::PointMarker::SetRotation(const Vector3& rotation)
{
    _rotation = rotation;
}

RetroFuturaGUI::Vector2 RetroFuturaGUI::PointMarker::GetSize() const
{
    return _size;
}

RetroFuturaGUI::Vector3 RetroFuturaGUI::PointMarker::GetPosition() const
{
    return _position;
}

RetroFuturaGUI::Vector3 RetroFuturaGUI::PointMarker::GetRotation() const
{
    return _rotation;
}

void RetroFuturaGUI::PointMarker::drawAt(const Vector3& position, const f32 degrees, std::span<const Vector4> lineColors, const f32 growth)
{
    if(!_plane)
        return;

    followStyles();
    _position = position;
    _rotation = Vector3(0.0f, 0.0f, degrees);
    _plane->SetColors(_isLineColorEnabled && !lineColors.empty() ? lineColors : std::span<const Vector4>(GetShownColors(getShownState())));
    drawShape(position, degrees, _size + Vector2(growth));
}

void RetroFuturaGUI::PointMarker::drawShape(const Vector3& position, const f32 degrees, const Vector2& size)
{
    const f32 side { std::min(size._X, size._Y) };
    _plane->SetPosition(position);

    switch(_shape)
    {
        case PointMarkerShape::Circle:
            _plane->SetCornerRadii(Vector4(side * 0.5f));
            _plane->SetSize(Vector2(side));
            _plane->SetRotation(Vector3(0.0f, 0.0f, degrees));
            _plane->Draw();
            return;
        case PointMarkerShape::Square:
            _plane->SetCornerRadii(Vector4(0.0f));
            _plane->SetSize(size);
            _plane->SetRotation(Vector3(0.0f, 0.0f, degrees));
            _plane->Draw();
            return;
        case PointMarkerShape::Diamond:
            _plane->SetCornerRadii(Vector4(0.0f));
            _plane->SetSize(Vector2(side / std::numbers::sqrt2_v<f32>)); //its corners touch the box's edges
            _plane->SetRotation(Vector3(0.0f, 0.0f, degrees + 45.0f));
            _plane->Draw();
            return;
        case PointMarkerShape::TriangleLeft:
            drawTriangle(Vector2(size._Y, size._X), degrees + 90.0f); //on its side, so the box's sides swap.
            return;
        case PointMarkerShape::TriangleRight:
            drawTriangle(Vector2(size._Y, size._X), degrees - 90.0f);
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
            const f32 stroke { std::min(_strokeWidth, side) };
            _plane->SetCornerRadii(Vector4(stroke * 0.5f));
            _plane->SetSize(Vector2(std::max(side * std::numbers::sqrt2_v<f32> - stroke, stroke), stroke));
            _plane->SetRotation(Vector3(0.0f, 0.0f, degrees + 45.0f));
            _plane->Draw();
            _plane->SetRotation(Vector3(0.0f, 0.0f, degrees - 45.0f));
            _plane->Draw();
            return;
        }
    }
}

void RetroFuturaGUI::PointMarker::drawTriangle(const Vector2& size, const f32 degrees)
{
    if(!_plane)
        return;

    _plane->ShowTriangle(true);
    _plane->SetCornerRadii(Vector4(0.0f));
    _plane->SetSize(size);
    _plane->SetRotation(Vector3(0.0f, 0.0f, degrees));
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