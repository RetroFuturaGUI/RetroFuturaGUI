#include "Plane.hpp"
#include "GxFill.hpp"

//Its shape, its fill and what lies under and over it. Gaps, glass, pixelation and the triangle are yet to come
void RetroFuturaGUI::Plane::Draw()
{
    if(_colors.empty())
        return;

    if(_shaderFeatureDIP & ShaderFeatures::Triangle)
        return; //yet to come

    drawShape(0.0f, makeFog());
}