#include "Polyline3d.hpp"
#include "ShaderManager.hpp"
#include <algorithm>

RetroFuturaGUI::Polyline3d::Polyline3d(Projection* projection)
    : _projection(*projection)
{
    setupMesh();
}

RetroFuturaGUI::Polyline3d::~Polyline3d()
{
    glDeleteBuffers(1, &_vbo);
    glDeleteBuffers(1, &_heightVbo);
}

void RetroFuturaGUI::Polyline3d::SetPoints(std::span<const glm::vec3> points)
{
    SetPoints(points, std::span<const f32> {});
}

void RetroFuturaGUI::Polyline3d::SetPoints(std::span<const glm::vec3> points, std::span<const f32> heights)
{
    _vertexCount = 2 > points.size() ? 0 : points.size() + 2;

    if(0 == _vertexCount)
        return;

    //The heights go first, laid out as the points below, so both buffers grow together
    _uploadedHeights.assign(_vertexCount, 0.0f);

    if(heights.size() == points.size())
    {
        std::copy(heights.begin(), heights.end(), _uploadedHeights.begin() + 1);
        _uploadedHeights.front() = heights.front();
        _uploadedHeights.back() = heights.back();
    }

    glBindBuffer(GL_ARRAY_BUFFER, _heightVbo);

    if(_vertexCount > _bufferVertexCount)
        glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(_vertexCount * sizeof(f32)), _uploadedHeights.data(), GL_DYNAMIC_DRAW);
    else
        glBufferSubData(GL_ARRAY_BUFFER, 0, static_cast<GLsizeiptr>(_vertexCount * sizeof(f32)), _uploadedHeights.data());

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

void RetroFuturaGUI::Polyline3d::SetColorMap(std::span<const glm::vec4> colors, const glm::vec2& range)
{
    _colorMap.assign(colors.begin(), colors.begin() + static_cast<std::ptrdiff_t>((std::min)(colors.size(), uSize { 255 })));
    _colorRange = range;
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

    const bool usesColorMap { !_colorMap.empty() };
    Shader& shader { usesColorMap ? ShaderManager::GetLine3dColorMapShader() : ShaderManager::GetLine3dShader() };
    shader.UseProgram();
    shader.SetUniformMat4("uProjection", _projection.GetProjectionMatrix());

    if(usesColorMap)
    {
        shader.SetUniformVec4("uColors", &_colorMap[0][0], static_cast<u32>(_colorMap.size()));
        shader.SetUniformInt("uNumColors", static_cast<i32>(_colorMap.size()));
        shader.SetUniformVec2("uColorRange", _colorRange);
    }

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

    if(0.0f < glowWidth)
    {
        //The strongest glow first, a band of coverage at a time, so a pixel takes the strongest any piece gives it
        shader.SetUniformInt("uCoverageBand", 3);

        for(i32 band { 0 }; _glowBandCount > band; ++band)
        {
            const f32 top { 1.0f - static_cast<f32>(band) / static_cast<f32>(_glowBandCount) };
            shader.SetUniformVec2("uCoverageRange", top - 1.0f / static_cast<f32>(_glowBandCount), 0 == band ? 2.0f : top); //the first band takes full coverage too.
            glDrawArraysInstanced(GL_TRIANGLES, 0, 9, static_cast<GLsizei>(_vertexCount - 3));
        }
    }
    else
    {
        //The fully covered fragments first, then the faded edges into the pixels still free
        for(const i32 band : { 1, 2 })
        {
            shader.SetUniformInt("uCoverageBand", band);
            glDrawArraysInstanced(GL_TRIANGLES, 0, 9, static_cast<GLsizei>(_vertexCount - 3));
        }
    }

    VertexArray::Unbind();
}

void RetroFuturaGUI::Polyline3d::setupMesh()
{
    glGenBuffers(1, &_vbo);
    glGenBuffers(1, &_heightVbo);

    _vertexArray = std::make_unique<VertexArray>([vbo = _vbo, heightVbo = _heightVbo]()
        {
            glBindBuffer(GL_ARRAY_BUFFER, vbo);

            //The same points four times, a point further each: instance i reads the points i to i + 3
            for(GLuint point { 0 }; 4 > point; ++point)
            {
                glEnableVertexAttribArray(point);
                glVertexAttribPointer(point, 3, GL_FLOAT, GL_FALSE, sizeof(glm::vec3), reinterpret_cast<const void*>(point * sizeof(glm::vec3)));
                glVertexAttribDivisor(point, 1);
            }

            //The heights of the segment's own two points, the second and third the instance reads
            glBindBuffer(GL_ARRAY_BUFFER, heightVbo);

            for(GLuint point { 1 }; 3 > point; ++point)
            {
                const GLuint location { 3 + point };
                glEnableVertexAttribArray(location);
                glVertexAttribPointer(location, 1, GL_FLOAT, GL_FALSE, sizeof(f32), reinterpret_cast<const void*>(point * sizeof(f32)));
                glVertexAttribDivisor(location, 1);
            }
        });
}