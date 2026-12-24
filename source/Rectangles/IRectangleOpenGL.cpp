#include "IRectangle.hpp"
#include "Math.hpp"
#include <cmath>

void RetroFuturaGUI::IRectangle::uploadTransform(Shader& shader)
{
    updateShownCornerRadii();
    shader.SetUniformMat4("uProjection", _projection.GetProjectionMatrix());
    shader.SetUniformMat4("uPosition", _translationMatrix);
    shader.SetUniformMat4("uScaling", _scalingMatrix);
    shader.SetUniformMat4("uRotation", _rotationMatrix);
    shader.SetUniformFloat("uSkew", std::tan(Math::DegreesToRadians(_skew)));
    shader.SetUniformVec2("uScale", _scale);

    if(_shaderFeatureDIP & ShaderFeatures::RoundedCorners)
    {
        shader.SetUniformVec4("uCornerRadii", _shownCornerRadii);
        shader.SetUniformInt("uCutCorners", static_cast<i32>(_cutCorners));
    }
}

void RetroFuturaGUI::IRectangle::uploadEdgeCutouts(Shader& shader) const
{
    shader.SetUniformInt("uEdgeCutoutCount", static_cast<i32>(_edgeCutouts.size()));
    shader.SetUniformFloat("uEdgeCutoutDepth", _edgeCutoutDepth);

    if(_edgeCutouts.empty())
        return;

    shader.SetUniformVec4("uEdgeCutouts", &_edgeCutouts[0][0], static_cast<u32>(_edgeCutouts.size()));
}

void RetroFuturaGUI::IRectangle::drawQuad()
{
    if(!_quadVertexArray)
        return;

    _quadVertexArray->Bind();
    glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, nullptr);
    VertexArray::Unbind();
}

void RetroFuturaGUI::IRectangle::drawEffectQuad()
{
    //An effect lies a hair behind or in front of its caster, closer than the depth buffer tells apart once tilted. It draws
    //right before or after the caster, so the order alone layers them. The offset keeps one drawn after over the caster
    GLboolean writesDepth { GL_TRUE };
    glGetBooleanv(GL_DEPTH_WRITEMASK, &writesDepth);
    const bool wasOffset { GL_TRUE == glIsEnabled(GL_POLYGON_OFFSET_FILL) };

    glDepthMask(GL_FALSE);
    glEnable(GL_POLYGON_OFFSET_FILL);
    glPolygonOffset(-1.0f, -1.0f);
    drawQuad();

    if(!wasOffset)
        glDisable(GL_POLYGON_OFFSET_FILL);

    glDepthMask(writesDepth);
}

void RetroFuturaGUI::IRectangle::createQuad()
{
    glGenBuffers(1, &_quadVbo);
    glBindBuffer(GL_ARRAY_BUFFER, _quadVbo);
    glBufferData(GL_ARRAY_BUFFER, sizeof(_quadVertices), _quadVertices, GL_STATIC_DRAW);

    //Filled through GL_ARRAY_BUFFER, since the GL_ELEMENT_ARRAY_BUFFER binding belongs to whichever VAO is bound
    glGenBuffers(1, &_quadEbo);
    glBindBuffer(GL_ARRAY_BUFFER, _quadEbo);
    glBufferData(GL_ARRAY_BUFFER, sizeof(_quadIndices), _quadIndices, GL_STATIC_DRAW);
    glBindBuffer(GL_ARRAY_BUFFER, 0);

    _quadVertexArray = std::make_unique<VertexArray>([vbo = _quadVbo, ebo = _quadEbo]()
        {
            glBindBuffer(GL_ARRAY_BUFFER, vbo);
            glEnableVertexAttribArray(0);
            glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(f32), nullptr);
            glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo);
        });
}

void RetroFuturaGUI::IRectangle::deleteQuad()
{
    _quadVertexArray.reset();
    glDeleteBuffers(1, &_quadVbo);
    glDeleteBuffers(1, &_quadEbo);
    _quadVbo = 0;
    _quadEbo = 0;
}
