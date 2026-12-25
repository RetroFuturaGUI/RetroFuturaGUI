#include "Projection.hpp"
#include <algorithm>
#include <cmath>

using namespace RetroFuturaGUI;

Projection::Projection(const f32 width, const f32 height)
: _resolution(width, height)
{
    setProjectionMatrix();
}

const Matrix4& Projection::GetProjectionMatrix() const
{
    if(_viewOverride)
        return *_viewOverride;

    return _projectionMatrix;
}

void Projection::UpdateProjectionMatrix(const f32 width, const f32 height)
{
    _resolution._X = width;
    _resolution._Y = height;
    setProjectionMatrix();
}

const Vector2& Projection::GetResolution() const
{
    return _resolution;
}

void Projection::SetPerspective(const f32 viewingDistance, const std::optional<Vector2>& vanishingPoint, const std::optional<f32>& farDistance)
{
    _mode = ProjectionMode::Perspective;
    _viewingDistance = std::max(viewingDistance, 1.0f);
    _vanishingPoint = vanishingPoint;
    _farDistance = farDistance;
    _depth = _perspectiveDepth;
    setProjectionMatrix();
}

void Projection::SetOrthographic()
{
    _mode = ProjectionMode::Orthographic;
    _depth = _orthographicDepth;
    setProjectionMatrix();
}

ProjectionMode Projection::GetMode() const
{
    return _mode;
}

f32 Projection::GetViewingDistance() const
{
    return _viewingDistance;
}

std::optional<Vector3> Projection::GetEyePosition() const
{
    if(ProjectionMode::Orthographic == _mode)
        return std::nullopt;

    return Vector3(_vanishingPoint.value_or(_resolution * 0.5f), _viewingDistance);
}

Vector3 Projection::GetTowardEye(const Vector3& point) const
{
    const Matrix4& matrix { GetProjectionMatrix() };
    const auto row = [&matrix](const uSize index) { return Vector4(matrix.GetValue(index, 0), matrix.GetValue(index, 1), matrix.GetValue(index, 2), matrix.GetValue(index, 3)); };
    const Vector4 eye { crossProduct(row(0), row(1), row(3)) };

    if(std::abs(eye._W) <= 1e-6f * eye.GetXYZ().GetLength())
        return eye.GetXYZ(); //orthographic: the eye lies infinitely far along it

    return eye.GetXYZ() / eye._W - point;
}

Vector4 Projection::crossProduct(const Vector4& first, const Vector4& second, const Vector4& third)
{
    const auto determinant = [](const Vector3& a, const Vector3& b, const Vector3& c) { return a.DotProduct(b.CrossProduct(c)); };

    return Vector4(
         determinant(Vector3(first._Y, first._Z, first._W), Vector3(second._Y, second._Z, second._W), Vector3(third._Y, third._Z, third._W)),
        -determinant(Vector3(first._X, first._Z, first._W), Vector3(second._X, second._Z, second._W), Vector3(third._X, third._Z, third._W)),
         determinant(Vector3(first._X, first._Y, first._W), Vector3(second._X, second._Y, second._W), Vector3(third._X, third._Y, third._W)),
        -determinant(Vector3(first._X, first._Y, first._Z), Vector3(second._X, second._Y, second._Z), Vector3(third._X, third._Y, third._Z)));
}

void Projection::setProjectionMatrix()
{
    if(ProjectionMode::Orthographic == _mode)
    {
        _projectionMatrix = Matrix4::Orthographic(
            0.0f, _resolution._X,
            0.0f, _resolution._Y,
            -_depth, _depth
        );

        return;
    }

    // The eye looks at the vanishing point from viewingDistance in front of the screen plane. The view seen there spans the
    // window exactly, so z = 0 stays pixel-exact. Near and far keep the small stacking steps apart in the depth buffer
    const Vector2 vanishingPoint { _vanishingPoint.value_or(_resolution * 0.5f) };
    const f32
        nearDistance { _viewingDistance * 0.25f },
        farDistance { std::max(_farDistance.value_or(_viewingDistance * 10.0f), nearDistance * 2.0f) },
        toNearPlane { nearDistance / _viewingDistance };

    _projectionMatrix = Matrix4::Frustum(
            -vanishingPoint._X * toNearPlane, (_resolution._X - vanishingPoint._X) * toNearPlane,
            -vanishingPoint._Y * toNearPlane, (_resolution._Y - vanishingPoint._Y) * toNearPlane,
            nearDistance, farDistance)
        * Matrix4::Translation(Vector3(-vanishingPoint, -_viewingDistance));
}