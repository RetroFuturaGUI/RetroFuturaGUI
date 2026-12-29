#include "ColorField.hpp"
#include "ShaderManager.hpp"

void RetroFuturaGUI::ColorField::Draw()
{
    Shader& shader { ShaderManager::GetColorFieldShader(_shape) };
    shader.UseProgram();
    uploadTransform(shader);
    shader.SetUniformFloat("uBrightness", _brightness);
    drawQuad();
}