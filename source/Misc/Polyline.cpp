#include "Polyline.hpp"
#include "ShaderManager.hpp"
#include "Math.hpp"

RetroFuturaGUI::Polyline::Polyline(Projection* projection)
    : _projection(*projection)
{
    setupMesh();
}

RetroFuturaGUI::Polyline::~Polyline()
{
    glDeleteBuffers(1, &_vbo);
}

void RetroFuturaGUI::Polyline::SetPoints(std::span<const Vector2> points)
{
    _vertexCount = 2 > points.size() ? 0 : points.size() + 2;

    if(0 == _vertexCount)
        return;

    glBindBuffer(GL_ARRAY_BUFFER, _vbo);

    if(_vertexCount > _bufferVertexCount)
    {
        glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(_vertexCount * sizeof(Vector2)), nullptr, GL_DYNAMIC_DRAW);
        _bufferVertexCount = _vertexCount;
    }

    // Line.vs reads a neighbour beyond each end of a segment, so the first and last points go in twice - where the neighbour
    // coincides, it cuts the end square
    constexpr GLsizeiptr vertexSize { sizeof(Vector2) };
    glBufferSubData(GL_ARRAY_BUFFER, 0, vertexSize, &points.front());
    glBufferSubData(GL_ARRAY_BUFFER, vertexSize, static_cast<GLsizeiptr>(points.size_bytes()), points.data());
    glBufferSubData(GL_ARRAY_BUFFER, static_cast<GLintptr>(points.size() + 1) * vertexSize, vertexSize, &points.back());
    glBindBuffer(GL_ARRAY_BUFFER, 0);
}

void RetroFuturaGUI::Polyline::SetSize(const Vector3& size)
{
    _scalingMatrix = Matrix4::Scaling(Vector3(size._X, size._Y, 1.0f));
}

void RetroFuturaGUI::Polyline::SetPosition(const Vector3& position)
{
    _translationMatrix = Matrix4::Translation(position);
}

void RetroFuturaGUI::Polyline::SetRotation(const Vector3& rotation)
{
    _rotationMatrix = Matrix4::Rotation(rotation);
}

void RetroFuturaGUI::Polyline::SetColor(const Vector4& color)
{
    _color = color;
}

const RetroFuturaGUI::Vector4& RetroFuturaGUI::Polyline::GetColor() const
{
    return _color;
}

void RetroFuturaGUI::Polyline::SetThickness(const f32 thickness)
{
    _thickness = thickness;
}

void RetroFuturaGUI::Polyline::Draw()
{
    if(!_vertexArray)
        return;

    if(0 == _vertexCount)
        return;

    Shader& shader { ShaderManager::GetLineFillShader() };
    shader.UseProgram();
    shader.SetUniformMat4("uProjection", _projection.GetProjectionMatrix());
    shader.SetUniformMat4("uPosition", _translationMatrix);
    shader.SetUniformMat4("uScaling", _scalingMatrix);
    shader.SetUniformMat4("uRotation", _rotationMatrix);

    //The pieces of a turn lie at the same depth, so the line draws over its own glow and its pieces pass the depth test
    //against each other; the stencil, not the depth, keeps each pixel to one fragment per pass
    GLint depthFunction { GL_LESS };
    glGetIntegerv(GL_DEPTH_FUNC, &depthFunction);
    glDepthFunc(GL_LEQUAL);
    glEnable(GL_STENCIL_TEST);
    glStencilMask(0xFF);
    glStencilFunc(GL_EQUAL, 0, 0xFF);
    glStencilOp(GL_KEEP, GL_KEEP, GL_INCR); //a pixel drawn once takes no second fragment

    if(0.0f < _glowWidth && 0.0f < _glowColor._A)
        drawPass(shader, _thickness + _glowWidth * 2.0f, _glowColor, _glowWidth);

    drawPass(shader, _thickness, _color, 0.0f);

    glDisable(GL_STENCIL_TEST);
    glDepthFunc(static_cast<GLenum>(depthFunction));
}

void RetroFuturaGUI::Polyline::SetGlow(const f32 width, const Vector4& color)
{
    _glowWidth = width;
    _glowColor = color;
}

void RetroFuturaGUI::Polyline::drawPass(Shader& shader, const f32 thickness, const Vector4& color, const f32 glowWidth)
{
    glClear(GL_STENCIL_BUFFER_BIT); //every pass starts with no pixel drawn
    shader.SetUniformVec4("uColor", color);
    shader.SetUniformFloat("uLineThickness", thickness);
    shader.SetUniformFloat("uGlowWidth", glowWidth);
    shader.SetUniformFloat("uCoreThickness", _thickness);

    //The fully covered fragments first, then the faded edges into the pixels still free, so where pieces of a turn overlap a
    //faded edge never keeps a full fragment out
    //One instance per segment, which Line.vs widens into its quad and bevel: the points around each one, four at a time
    if(4 > _vertexCount)
        return;

    _vertexArray->Bind();

    for(const i32 band : { 1, 2 })
    {
        shader.SetUniformInt("uCoverageBand", band);
        glDrawArraysInstanced(GL_TRIANGLES, 0, 9, static_cast<GLsizei>(_vertexCount - 3));
    }

    VertexArray::Unbind();
}

void RetroFuturaGUI::Polyline::setupMesh()
{
    glGenBuffers(1, &_vbo);

    _vertexArray = std::make_unique<VertexArray>([vbo = _vbo]()
        {
            glBindBuffer(GL_ARRAY_BUFFER, vbo);

            //The same points four times, a point further each: instance i reads the points i to i + 3
            for(GLuint point { 0 }; 4 > point; ++point)
            {
                glEnableVertexAttribArray(point);
                glVertexAttribPointer(point, 2, GL_FLOAT, GL_FALSE, sizeof(Vector2), reinterpret_cast<const void*>(point * sizeof(Vector2)));
                glVertexAttribDivisor(point, 1);
            }
        });
}