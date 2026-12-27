#include "GlowRectangle.hpp"
#include "ShaderManager.hpp"

void RetroFuturaGUI::GlowRectangle::Draw()
{
    if(!_glow)
        return;

    if(!_glow->isDrawn())
        return;

    if(0.0f >= _width)
        return;

    Shader& shader { ShaderManager::GetGlowShader(_glow->_fillType) };
    shader.UseProgram();
    uploadTransform(shader);
    _glow->uploadFill(shader, _shaderFeatureDIP & ShaderFeatures::RoundedCorners);
    shader.SetUniformVec2("uShapeHalfSize", _shapeSize * 0.5f);
    shader.SetUniformFloat("uGlowWidth", _width);
    shader.SetUniformFloat("uRingWidth", _ringWidth);
    shader.SetUniformInt("uGlowInward", GlowEdge::Inner == _edge ? 1 : 0);
    shader.SetUniformFloat("uCasterOpacity", _casterOpacity);
    drawEffectQuad();
}