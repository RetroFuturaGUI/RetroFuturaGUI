#include "Plane.hpp"

//Its shape and fill so far. Gaps, glass, rasters, fog, images and masks are yet to come
void RetroFuturaGUI::Plane::Draw()
{
    if(_colors.empty())
        return;

    if(_shaderFeatureDIP & ShaderFeatures::Triangle)
        return; //yet to come

    drawShape(0.0f);
}