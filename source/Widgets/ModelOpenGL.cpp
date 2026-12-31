#include "Model.hpp"
#include "ShaderManager.hpp"
#include "config.hpp"

void RetroFuturaGUI::Model::drawInvisibly(const uSize meshIndex)
{
    if(!_meshes)
        return;

    glColorMask(GL_FALSE, GL_FALSE, GL_FALSE, GL_FALSE);
    (*_meshes)[meshIndex].Draw(_projection.GetProjectionMatrix(), _translationMatrix, Matrix4(), getMeshScaling(meshIndex), MeshPaint { ._UsesTexture = false });
    glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
}

void RetroFuturaGUI::Model::drawWireframe(Wireframe& wireframe, const ModelMesh* owner)
{
    if(!wireframe.IsShown())
        return;

    if(owner && !owner->IsShown())
        return;

    //The lines lie on the surface drawn before, so they win where the depth is the same, and leave it as it is
    i32 depthFunction { GL_LESS };
    uChar writesDepth { GL_TRUE };
    glGetIntegerv(GL_DEPTH_FUNC, &depthFunction);
    glGetBooleanv(GL_DEPTH_WRITEMASK, &writesDepth);
    const bool wasOffset { GL_TRUE == glIsEnabled(GL_POLYGON_OFFSET_FILL) };
    glDepthFunc(GL_LEQUAL);
    glDepthMask(GL_FALSE);
    glEnable(GL_POLYGON_OFFSET_FILL);
    glPolygonOffset(-1.0f, -1.0f);

    Glow& glow { wireframe._glow };
    const f32 glowWidth { glow.getDrawnWidth() };

    if(glow.isDrawn() && 0.0f < glowWidth && !glow.FillStyle::getShownColors().empty())
    {
        Shader& shader { ShaderManager::GetWireframeGlowShader(glow._fillType) };
        shader.UseProgram();
        glow.uploadFill(shader, 0);
        shader.SetUniformFloat("uGlowWidth", glowWidth);
        drawWireframeWith(shader, wireframe, owner);
    }

    if(0.0f < wireframe.getShownWidth() && !wireframe.FillStyle::getShownColors().empty())
    {
        Shader& shader { ShaderManager::GetWireframeShader(wireframe._fillType) };
        shader.UseProgram();
        wireframe.uploadFill(shader, 0);
        drawWireframeWith(shader, wireframe, owner);
    }

    if(!wasOffset)
        glDisable(GL_POLYGON_OFFSET_FILL);

    glDepthMask(writesDepth);
    glDepthFunc(static_cast<GLenum>(depthFunction));
}

void RetroFuturaGUI::Model::drawWireframeWith(Shader& shader, Wireframe& wireframe, const ModelMesh* owner)
{
    if(!_meshes)
        return;

    GLint viewport[4] { 0, 0, 1, 1 };
    glGetIntegerv(GL_VIEWPORT, viewport);
    shader.SetUniformVec4("uViewport", static_cast<f32>(viewport[0]), static_cast<f32>(viewport[1]), static_cast<f32>(viewport[2]), static_cast<f32>(viewport[3]));
    shader.SetUniformFloat("uLineWidth", wireframe.getShownWidth());
    shader.SetUniformFloat("uPixelScale", getPixelScale(static_cast<f32>(viewport[3])));

    for(uSize i { 0 }; _meshes->size() > i; ++i)
    {
        if(!isWireframeOn(i, owner))
            continue;

        (*_meshes)[i].DrawWireframeWith(shader, _projection.GetProjectionMatrix(), _translationMatrix, Matrix4(), getMeshScaling(i)); //turned by the widget's frame
    }
}

f32 RetroFuturaGUI::Model::getPixelScale(const f32 viewportHeight) const
{
    //How far up the screen a step of one pixel goes. What a vanishing point off the middle adds along the view is left out
    const Matrix4& projection { _projection.GetProjectionMatrix() };
    const Vector3 alongView { projection.GetValue(3, 0), projection.GetValue(3, 1), projection.GetValue(3, 2) };
    Vector3 up { projection.GetValue(1, 0), projection.GetValue(1, 1), projection.GetValue(1, 2) };
    const f32 alongViewSquared { alongView.DotProduct(alongView) };

    if(0.0f < alongViewSquared)
        up -= alongView * (up.DotProduct(alongView) / alongViewSquared);

    return up.GetLength() * 0.5f * viewportHeight;
}