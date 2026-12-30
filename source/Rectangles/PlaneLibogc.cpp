#include "Plane.hpp"
#include "GxFade.hpp"
#include "GxFill.hpp"
#include "GxGaps.hpp"

//Its shape, its fill and what lies under and over it, and its gaps. Glass, pixelation and the triangle are yet to come
void RetroFuturaGUI::Plane::Draw()
{
    if(_colors.empty())
        return;

    if(_shaderFeatureDIP & ShaderFeatures::Triangle)
        return; //yet to come

    GxFill fill { makeFill(_scale) };
    fill._Fog = makeFog();
    drawShape(_scale, 0.0f, GxFade {}, fill, makeGaps());
}

RetroFuturaGUI::GxGaps RetroFuturaGUI::Plane::makeGaps() const
{
    return GxGaps
    { 
        ._Edges = _edgeCutouts,
        ._Depth = _edgeCutoutDepth, 
        ._Across = _backgroundGapData 
    };
}