#include "FogStyle.hpp"
#include "GxFill.hpp"

RetroFuturaGUI::GxFog RetroFuturaGUI::FogStyle::makeFog()
{
    if(0 == getFogFeatures())
        return GxFog {};

    _fogAnimationOffset += _fogSpeed * _stepClock.TakeSeconds();
    return GxFog { ._Density = _fogDensity.first(_fogDensityCount), ._Noise = _fogNoise, ._Alpha = _fogAlpha, ._Clearing = _fogClearing, ._Offset = _fogAnimationOffset };
}