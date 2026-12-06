#include "Plane.hpp"
#include "ShaderManager.hpp"
#include <algorithm>

RetroFuturaGUI::Plane::Plane(Projection* projection)
    : IRectangle(projection)
{
}

void RetroFuturaGUI::Plane::Draw()
{
    if(_colors.empty())
        return;

    Shader& shader { ShaderManager::GetPlaneShader(_fillType) };
    uploadPlane(shader);
    drawQuad();
}

void RetroFuturaGUI::Plane::SetBackgroundGaps(const BackgroundGap& gaps)
{
    _backgroundGapData = glm::vec4(
        gaps._Degree,
        gaps._Offset,
        gaps._Length,
        static_cast<f32>(gaps._Repeat)
    );
}

void RetroFuturaGUI::Plane::ShowTriangle(const bool show)
{
    if(show)
        _shaderFeatureDIP |= ShaderFeatures::Triangle;
    else
        _shaderFeatureDIP &= ~ShaderFeatures::Triangle;
}

void RetroFuturaGUI::Plane::uploadPlane(Shader& shader)
{
    //What was drawn behind until now, before this draws over it
    captureWindowBehind(_projection.GetProjectionMatrix() * Shader::GetDrawFrame() * _translationMatrix * _rotationMatrix * _scalingMatrix);
    shader.UseProgram();
    uploadTransform(shader);
    uploadFill(shader, getFogFeatures());
    shader.SetUniformVec4("uBackgroundGap", _backgroundGapData);
    uploadEdgeCutouts(shader);

    if(0 != getFogFeatures())
        uploadFog(shader);

    uploadImage(shader, _scale);
}