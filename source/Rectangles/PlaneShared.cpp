#include "Plane.hpp"

RetroFuturaGUI::Plane::Plane(Projection* projection)
    : IRectangle(projection)
{
}

void RetroFuturaGUI::Plane::SetBackgroundGaps(const BackgroundGap& gaps)
{
    _backgroundGapData = glm::vec4(
        gaps._Degree,
        gaps._Offset,
        gaps._Length,
        static_cast<f32>(gaps._Repeat)
    );
}

void RetroFuturaGUI::Plane::ShowTriangle(const bool show)
{
    if(show)
        _shaderFeatureDIP |= ShaderFeatures::Triangle;
    else
        _shaderFeatureDIP &= ~ShaderFeatures::Triangle;
}
