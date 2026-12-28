#include "WavePlane.hpp"
#include "ShaderManager.hpp"

void RetroFuturaGUI::WavePlane::Draw()
{
    //Hidden. The wave costs nothing. The plain plane's shader has no wave code
    if(!(_shaderFeatureDIP & ShaderFeatures::Wave))
    {
        Plane::Draw();
        return;
    }

    if(_colors.empty())
        return;

    Shader& shader { ShaderManager::GetWavePlaneShader(_fillType) };
    uploadPlane(shader);
    shader.SetUniformFloat("uWaveThickness", _waveThickness);
    shader.SetUniformFloat("uWaveHeight", _waveHeight);
    shader.SetUniformFloat("uWaveLength", _waveLength);
    drawQuad();
}