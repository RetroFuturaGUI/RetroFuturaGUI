#include "InnerGlowRectangle.hpp"
#include "ShaderManager.hpp"

void RetroFuturaGUI::InnerGlowRectangle::Draw()
{
    if(!_innerGlow)
        return;

    if(!_innerGlow->isDrawn())
        return;

    if(0.0f >= _width)
        return;

    Shader& shader { ShaderManager::GetInnerGlowShader(_innerGlow->_fillType) };
    shader.UseProgram();
    uploadTransform(shader);
    _innerGlow->uploadFill(shader, _shaderFeatureDIP & ShaderFeatures::RoundedCorners);
    shader.SetUniformVec2("uShapeHalfSize", _shapeSize * 0.5f);
    shader.SetUniformFloat("uGlowWidth", _width);
    shader.SetUniformFloat("uRingWidth", _ringWidth);
    shader.SetUniformVec2("uInnerOffset", _offset);
    uploadEdgeCutouts(shader);
    drawEffectQuad();
}