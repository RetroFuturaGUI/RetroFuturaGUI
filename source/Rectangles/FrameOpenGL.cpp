#include "Frame.hpp"
#include "ShaderManager.hpp"

void RetroFuturaGUI::Frame::Draw()
{
    if(_colors.empty())
        return;

    Shader& shader { ShaderManager::GetFrameShader(_fillType) };
    shader.UseProgram();
    uploadTransform(shader);
    uploadFill(shader, 0);
    uploadImage(shader, _scale);
    shader.SetUniformFloat("uBorderWidth", _borderWidth);
    shader.SetUniformInt("uBorderGapCount", static_cast<i32>(_borderGapCount));

    if(0 < _borderGapCount)
        shader.SetUniformVec4("uBorderGaps", &_borderGapData[0][0], static_cast<u32>(_borderGapCount));

    drawQuad();
}