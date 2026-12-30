#include "WavePlane.hpp"
#include "GxFade.hpp"
#include "GxFill.hpp"
#include "GxGaps.hpp"
#include <algorithm>

void RetroFuturaGUI::WavePlane::Draw()
{
    if(!(_shaderFeatureDIP & ShaderFeatures::Wave))
    {
        Plane::Draw();
        return;
    }

    if(_colors.empty())
        return;

    GxFill fill { makeFill(_scale) };
    fill._Fog = makeFog();
    fill._Wave = GxWave { ._Thickness = _waveThickness, ._Height = _waveHeight, ._Length = std::max(_waveLength, 1.0f) };
    drawShape(_scale, 0.0f, GxFade {}, fill, makeGaps());
}