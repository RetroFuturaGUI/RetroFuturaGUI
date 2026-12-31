#pragma once
#include <vector>
#include <string>
#include "config.hpp"
#include "ITexture.hpp"
#include "ContextObjects.hpp"
#include "SvgMeshBuilder.hpp"
#include "SvgPathFill.hpp"
#include "Transition.hpp"
#include "Vector2.hpp"
#include "Vector3.hpp"
#include "Matrix4.hpp"
#include "Vector4.hpp"
#include <memory>
#include <optional>
#include <span>
#include <string_view>

#if defined(RFG_RENDERER_LIBOGC)
#include "GxGeometry.hpp"
#endif

namespace RetroFuturaGUI
{
    class Shader;

    struct Vertex
    {
        Vector3 
            _Position,
            _Normal;
        Vector2 _TextureCoordinate;
    };

    // non-owning view used purely to pick which texture to bind when drawing so a video can be a material as well as an image
    struct MeshTexture
    {
        ITexture* _Texture { nullptr };
        std::string
            _Type,
            _Path;
    };

    /// @brief How a model's Mesh paints its surface. A Model hands it over, as the Mesh may be shared between Models
    struct MeshPaint
    {
        bool _UsesTexture { true }; //its diffuse texture, or its material's color where it has none
        std::optional<Vector4> _Color {}; //a color instead, or tinting the texture while _UsesTexture holds
    };

    /// @brief How a Mesh's vertices are laid out, which decides how it is drawn
    enum class MeshVertexLayout : u32
    {
        Model, // Vertex: a 3D position, a normal and a texture coordinate, drawn with its textures
        Svg // SvgMeshVertex: a 2D position in its drawing's pixels and how far inside the edge it lies, drawn with its fill
    };

    class Mesh
    {
    public:
        /// @brief Constructs a model's Mesh from vertex, index and texture data, uploading it to the GPU. The name is the one
        ///        the model file gives the mesh, the object name the one of what the file groups it under (ModelMesh)
        /// @param hasSplitPolygons Whether Assimp split the file's polygons into triangles that follow each other and start at
        ///        the same corner, so a wireframe leaves the edges between them out
        /// @param color What the mesh is painted in when it has no texture
        Mesh(std::string_view name, std::string_view objectName, std::vector<Vertex> vertices, std::vector<u32> indices, std::vector<MeshTexture> textures, const bool hasSplitPolygons, const Vector4& color);

        /// @brief Constructs the Mesh of one fill or stroke of an SVG drawing, uploading it to the GPU. Like an SvgTexture's
        ///        quad it spans 1 by 1, the drawing's size filling it, and it is painted in the color the SVG gives until a
        ///        fill is set
        Mesh(SvgMeshData data, const Vector2& drawingSize);

#if defined(RFG_RENDERER_LIBOGC)
        /// @brief Constructs a model's Mesh from geometry converted for GX, which draws it from where it lies. Its bytes must
        ///        outlive the mesh. The names and the color are as above, the bounds the corners of the box around it
        Mesh(std::string_view name, std::string_view objectName, const GxGeometry& geometry, const Vector3& boundsMin, const Vector3& boundsMax, std::vector<MeshTexture> textures, const Vector4& color);
#endif

        Mesh(const Mesh&) = delete;
        Mesh& operator=(const Mesh&) = delete;
        Mesh(Mesh&& other) noexcept;
        Mesh& operator=(Mesh&& other) noexcept;
        ~Mesh();

        /// @brief Draws the mesh using the given projection, translation, rotation and scaling matrices. An SVG's meshes lie
        ///        in one plane, so whoever draws them turns the depth test off around them, as SvgTexture does for its layers
        void Draw(const Matrix4& projection, const Matrix4& position, const Matrix4& rotation, const Matrix4& scaling);

        /// @brief Draws a model's mesh as Draw does, its surface painted as paint says.
        void Draw(const Matrix4& projection, const Matrix4& position, const Matrix4& rotation, const Matrix4& scaling, const MeshPaint& paint);

        /// @brief Draws an SVG mesh with the shader given, which the caller has in use with its fill uploaded, such as an
        ///        SvgImage's glow. Placed as Draw places it
        void DrawWith(Shader& shader, const Matrix4& projection, const Matrix4& position, const Matrix4& rotation, const Matrix4& scaling);

        /// @brief Draws the lines along the polygons of a model's mesh with the shader given, which the caller has in use with
        ///        its fill uploaded. Placed as Draw places it
        void DrawWireframeWith(Shader& shader, const Matrix4& projection, const Matrix4& position, const Matrix4& rotation, const Matrix4& scaling);

        /// @brief Returns the name: an SVG path's id, with _stroke appended for its stroke, or the one the model file gives
        const std::string& GetName() const;

        /// @brief Returns the name of what a model file groups the mesh under, an OBJ's object for instance. Empty for an SVG's
        ///        mesh. Every mesh of a ModelMesh has it
        const std::string& GetObjectName() const;

        MeshVertexLayout GetVertexLayout() const;

        /// @brief Return the corners of the box around a model's mesh, in the model file's units; 0 for an SVG's mesh
        const Vector3& GetBoundsMin() const;
        const Vector3& GetBoundsMax() const;

        /// @brief Paints an SVG mesh with the fill instead of the color its SVG gives. A fill without colors hides the mesh,
        ///        as it hides the path of an SvgTexture. A model's mesh keeps its textures: its meshes are shared by every
        ///        Model showing the file, so its fills wait for materials
        void SetFill(const SvgPathFill& fill);

        /// @brief Paints an SVG mesh in the color its SVG gives again
        void ClearFill();

    private:
        /// @brief Uploads the vertices and indices, the vertices read as the mesh's vertex layout says
        void setupMesh(const void* vertices, const uSize vertexBytes, const std::vector<u32>& indices);

        /// @brief The VAO that reads the vertices as the vertex layout says, in the order of the index buffer
        std::unique_ptr<VertexArray> makeVertexArray(const u32 indexBuffer) const;

        /// @brief Uploads the triangles with what lies beyond each of their edges, as Wireframe.gs takes them, from the indices
        ///        on the GPU. Done once the wireframe is first drawn, so a model without one doesn't keep them
        void setupWireframe();

        /// @brief The corner of the polygon's other half beyond an edge of a triangle, which runs from its given corner to the
        ///        next, or the edge's own start where the edge is the polygon's
        uSize findCornerBeyond(std::span<const u32> indices, const uSize triangle, const uSize corner) const;

        /// @brief The diffuse texture the paint shows, or nullptr where it shows a color instead
        ITexture* findTexture(const MeshPaint& paint) const;

        void drawModel(const Matrix4& projection, const Matrix4& position, const Matrix4& rotation, const Matrix4& scaling, const MeshPaint& paint);

        void drawSvg(const Matrix4& projection, const Matrix4& position, const Matrix4& rotation, const Matrix4& scaling);

        std::string
            _name {},
            _objectName {};
        MeshVertexLayout _vertexLayout { MeshVertexLayout::Model };
        u32
            _vbo { 0 },
            _ebo { 0 },
            _wireframeVbo { 0 };
        std::unique_ptr<VertexArray> _vertexArray { nullptr }; //one VAO per context that draws the mesh, over the same buffers
        std::unique_ptr<VertexArray> _wireframeVertexArray { nullptr }; //nullptr until the wireframe is first drawn.
        uSize _wireframeVertexCount { 0 }; //three per triangle, each with its whole triangle (Wireframe.vs)
        uSize _indexCount { 0 };
        bool _hasSplitPolygons { false };

#if defined(RFG_RENDERER_LIBOGC)
        GxGeometry _geometry {}; //in place of the buffers above
#endif

        std::vector<MeshTexture> _textures;
        Vector2 _drawingSize { 1.0f }; //an SVG mesh's drawing, in the pixels its vertices are given in
        Vector3
            _boundsMin { 0.0f },
            _boundsMax { 0.0f };
        Vector4 _color { 0.0f }; //as an SVG mesh's SVG paints it, or a model's material where it has no texture
        std::optional<SvgPathFill> _fill {};
        StepClock _stepClock {}; //the time between draws, which a gradient fill moves on by
    };
}
