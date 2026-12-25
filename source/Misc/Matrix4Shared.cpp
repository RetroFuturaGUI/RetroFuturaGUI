#include "Matrix4.hpp"
#include "Math.hpp"
#include <cmath>

//Every renderer gets the same views with OpenGL's depth from -1 to 1. GxDraw brings it to what GX takes

RetroFuturaGUI::Matrix4 RetroFuturaGUI::Matrix4::Orthographic(const f32 left, const f32 right, const f32 bottom, const f32 top, const f32 nearDistance, const f32 farDistance)
{
    Matrix4 result {};
    result.SetValue(0, 0, 2.0f / (right - left));
    result.SetValue(1, 1, 2.0f / (top - bottom));
    result.SetValue(2, 2, -2.0f / (farDistance - nearDistance));
    result.SetValue(0, 3, -(right + left) / (right - left));
    result.SetValue(1, 3, -(top + bottom) / (top - bottom));
    result.SetValue(2, 3, -(farDistance + nearDistance) / (farDistance - nearDistance));
    return result;
}

RetroFuturaGUI::Matrix4 RetroFuturaGUI::Matrix4::Frustum(const f32 left, const f32 right, const f32 bottom, const f32 top, const f32 nearDistance, const f32 farDistance)
{
    Matrix4 result {};
    result.SetValue(0, 0, 2.0f * nearDistance / (right - left));
    result.SetValue(1, 1, 2.0f * nearDistance / (top - bottom));
    result.SetValue(0, 2, (right + left) / (right - left));
    result.SetValue(1, 2, (top + bottom) / (top - bottom));
    result.SetValue(2, 2, -(farDistance + nearDistance) / (farDistance - nearDistance));
    result.SetValue(3, 2, -1.0f);
    result.SetValue(2, 3, -(2.0f * farDistance * nearDistance) / (farDistance - nearDistance));
    result.SetValue(3, 3, 0.0f);
    return result;
}

RetroFuturaGUI::Matrix4 RetroFuturaGUI::Matrix4::Perspective(const f32 degrees, const f32 aspect, const f32 nearDistance, const f32 farDistance)
{
    const f32 halfHeight { std::tan(Math::DegreesToRadians(degrees) / 2.0f) }; //at a distance of 1.
    Matrix4 result {};
    result.SetValue(0, 0, 1.0f / (aspect * halfHeight));
    result.SetValue(1, 1, 1.0f / halfHeight);
    result.SetValue(2, 2, -(farDistance + nearDistance) / (farDistance - nearDistance));
    result.SetValue(3, 2, -1.0f);
    result.SetValue(2, 3, -(2.0f * farDistance * nearDistance) / (farDistance - nearDistance));
    result.SetValue(3, 3, 0.0f);
    return result;
}

RetroFuturaGUI::Matrix4 RetroFuturaGUI::Matrix4::LookAt(const Vector3& eye, const Vector3& target, const Vector3& up)
{
    const Vector3
        forward { (target - eye).GetNormalized() },
        side { forward.CrossProduct(up).GetNormalized() },
        upright { side.CrossProduct(forward) };

    return Matrix4(
        Vector4(side._X, upright._X, -forward._X, 0.0f),
        Vector4(side._Y, upright._Y, -forward._Y, 0.0f),
        Vector4(side._Z, upright._Z, -forward._Z, 0.0f),
        Vector4(-side.DotProduct(eye), -upright.DotProduct(eye), forward.DotProduct(eye), 1.0f));
}

RetroFuturaGUI::Vector3 RetroFuturaGUI::Matrix4::GetRotation() const
{
    //Z is read first and X from what is left once Z is undone, so a Y of 90 degrees still gives a turn that is right
    const f32
        angleZ { std::atan2(GetValue(1, 0), GetValue(0, 0)) },
        cosineY { std::hypot(GetValue(2, 1), GetValue(2, 2)) },
        angleY { std::atan2(-GetValue(2, 0), cosineY) },
        sineZ { std::sin(angleZ) },
        cosineZ { std::cos(angleZ) },
        angleX { std::atan2(sineZ * GetValue(0, 2) - cosineZ * GetValue(1, 2), cosineZ * GetValue(1, 1) - sineZ * GetValue(0, 1)) };
    return Math::RadiansToDegrees(Vector3(angleX, angleY, angleZ));
}

RetroFuturaGUI::Matrix3 RetroFuturaGUI::Matrix4::GetMatrix3() const
{
    const auto column = [this](const uSize index) { return Vector3(GetValue(0, index), GetValue(1, index), GetValue(2, index)); };
    return Matrix3(column(0), column(1), column(2));
}