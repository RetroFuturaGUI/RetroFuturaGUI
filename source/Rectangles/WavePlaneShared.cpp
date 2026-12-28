#include "WavePlane.hpp"

RetroFuturaGUI::WavePlane::WavePlane(Projection* projection)
    : Plane(projection)
{
}

void RetroFuturaGUI::WavePlane::ShowWave(const bool show)
{
    if(show)
        _shaderFeatureDIP |= ShaderFeatures::Wave;
    else
        _shaderFeatureDIP &= ~ShaderFeatures::Wave;
}

void RetroFuturaGUI::WavePlane::SetWaveThickness(const f32 thickness)
{
    _waveThickness = thickness;
}

f32 RetroFuturaGUI::WavePlane::GetWaveThickness() const
{
    return _waveThickness;
}

void RetroFuturaGUI::WavePlane::SetWaveHeight(const f32 height)
{
    _waveHeight = height;
}

f32 RetroFuturaGUI::WavePlane::GetWaveHeight() const
{
    return _waveHeight;
}

void RetroFuturaGUI::WavePlane::SetWaveLength(const f32 length)
{
    _waveLength = length;
}

f32 RetroFuturaGUI::WavePlane::GetWaveLength() const
{
    return _waveLength;
}
