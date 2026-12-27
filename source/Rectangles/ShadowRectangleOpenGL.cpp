#include "ShadowRectangle.hpp"
#include "ShaderManager.hpp"

void RetroFuturaGUI::ShadowRectangle::Draw()
{
    if(!_shadow)
        return;

    if(!_shadow->IsShown())
        return;

    Shader& shader { ShaderManager::GetShadowShader(_shadow->_fillType) };
    shader.UseProgram();
    uploadTransform(shader);
    _shadow->uploadFill(shader, _shaderFeatureDIP & ShaderFeatures::RoundedCorners);
    shader.SetUniformVec2("uShapeHalfSize", _shapeSize * 0.5f);
    shader.SetUniformFloat("uShadowBlur", _blur);
    shader.SetUniformFloat("uRingWidth", _ringWidth);
    drawEffectQuad();
}