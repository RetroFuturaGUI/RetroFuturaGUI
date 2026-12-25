#include "Surface3dGraph.hpp"
#include "ShaderManager.hpp"
#include <algorithm>
#include <array>
#include <cstddef>
#include <limits>
#include <cmath>

RetroFuturaGUI::Surface3dGraph::Surface3dGraph(std::string_view name, Projection* projection, IHierarchyNode* parentWidget, const WidgetTypeID parentWidgetTypeID, Surface* parentWindow)
    : I3dGraph(name, projection, parentWidget, parentWidgetTypeID, parentWindow)
{
    _widgetTypeID = WidgetTypeID::Surface3dGraph;

    //Deep blue in the lows through teal to a warm yellow in the highs
    _colorMap.SetBuiltInColors(styleKey(), std::array
    {
        Vector4(0.12f, 0.07f, 0.38f, 1.0f),
        Vector4(0.10f, 0.42f, 0.86f, 1.0f),
        Vector4(0.16f, 0.82f, 0.74f, 1.0f),
        Vector4(0.98f, 0.90f, 0.38f, 1.0f)
    });
    _gridLines.SetBuiltInColors(styleKey(), std::array { Vector4(1.0f, 1.0f, 1.0f, 0.35f) });
    _gridLines.SetBuiltInWidth(styleKey(), 1.0f);
    useSubPartFlavors(_colorMap, StylePart::ColorMap);
    useSubPartFlavors(_gridLines, StylePart::GridLines);
    setupMesh();
}

RetroFuturaGUI::Surface3dGraph::~Surface3dGraph()
{
    glDeleteBuffers(1, &_vbo);
    glDeleteBuffers(1, &_ebo);
}

void RetroFuturaGUI::Surface3dGraph::Draw()
{
    updateMesh(); //every frame, as the data isn't owned and may change in place
    drawSurface();
    drawGridLines();
}

void RetroFuturaGUI::Surface3dGraph::SetData(std::span<const f32> heights, const uSize columnCount)
{
    _heights = heights;
    _columnCount = columnCount;
}

void RetroFuturaGUI::Surface3dGraph::SetData(const ValueGrid& grid)
{
    SetData(grid._Values, grid._ColumnCount);
}

uSize RetroFuturaGUI::Surface3dGraph::GetColumnCount() const
{
    return _columnCount;
}

uSize RetroFuturaGUI::Surface3dGraph::GetRowCount() const
{
    if(0 == _columnCount)
        return 0;

    return _heights.size() / _columnCount;
}

void RetroFuturaGUI::Surface3dGraph::SetGridRange(const Vector2& xRange, const Vector2& zRange)
{
    _xRange = xRange;
    _zRange = zRange;
}

const RetroFuturaGUI::Vector2& RetroFuturaGUI::Surface3dGraph::GetXRange() const
{
    return _xRange;
}

const RetroFuturaGUI::Vector2& RetroFuturaGUI::Surface3dGraph::GetZRange() const
{
    return _zRange;
}

void RetroFuturaGUI::Surface3dGraph::SetColorRange(const Vector2& range)
{
    _fixedColorRange = range;
}

void RetroFuturaGUI::Surface3dGraph::FollowDataColorRange()
{
    _fixedColorRange.reset();
}

RetroFuturaGUI::Vector2 RetroFuturaGUI::Surface3dGraph::GetColorRange() const
{
    return _fixedColorRange.value_or(_dataRange);
}

RetroFuturaGUI::ColorMap& RetroFuturaGUI::Surface3dGraph::GetColorMap()
{
    return _colorMap;
}

const RetroFuturaGUI::ColorMap& RetroFuturaGUI::Surface3dGraph::GetColorMap() const
{
    return _colorMap;
}

RetroFuturaGUI::GridLines& RetroFuturaGUI::Surface3dGraph::GetGridLines()
{
    return _gridLines;
}

const RetroFuturaGUI::GridLines& RetroFuturaGUI::Surface3dGraph::GetGridLines() const
{
    return _gridLines;
}

RetroFuturaGUI::Displacement& RetroFuturaGUI::Surface3dGraph::GetDisplacement()
{
    return _displacement;
}

const RetroFuturaGUI::Displacement& RetroFuturaGUI::Surface3dGraph::GetDisplacement() const
{
    return _displacement;
}

void RetroFuturaGUI::Surface3dGraph::setupMesh()
{
    glGenBuffers(1, &_vbo);
    glGenBuffers(1, &_ebo);

    _vertexArray = std::make_unique<VertexArray>([vbo = _vbo, ebo = _ebo]()
        {
            glBindBuffer(GL_ARRAY_BUFFER, vbo);
            glEnableVertexAttribArray(0);
            glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(SurfaceVertex), reinterpret_cast<const void*>(offsetof(SurfaceVertex, _Position)));
            glEnableVertexAttribArray(1);
            glVertexAttribPointer(1, 1, GL_FLOAT, GL_FALSE, sizeof(SurfaceVertex), reinterpret_cast<const void*>(offsetof(SurfaceVertex, _Height)));
            glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo); //kept by the VAO
        });
}

void RetroFuturaGUI::Surface3dGraph::updateMesh()
{
    const uSize
        columnCount { _columnCount },
        rowCount { GetRowCount() };

    if(2 > columnCount || 2 > rowCount)
    {
        _indexCount = 0;
        return;
    }

    const uSize vertexCount { rowCount * columnCount };
    const bool isDisplaced { _displacement.isMoving() };
    _vertices.resize(vertexCount);
    _dataRange = Vector2(std::numeric_limits<f32>::max(), std::numeric_limits<f32>::lowest());

    for(uSize row { 0 }; row < rowCount; ++row)
    {
        const f32 z { std::lerp(_zRange._X, _zRange._Y, static_cast<f32>(row) / static_cast<f32>(rowCount - 1)) };

        for(uSize column { 0 }; column < columnCount; ++column)
        {
            const uSize index { row * columnCount + column };
            const Vector2 place { static_cast<f32>(column) / static_cast<f32>(columnCount - 1), static_cast<f32>(row) / static_cast<f32>(rowCount - 1) };
            const f32
                x { std::lerp(_xRange._X, _xRange._Y, place._X) },
                height { _heights[index] + (isDisplaced ? _displacement.offsetAt(place) : 0.0f) }; //raised as it is laid out, the data untouched.
            _vertices[index] = SurfaceVertex { ._Position = valueToLayout(Vector3(x, height, z)), ._Height = height };
            _dataRange = Vector2((std::min)(_dataRange._X, height), (std::max)(_dataRange._Y, height));
        }
    }

    glBindBuffer(GL_ARRAY_BUFFER, _vbo);

    if(vertexCount > _bufferVertexCount)
    {
        glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(vertexCount * sizeof(SurfaceVertex)), _vertices.data(), GL_DYNAMIC_DRAW);
        _bufferVertexCount = vertexCount;
    }
    else
    {
        glBufferSubData(GL_ARRAY_BUFFER, 0, static_cast<GLsizeiptr>(vertexCount * sizeof(SurfaceVertex)), _vertices.data());
    }

    glBindBuffer(GL_ARRAY_BUFFER, 0);
    updateTriangles(rowCount, columnCount);
}

void RetroFuturaGUI::Surface3dGraph::updateTriangles(const uSize rowCount, const uSize columnCount)
{
    if(rowCount == _meshRowCount && columnCount == _meshColumnCount)
        return;

    //Two triangles per cell of the grid, between its four corners
    std::vector<u32> indices {};
    indices.reserve((rowCount - 1) * (columnCount - 1) * 6);

    for(uSize row { 0 }; row + 1 < rowCount; ++row)
    {
        for(uSize column { 0 }; column + 1 < columnCount; ++column)
        {
            const u32
                topLeft { static_cast<u32>(row * columnCount + column) },
                topRight { topLeft + 1 },
                bottomLeft { static_cast<u32>((row + 1) * columnCount + column) },
                bottomRight { bottomLeft + 1 };
            indices.insert(indices.end(), { topLeft, bottomLeft, topRight, topRight, bottomLeft, bottomRight });
        }
    }

    //Filled through GL_ARRAY_BUFFER, since the GL_ELEMENT_ARRAY_BUFFER binding belongs to whichever VAO is bound
    glBindBuffer(GL_ARRAY_BUFFER, _ebo);
    glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(indices.size() * sizeof(u32)), indices.data(), GL_DYNAMIC_DRAW);
    glBindBuffer(GL_ARRAY_BUFFER, 0);

    _indexCount = indices.size();
    _meshRowCount = rowCount;
    _meshColumnCount = columnCount;
}

void RetroFuturaGUI::Surface3dGraph::drawSurface()
{
    if(!_vertexArray)
        return;

    if(0 == _indexCount)
        return;

    const std::vector<Vector4>& colors { _colorMap.GetShownColors() };

    if(colors.empty())
        return;

    Shader& shader { ShaderManager::GetSurface3dShader() };
    shader.UseProgram();
    shader.SetUniformMat4("uProjection", _projection.GetProjectionMatrix());
    shader.SetUniformVec2("uColorRange", GetColorRange());
    shader.SetUniformVec4("uColors", &colors[0][0], static_cast<u32>((std::min)(colors.size(), uSize { 255 })));
    shader.SetUniformInt("uNumColors", static_cast<i32>((std::min)(colors.size(), uSize { 255 })));

    //Pushed back a little, so the grid lines along the same edges aren't cut by it
    glEnable(GL_POLYGON_OFFSET_FILL);
    glPolygonOffset(1.0f, 1.0f);
    _vertexArray->Bind();
    glDrawElements(GL_TRIANGLES, static_cast<GLsizei>(_indexCount), GL_UNSIGNED_INT, nullptr);
    VertexArray::Unbind();
    glDisable(GL_POLYGON_OFFSET_FILL);
}

void RetroFuturaGUI::Surface3dGraph::drawGridLines()
{
    if(!_gridLines.IsShown())
        return;

    if(0 == _indexCount)
        return;

    _gridLines.followFlavors();
    const std::vector<Vector4>& colors { _gridLines.GetShownColors() };
    const f32 width { _gridLines.GetWidth() };

    if(colors.empty() || 0.0f >= width)
        return;

    while(_gridPolylines.size() < _meshRowCount + _meshColumnCount)
        _gridPolylines.push_back(std::make_unique<Polyline3d>(&_projection));

    for(uSize row { 0 }; row < _meshRowCount; ++row)
        drawGridLine(*_gridPolylines[row], row * _meshColumnCount, 1, _meshColumnCount, colors.front(), width);

    for(uSize column { 0 }; column < _meshColumnCount; ++column)
        drawGridLine(*_gridPolylines[_meshRowCount + column], column, _meshColumnCount, _meshRowCount, colors.front(), width);
}

void RetroFuturaGUI::Surface3dGraph::drawGridLine(Polyline3d& line, const uSize first, const uSize step, const uSize count, const Vector4& color, const f32 width)
{
    _linePoints.clear();

    for(uSize point { 0 }; point < count; ++point)
        _linePoints.push_back(_vertices[first + point * step]._Position);

    line.SetPoints(_linePoints);
    line.SetColor(color);
    line.SetThickness(width);
    line.Draw();
}