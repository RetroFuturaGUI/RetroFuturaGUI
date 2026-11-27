#include "ShapeCut.hpp"
#include "ShaderManager.hpp"
#include <algorithm>

RetroFuturaGUI::ShapeCut::ShapeCut(Projection* projection)
    : IRectangle(projection)
{
}

void RetroFuturaGUI::ShapeCut::Draw()
{
    if(0 == _shapeCount)
        return;

    std::array<glm::vec4, _maxShapeCount>
        boxes {},
        cornerRadii {};
    i32 cutCorners { 0 }; //four bits per shape

    for(uSize shape { 0 }; shape < _shapeCount; ++shape)
    {
        boxes[shape] = glm::vec4(_shapes[shape]._Center - glm::vec2(_position), _shapes[shape]._Size * 0.5f);
        cornerRadii[shape] = _shapes[shape]._CornerRadii;
        cutCorners |= static_cast<i32>(_shapes[shape]._CutCorners) << (4 * shape);
    }

    Shader& shader { ShaderManager::GetShapeCutShader() };
    shader.UseProgram();
    uploadTransform(shader);
    shader.SetUniformInt("uShapeCount", static_cast<i32>(_shapeCount));
    shader.SetUniformVec4("uShapeBoxes", &boxes[0][0], static_cast<u32>(_shapeCount));
    shader.SetUniformVec4("uShapeCornerRadii", &cornerRadii[0][0], static_cast<u32>(_shapeCount));
    shader.SetUniformInt("uShapeCutCorners", cutCorners);

    //Multiplies what is there by the coverage written, color and alpha alike, so the premultiplied colors stay premultiplied
    i32
        sourceColor { GL_SRC_ALPHA },
        destinationColor { GL_ONE_MINUS_SRC_ALPHA },
        sourceAlpha { GL_ONE },
        destinationAlpha { GL_ONE_MINUS_SRC_ALPHA };
    GLboolean writesDepth { GL_TRUE };
    glGetIntegerv(GL_BLEND_SRC_RGB, &sourceColor);
    glGetIntegerv(GL_BLEND_DST_RGB, &destinationColor);
    glGetIntegerv(GL_BLEND_SRC_ALPHA, &sourceAlpha);
    glGetIntegerv(GL_BLEND_DST_ALPHA, &destinationAlpha);
    glGetBooleanv(GL_DEPTH_WRITEMASK, &writesDepth);
    const bool testsDepth { GL_TRUE == glIsEnabled(GL_DEPTH_TEST) };

    glBlendFuncSeparate(GL_ZERO, GL_SRC_ALPHA, GL_ZERO, GL_SRC_ALPHA);
    glDisable(GL_DEPTH_TEST);
    glDepthMask(GL_FALSE);
    drawQuad();

    glDepthMask(writesDepth);

    if(testsDepth)
        glEnable(GL_DEPTH_TEST);

    glBlendFuncSeparate(static_cast<GLenum>(sourceColor), static_cast<GLenum>(destinationColor), static_cast<GLenum>(sourceAlpha), static_cast<GLenum>(destinationAlpha));
}

void RetroFuturaGUI::ShapeCut::SetShapes(std::span<const CutShape> shapes)
{
    _shapeCount = std::min(shapes.size(), _maxShapeCount);
    std::copy_n(shapes.begin(), _shapeCount, _shapes.begin());
}