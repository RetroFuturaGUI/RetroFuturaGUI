/* The colors of ColorField.fs as triangles. Toward white they change evenly and they do this between six of the hues.
   Corners with the right colors give the right colors in between
*/
#include "ColorField.hpp"
#include "Math.hpp"
#include "Shader.hpp"
#include <algorithm>
#include <cmath>

void RetroFuturaGUI::ColorField::Draw()
{
    if(0.0f >= _scale._X || 0.0f >= _scale._Y)
        return;

    _vertices.clear();

    if(ColorFieldShape::Circle == _shape)
        addCircle();
    else
        addSquare();

    GxDraw::DrawColorTriangles
    (
        _projection.GetProjectionMatrix(),
        Matrix4(Shader::GetDrawFrame()) * _translationMatrix * _rotationMatrix,
        _vertices,
        _brightness
    );
}

RetroFuturaGUI::Vector4 RetroFuturaGUI::ColorField::getColor(const f32 hue, const f32 saturation)
{
    return Vector4(Vector3::Interpolate(Vector3(1.0f), GetHueColor(hue), saturation), 1.0f);
}

void RetroFuturaGUI::ColorField::addQuad(const GxDraw::ColorVertex& first, const GxDraw::ColorVertex& second, const GxDraw::ColorVertex& third, const GxDraw::ColorVertex& fourth)
{
    _vertices.insert(_vertices.end(), { first, second, third, first, third, fourth });
}

void RetroFuturaGUI::ColorField::addCircle()
{
    //Sized by the shorter side. Its rim fades out over the last pixel
    const f32
        radius { 0.5f * std::min(_scale._X, _scale._Y) },
        solidRadius { std::max(radius - 1.0f, 0.0f) };
    const auto getVertex = [](const uSize step, const f32 distance, const Vector4& color)
    {
        const f32 angle { static_cast<f32>(step) / static_cast<f32>(_hueStepCount) * static_cast<f32>(Math::Tau) };
        return GxDraw::ColorVertex { ._Position = Vector2(std::cos(angle), std::sin(angle)) * distance, ._Color = color };
    };
    const GxDraw::ColorVertex middle { ._Position = Vector2(0.0f), ._Color = Vector4(1.0f) };

    for(uSize step { 0 }; step < _hueStepCount; ++step)
    {
        const Vector4
            color { getColor(static_cast<f32>(step) / static_cast<f32>(_hueStepCount), solidRadius / radius) },
            nextColor { getColor(static_cast<f32>(step + 1) / static_cast<f32>(_hueStepCount), solidRadius / radius) };
        const GxDraw::ColorVertex
            solid { getVertex(step, solidRadius, color) },
            nextSolid { getVertex(step + 1, solidRadius, nextColor) };
        _vertices.insert(_vertices.end(), { middle, solid, nextSolid });
        addQuad(solid, getVertex(step, radius, Vector4(color.GetXYZ(), 0.0f)), getVertex(step + 1, radius, Vector4(nextColor.GetXYZ(), 0.0f)), nextSolid);
    }
}

void RetroFuturaGUI::ColorField::addSquare()
{
    //Hue from left to right white at the bottom
    const auto getVertex = [this](const uSize step, const f32 saturation)
    {
        const f32 hue { static_cast<f32>(step) / static_cast<f32>(_hueStepCount) };
        return GxDraw::ColorVertex { ._Position = Vector2(hue - 0.5f, saturation - 0.5f) * _scale, ._Color = getColor(hue, saturation) };
    };

    for(uSize step { 0 }; step < _hueStepCount; ++step)
        addQuad(getVertex(step, 0.0f), getVertex(step + 1, 0.0f), getVertex(step + 1, 1.0f), getVertex(step, 1.0f));
}