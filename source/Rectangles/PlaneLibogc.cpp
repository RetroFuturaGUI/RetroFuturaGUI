#include "Plane.hpp"
#include "GxDraw.hpp"

//A flat rectangle in the first color so far. Gradients, rounded corners, glass, rasters, fog and images are still to come
void RetroFuturaGUI::Plane::Draw()
{
    if(_colors.empty())
        return;

    const std::span<const glm::vec4> colors { getDrawnColors() };

    if(colors.empty())
        return;

    GxDraw::DrawRectangle(_projection.GetProjectionMatrix(), Matrix4(Shader::GetDrawFrame()) * _translationMatrix * _rotationMatrix * _scalingMatrix, colors.front());
}
