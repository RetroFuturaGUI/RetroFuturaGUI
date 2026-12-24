#include "Plane.hpp"
#include "ShaderManager.hpp"

void RetroFuturaGUI::Plane::Draw()
{
    if(_colors.empty())
        return;

    Shader& shader { ShaderManager::GetPlaneShader(_fillType) };
    uploadPlane(shader);
    drawQuad();
}

void RetroFuturaGUI::Plane::uploadPlane(Shader& shader)
{
    //What was drawn behind until now, before this draws over it
    captureWindowBehind(Matrix4(_projection.GetProjectionMatrix() * Shader::GetDrawFrame()) * _translationMatrix * _rotationMatrix * _scalingMatrix);
    shader.UseProgram();
    uploadTransform(shader);
    uploadFill(shader, getFogFeatures());
    shader.SetUniformVec4("uBackgroundGap", _backgroundGapData);
    uploadEdgeCutouts(shader);

    if(0 != getFogFeatures())
        uploadFog(shader);

    uploadImage(shader, _scale);
}
