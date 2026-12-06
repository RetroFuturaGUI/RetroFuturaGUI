#include "Polyline3d.hpp"
#include "ShaderManager.hpp"

RetroFuturaGUI::Polyline3d::Polyline3d(Projection* projection)
    : _projection(*projection)
{
    setupMesh();
}

RetroFuturaGUI::Polyline3d::~Polyline3d()
{
    glDeleteBuffers(1, &_vbo);
}

void RetroFuturaGUI::Polyline3d::SetPoints(std::span<const glm::vec3> points)
{
    _vertexCount = 2 > points.size() ? 0 : points.size() + 2;

    if(0 == _vertexCount)
        return;

    glBindBuffer(GL_ARRAY_BUFFER, _vbo);

    if(_vertexCount > _bufferVertexCount)
    {
        glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(_vertexCount * sizeof(glm::vec3)), nullptr, GL_DYNAMIC_DRAW);
        _bufferVertexCount = _vertexCount;
    }

    // Line3d.vs reads a neighbour beyond each end of a segment, so the first and last points go in twice - where the neighbour
    // coincides, it cuts the end square
    constexpr GLsizeiptr vertexSize { sizeof(glm::vec3) };
    glBufferSubData(GL_ARRAY_BUFFER, 0, vertexSize, &points.front());
    glBufferSubData(GL_ARRAY_BUFFER, vertexSize, static_cast<GLsizeiptr>(points.size_bytes()), points.data());
    glBufferSubData(GL_ARRAY_BUFFER, static_cast<GLintptr>(points.size() + 1) * vertexSize, vertexSize, &points.back());
    glBindBuffer(GL_ARRAY_BUFFER, 0);
}

void RetroFuturaGUI::Polyline3d::SetColor(const glm::vec4& color)
{
    _color = color;
}

const glm::vec4& RetroFuturaGUI::Polyline3d::GetColor() const
{
    return _color;
}

void RetroFuturaGUI::Polyline3d::SetThickness(const f32 thickness)
{
    _thickness = thickness;
}

void RetroFuturaGUI::Polyline3d::SetGlow(const f32 width, const glm::vec4& color)
{
    _glowWidth = width;
    _glowColor = color;
}

void RetroFuturaGUI::Polyline3d::Draw()
{
    if(!_vertexArray)
        return;

    if(0 == _vertexCount)
        return;

    Shader& shader { ShaderManager::GetLine3dShader() };
    shader.UseProgram();
    shader.SetUniformMat4("uProjection", _projection.GetProjectionMatrix());

    GLint viewport[4] { 0, 0, 1, 1 };
    glGetIntegerv(GL_VIEWPORT, viewport);
    shader.SetUniformVec4("uViewport", static_cast<f32>(viewport[0]), static_cast<f32>(viewport[1]), static_cast<f32>(viewport[2]), static_cast<f32>(viewport[3]));

    //As Polyline: the pieces of a turn lie at the same depth, so the stencil, not the depth, keeps each pixel to one fragment per pass
    GLint depthFunction { GL_LESS };
    glGetIntegerv(GL_DEPTH_FUNC, &depthFunction);
    glDepthFunc(GL_LEQUAL);
    glEnable(GL_STENCIL_TEST);
    glStencilMask(0xFF);
    glStencilFunc(GL_EQUAL, 0, 0xFF);
    glStencilOp(GL_KEEP, GL_KEEP, GL_INCR); //a pixel drawn once takes no second fragment

    //A glow fades out to nothing, so it hides nothing drawn after it, behind it, such as another line or marker
    if(0.0f < _glowWidth && 0.0f < _glowColor.a)
    {
        GLboolean writesDepth { GL_TRUE };
        glGetBooleanv(GL_DEPTH_WRITEMASK, &writesDepth);
        glDepthMask(GL_FALSE);
        drawPass(shader, _thickness + _glowWidth * 2.0f, _glowColor, _glowWidth);
        glDepthMask(writesDepth);
    }

    drawPass(shader, _thickness, _color, 0.0f);

    glDisable(GL_STENCIL_TEST);
    glDepthFunc(static_cast<GLenum>(depthFunction));
}

void RetroFuturaGUI::Polyline3d::drawPass(Shader& shader, const f32 thickness, const glm::vec4& color, const f32 glowWidth)
{
    if(!_vertexArray)
        return;

    glClear(GL_STENCIL_BUFFER_BIT); //every pass starts with no pixel drawn
    shader.SetUniformVec4("uColor", color);
    shader.SetUniformFloat("uLineThickness", thickness);
    shader.SetUniformFloat("uGlowWidth", glowWidth);
    shader.SetUniformFloat("uCoreThickness", _thickness);

    if(4 > _vertexCount)
        return;

    _vertexArray->Bind();

    //The fully covered fragments first, then the faded edges into the pixels still free
    for(const i32 band : { 1, 2 })
    {
        shader.SetUniformInt("uCoverageBand", band);
        glDrawArraysInstanced(GL_TRIANGLES, 0, 9, static_cast<GLsizei>(_vertexCount - 3));
    }

    VertexArray::Unbind();
}

void RetroFuturaGUI::Polyline3d::setupMesh()
{
    glGenBuffers(1, &_vbo);

    _vertexArray = std::make_unique<VertexArray>([vbo = _vbo]()
        {
            glBindBuffer(GL_ARRAY_BUFFER, vbo);

            //The same points four times, a point further each: instance i reads the points i to i + 3
            for(GLuint point { 0 }; 4 > point; ++point)
            {
                glEnableVertexAttribArray(point);
                glVertexAttribPointer(point, 3, GL_FLOAT, GL_FALSE, sizeof(glm::vec3), reinterpret_cast<const void*>(point * sizeof(glm::vec3)));
                glVertexAttribDivisor(point, 1);
            }
        });
}