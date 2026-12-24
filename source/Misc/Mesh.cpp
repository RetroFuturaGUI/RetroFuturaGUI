#include "Mesh.hpp"
#include <algorithm>
#include <cstring>
#include "ShaderManager.hpp"
#include <limits>

namespace RetroFuturaGUI
{
    Mesh::Mesh(std::string_view name, std::string_view objectName, std::vector<Vertex> vertices, std::vector<u32> indices, std::vector<MeshTexture> textures, const bool hasSplitPolygons, const glm::vec4& color)
        : _name(name), _objectName(objectName), _vertexLayout(MeshVertexLayout::Model), _hasSplitPolygons(hasSplitPolygons), _textures(std::move(textures)), _color(color)
    {
        setupMesh(vertices.data(), vertices.size() * sizeof(Vertex), indices);

        if(vertices.empty())
            return;

        _boundsMin = glm::vec3(std::numeric_limits<f32>::max());
        _boundsMax = glm::vec3(std::numeric_limits<f32>::lowest());

        for(const Vertex& vertex : vertices)
        {
            const glm::vec3 position { vertex._Position._X, vertex._Position._Y, vertex._Position._Z };
            _boundsMin = glm::min(_boundsMin, position);
            _boundsMax = glm::max(_boundsMax, position);
        }
    }

    Mesh::Mesh(SvgMeshData data, const glm::vec2& drawingSize)
        : _name(std::move(data._Name)), _vertexLayout(MeshVertexLayout::Svg), _drawingSize(drawingSize), _color(data._Color)
    {
        setupMesh(data._Vertices.data(), data._Vertices.size() * sizeof(SvgMeshVertex), data._Indices);
    }

    Mesh::Mesh(Mesh&& other) noexcept
        : _name(std::move(other._name)), _objectName(std::move(other._objectName)), _vertexLayout(other._vertexLayout), _vbo(other._vbo), _ebo(other._ebo),
          _wireframeVbo(other._wireframeVbo),
          _vertexArray(std::move(other._vertexArray)), _wireframeVertexArray(std::move(other._wireframeVertexArray)), _wireframeVertexCount(other._wireframeVertexCount), _indexCount(other._indexCount), _hasSplitPolygons(other._hasSplitPolygons), _textures(std::move(other._textures)),
          _drawingSize(other._drawingSize), _boundsMin(other._boundsMin), _boundsMax(other._boundsMax), _color(other._color), _fill(std::move(other._fill)), _stepClock(other._stepClock)
    {
        other._vbo = 0;
        other._ebo = 0;
        other._wireframeVbo = 0;
        other._indexCount = 0;
    }

    Mesh& Mesh::operator=(Mesh&& other) noexcept
    {
        if (this == &other)
            return *this;

        glDeleteBuffers(1, &_vbo);
        glDeleteBuffers(1, &_ebo);
        glDeleteBuffers(1, &_wireframeVbo);

        _name = std::move(other._name);
        _objectName = std::move(other._objectName);
        _vertexLayout = other._vertexLayout;
        _vbo = other._vbo;
        _ebo = other._ebo;
        _wireframeVbo = other._wireframeVbo;
        _vertexArray = std::move(other._vertexArray);
        _wireframeVertexArray = std::move(other._wireframeVertexArray);
        _wireframeVertexCount = other._wireframeVertexCount;
        _hasSplitPolygons = other._hasSplitPolygons;
        _indexCount = other._indexCount;
        _textures = std::move(other._textures);
        _drawingSize = other._drawingSize;
        _boundsMin = other._boundsMin;
        _boundsMax = other._boundsMax;
        _color = other._color;
        _fill = std::move(other._fill);
        _stepClock = other._stepClock;

        other._vbo = 0;
        other._ebo = 0;
        other._wireframeVbo = 0;
        other._indexCount = 0;

        return *this;
    }

    Mesh::~Mesh()
    {
        glDeleteBuffers(1, &_vbo);
        glDeleteBuffers(1, &_ebo);
        glDeleteBuffers(1, &_wireframeVbo);
    }

    void Mesh::Draw(const glm::mat4& projection, const glm::mat4& position, const glm::mat4& rotation, const glm::mat4& scaling)
    {
        if(!_vertexArray)
            return;

        if(MeshVertexLayout::Svg == _vertexLayout)
            drawSvg(projection, position, rotation, scaling);
        else
            drawModel(projection, position, rotation, scaling, MeshPaint {});
    }

    void Mesh::Draw(const glm::mat4& projection, const glm::mat4& position, const glm::mat4& rotation, const glm::mat4& scaling, const MeshPaint& paint)
    {
        if(!_vertexArray)
            return;

        if(MeshVertexLayout::Svg == _vertexLayout)
            drawSvg(projection, position, rotation, scaling);
        else
            drawModel(projection, position, rotation, scaling, paint);
    }

    const std::string& Mesh::GetName() const
    {
        return _name;
    }

    const std::string& Mesh::GetObjectName() const
    {
        return _objectName;
    }

    MeshVertexLayout Mesh::GetVertexLayout() const
    {
        return _vertexLayout;
    }

    const glm::vec3& Mesh::GetBoundsMin() const
    {
        return _boundsMin;
    }

    const glm::vec3& Mesh::GetBoundsMax() const
    {
        return _boundsMax;
    }

    void Mesh::SetFill(const SvgPathFill& fill)
    {
        _fill = fill;
    }

    void Mesh::ClearFill()
    {
        _fill.reset();
    }

    void Mesh::drawModel(const glm::mat4& projection, const glm::mat4& position, const glm::mat4& rotation, const glm::mat4& scaling, const MeshPaint& paint)
    {
        Shader& shader = ShaderManager::GetTextureFillShader();
        shader.UseProgram();
        shader.SetUniformInt("uTexture", 0);
        shader.SetUniformMat4("uProjection", projection);
        shader.SetUniformMat4("uPosition", position);
        shader.SetUniformMat4("uRotation", rotation);
        shader.SetUniformMat4("uScaling", scaling);

        bool boundTexture = false;
        for (const MeshTexture& meshTexture : paint._UsesTexture ? std::span<const MeshTexture>(_textures) : std::span<const MeshTexture> {})
        {
            if (meshTexture._Type == "texture_diffuse" && meshTexture._Texture)
            {
                meshTexture._Texture->Bind(0);
                boundTexture = true;
                break;
            }
        }

        if (!boundTexture)
        {
            glActiveTexture(GL_TEXTURE0);
            glBindTexture(GL_TEXTURE_2D, 0);
            shader.SetUniformInt("uIsPlain", 1);
            shader.SetUniformVec4("uPlainColor", paint._UsesTexture ? _color : glm::vec4(1.0f)); //a color alone shows as it is
        }

        if(paint._Color)
            shader.SetUniformVec4("uTint", *paint._Color);

        _vertexArray->Bind();
        glDrawElements(GL_TRIANGLES, static_cast<i32>(_indexCount), GL_UNSIGNED_INT, nullptr);
        VertexArray::Unbind();

        if (!boundTexture)
            shader.SetUniformInt("uIsPlain", 0); //the program draws SVGs and textured meshes too, which don't set it

        if (paint._Color)
            shader.SetUniformVec4("uTint", glm::vec4(1.0f));
    }

    void Mesh::drawSvg(const glm::mat4& projection, const glm::mat4& position, const glm::mat4& rotation, const glm::mat4& scaling)
    {
        if(_fill && _fill->_Colors.empty())
            return;

        const FillType fillType { _fill ? _fill->_FillType : FillType::Solid };
        Shader& shader { ShaderManager::GetSvgMeshShader(fillType) };
        shader.UseProgram();

        if(!_fill)
            shader.SetUniformVec4("uColor", _color);
        else if(FillType::Solid == fillType)
            shader.SetUniformVec4("uColor", _fill->_Colors[0]);
        else
        {
            const f32 seconds { _stepClock.TakeSeconds() };
            _fill->_GradientOffset = StepClock::Wrap(_fill->_GradientOffset, _fill->_GradientAnimationSpeed * seconds, 1.0f);
            _fill->_GradientDegree = StepClock::Wrap(_fill->_GradientDegree, _fill->_GradientRotationSpeed * seconds, 360.0f);

            shader.SetUniformVec4("uColors", &_fill->_Colors[0][0], static_cast<u32>(_fill->_Colors.size()));
            shader.SetUniformInt("uNumColors", static_cast<i32>(_fill->_Colors.size()));
            shader.SetUniformFloat("uDegree", _fill->_GradientDegree);
            shader.SetUniformFloat("uGradientOffset", _fill->_GradientOffset);
        }

        DrawWith(shader, projection, position, rotation, scaling);
    }

    void Mesh::DrawWith(Shader& shader, const glm::mat4& projection, const glm::mat4& position, const glm::mat4& rotation, const glm::mat4& scaling)
    {
        if(!_vertexArray)
            return;

        shader.SetUniformMat4("uProjection", projection);
        shader.SetUniformMat4("uPosition", position);
        shader.SetUniformMat4("uRotation", rotation);
        shader.SetUniformMat4("uScaling", scaling);
        shader.SetUniformVec2("uDrawingSize", _drawingSize);
        _vertexArray->Bind();
        glDrawElements(GL_TRIANGLES, static_cast<i32>(_indexCount), GL_UNSIGNED_INT, nullptr);
        VertexArray::Unbind();
    }

    void Mesh::DrawWireframeWith(Shader& shader, const glm::mat4& projection, const glm::mat4& position, const glm::mat4& rotation, const glm::mat4& scaling)
    {
        if(MeshVertexLayout::Model != _vertexLayout)
            return;

        if(!_wireframeVertexArray)
            setupWireframe();

        if(!_wireframeVertexArray)
            return;

        shader.SetUniformMat4("uProjection", projection);
        shader.SetUniformMat4("uPosition", position);
        shader.SetUniformMat4("uRotation", rotation);
        shader.SetUniformMat4("uScaling", scaling);
        _wireframeVertexArray->Bind();
        glDrawArrays(GL_TRIANGLES, 0, static_cast<GLsizei>(_wireframeVertexCount)); //each corner with its whole triangle and what lies beyond its edges.
        VertexArray::Unbind();
    }

    namespace
    {
        /// @brief One corner of a triangle as Wireframe.vs takes it: the whole triangle and what lies beyond its edges, since
        ///        without a geometry shader no vertex sees the others
        struct WireframeVertex
        {
            Vector3 _Triangle[6]; //the corners at 0, 2 and 4, each followed by what lies beyond its edge to the next
            Vector2 _TextureCoordinate;
            f32
                _Corner, //0, 1 or 2
                _InnerEdges; //a bit per edge that splits a polygon
        };

        /// @brief Copies a buffer's first bytes back from the GPU, through a mapping, which GLES 3.0 has too (it has no glGetBufferSubData)
        template<typename T>
        std::vector<T> readBack(const u32 buffer, const uSize count)
        {
            std::vector<T> values(count);
            glBindBuffer(GL_ARRAY_BUFFER, buffer);
            const void* mapped { glMapBufferRange(GL_ARRAY_BUFFER, 0, static_cast<GLsizeiptr>(count * sizeof(T)), GL_MAP_READ_BIT) };

            if(!mapped)
                return {};

            std::memcpy(values.data(), mapped, count * sizeof(T));
            glUnmapBuffer(GL_ARRAY_BUFFER);
            return values;
        }
    }

    void Mesh::setupWireframe()
    {
        if(0 == _indexCount)
            return;

        const std::vector<u32> indices { readBack<u32>(_ebo, _indexCount) };

        if(indices.empty())
            return;

        const std::vector<Vertex> vertices { readBack<Vertex>(_vbo, static_cast<uSize>(*std::ranges::max_element(indices)) + 1) };

        if(vertices.empty())
            return;

        std::vector<WireframeVertex> wireframe {};
        wireframe.reserve(indices.size());

        for(uSize first { 0 }; indices.size() >= first + 3; first += 3)
        {
            WireframeVertex corner {};
            u32 innerEdges { 0 };

            for(uSize edge { 0 }; 3 > edge; ++edge)
            {
                const uSize beyond { findCornerBeyond(indices, first / 3, edge) };
                corner._Triangle[edge * 2] = vertices[indices[first + edge]]._Position;
                corner._Triangle[edge * 2 + 1] = vertices[indices[beyond]]._Position;

                if(indices[first + edge] != indices[beyond])
                    innerEdges |= 1u << edge;
            }

            corner._InnerEdges = static_cast<f32>(innerEdges);

            for(uSize index { 0 }; 3 > index; ++index)
            {
                corner._Corner = static_cast<f32>(index);
                corner._TextureCoordinate = vertices[indices[first + index]]._TextureCoordinate;
                wireframe.push_back(corner);
            }
        }

        glGenBuffers(1, &_wireframeVbo);
        glBindBuffer(GL_ARRAY_BUFFER, _wireframeVbo);
        glBufferData(GL_ARRAY_BUFFER, static_cast<i64>(wireframe.size() * sizeof(WireframeVertex)), wireframe.data(), GL_STATIC_DRAW);
        glBindBuffer(GL_ARRAY_BUFFER, 0);
        _wireframeVertexCount = wireframe.size();

        _wireframeVertexArray = std::make_unique<VertexArray>([vbo = _wireframeVbo]()
            {
                glBindBuffer(GL_ARRAY_BUFFER, vbo);

                for(GLuint point { 0 }; 6 > point; ++point)
                {
                    glEnableVertexAttribArray(point);
                    glVertexAttribPointer(point, 3, GL_FLOAT, GL_FALSE, sizeof(WireframeVertex), reinterpret_cast<void*>(offsetof(WireframeVertex, _Triangle) + point * sizeof(Vector3)));
                }

                glEnableVertexAttribArray(6);
                glVertexAttribPointer(6, 2, GL_FLOAT, GL_FALSE, sizeof(WireframeVertex), reinterpret_cast<void*>(offsetof(WireframeVertex, _TextureCoordinate)));
                glEnableVertexAttribArray(7);
                glVertexAttribPointer(7, 1, GL_FLOAT, GL_FALSE, sizeof(WireframeVertex), reinterpret_cast<void*>(offsetof(WireframeVertex, _Corner)));
                glEnableVertexAttribArray(8);
                glVertexAttribPointer(8, 1, GL_FLOAT, GL_FALSE, sizeof(WireframeVertex), reinterpret_cast<void*>(offsetof(WireframeVertex, _InnerEdges)));
            });
    }

    uSize Mesh::findCornerBeyond(std::span<const u32> indices, const uSize triangle, const uSize corner) const
    {
        const uSize first { triangle * 3 };

        if(!_hasSplitPolygons)
            return first + corner;

        //The edge two triangles of a polygon share runs from their common first corner to the earlier one's last corner, which is
        //the later one's middle corner
        const uSize
            next { first + 3 },
            previous { first - 3 }; //only read past the first triangle

        if(2 == corner && indices.size() > next && indices[first] == indices[next] && indices[first + 2] == indices[next + 1])
            return next + 2;

        if(0 == corner && 0 < triangle && indices[previous] == indices[first] && indices[previous + 2] == indices[first + 1])
            return previous + 1;

        return first + corner;
    }

    void Mesh::setupMesh(const void* vertices, const uSize vertexBytes, const std::vector<u32>& indices)
    {
        _indexCount = indices.size(); //the vertices and indices live on the GPU only.

        glGenBuffers(1, &_vbo);
        glGenBuffers(1, &_ebo);

        glBindBuffer(GL_ARRAY_BUFFER, _vbo);
        glBufferData(GL_ARRAY_BUFFER, static_cast<i64>(vertexBytes), vertices, GL_STATIC_DRAW);

        //Filled through GL_ARRAY_BUFFER, since the GL_ELEMENT_ARRAY_BUFFER binding belongs to whichever VAO is bound
        glBindBuffer(GL_ARRAY_BUFFER, _ebo);
        glBufferData(GL_ARRAY_BUFFER, static_cast<i64>(indices.size() * sizeof(u32)), indices.data(), GL_STATIC_DRAW);
        glBindBuffer(GL_ARRAY_BUFFER, 0);

        _vertexArray = makeVertexArray(_ebo);
    }

    std::unique_ptr<VertexArray> Mesh::makeVertexArray(const u32 indexBuffer) const
    {
        return std::make_unique<VertexArray>([vbo = _vbo, ebo = indexBuffer, vertexLayout = _vertexLayout]()
            {
                glBindBuffer(GL_ARRAY_BUFFER, vbo);
                glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo);

                if(MeshVertexLayout::Svg == vertexLayout)
                {
                    glEnableVertexAttribArray(0);
                    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, sizeof(SvgMeshVertex), reinterpret_cast<void*>(offsetof(SvgMeshVertex, _Position)));

                    glEnableVertexAttribArray(1);
                    glVertexAttribPointer(1, 1, GL_FLOAT, GL_FALSE, sizeof(SvgMeshVertex), reinterpret_cast<void*>(offsetof(SvgMeshVertex, _EdgeDistance)));
                    return;
                }

                glEnableVertexAttribArray(0);
                glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), reinterpret_cast<void*>(offsetof(Vertex, _Position)));

                glEnableVertexAttribArray(1);
                glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), reinterpret_cast<void*>(offsetof(Vertex, _TextureCoordinate)));
            });
    }
}
