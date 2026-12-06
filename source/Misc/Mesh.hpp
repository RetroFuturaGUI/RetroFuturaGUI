#pragma once
#if defined(_MSC_VER)
    #pragma warning(push)
    #pragma warning(disable: 4201)
#endif
#include <vector>
#include <string>
#include <glm/glm.hpp>
#include "config.hpp"
#include "ITexture.hpp"
#include "ContextObjects.hpp"
#include "SvgMeshBuilder.hpp"
#include "SvgPathFill.hpp"
#include "Transition.hpp"
#include <memory>
#include <optional>
#include <span>
#include <string_view>

namespace RetroFuturaGUI
{
    class Shader;

    //Move these Vecs to it's own file later, once another graphics API is implemented
    struct Vec3
    {
        union
        {
            struct
            {
                f32 _X;
                f32 _Y;
                f32 _Z;
            };

            struct
            {
                f32 _R;
                f32 _G;
                f32 _B;
            };

            struct
            {
                f32 _S;
                f32 _T;
                f32 _P;
            };

            f32 _Data[3];
        };

        Vec3() : _X(0.0f), _Y(0.0f), _Z(0.0f) {}
        Vec3(f32 x, f32 y, f32 z) : _X(x), _Y(y), _Z(z) {}
    };

    struct Vec2
    {
        union
        {
            struct
            {
                f32 _X;
                f32 _Y;
            };

            struct
            {
                f32 _S;
                f32 _T;
            };

            f32 _Data[2];
        };

        Vec2() : _X(0.0f), _Y(0.0f) {}
        Vec2(f32 x, f32 y) : _X(x), _Y(y) {}
    };

    struct Vertex
    {
        Vec3 
            _Position,
            _Normal;
        Vec2 _TextureCoordinate;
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
        std::optional<glm::vec4> _Color {}; //a color instead, or tinting the texture while _UsesTexture holds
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
        Mesh(std::string_view name, std::string_view objectName, std::vector<Vertex> vertices, std::vector<u32> indices, std::vector<MeshTexture> textures, const bool hasSplitPolygons, const glm::vec4& color);

        /// @brief Constructs the Mesh of one fill or stroke of an SVG drawing, uploading it to the GPU. Like an SvgTexture's
        ///        quad it spans 1 by 1, the drawing's size filling it, and it is painted in the color the SVG gives until a
        ///        fill is set
        Mesh(SvgMeshData data, const glm::vec2& drawingSize);
        Mesh(const Mesh&) = delete;
        Mesh& operator=(const Mesh&) = delete;
        Mesh(Mesh&& other) noexcept;
        Mesh& operator=(Mesh&& other) noexcept;
        ~Mesh();

        /// @brief Draws the mesh using the given projection, translation, rotation and scaling matrices. An SVG's meshes lie
        ///        in one plane, so whoever draws them turns the depth test off around them, as SvgTexture does for its layers
        void Draw(const glm::mat4& projection, const glm::mat4& position, const glm::mat4& rotation, const glm::mat4& scaling);

        /// @brief Draws a model's mesh as Draw does, its surface painted as paint says.
        void Draw(const glm::mat4& projection, const glm::mat4& position, const glm::mat4& rotation, const glm::mat4& scaling, const MeshPaint& paint);

        /// @brief Draws an SVG mesh with the shader given, which the caller has in use with its fill uploaded, such as an
        ///        SvgImage's glow. Placed as Draw places it
        void DrawWith(Shader& shader, const glm::mat4& projection, const glm::mat4& position, const glm::mat4& rotation, const glm::mat4& scaling);

        /// @brief Draws the lines along the polygons of a model's mesh with the shader given, which the caller has in use with
        ///        its fill uploaded. Placed as Draw places it
        void DrawWireframeWith(Shader& shader, const glm::mat4& projection, const glm::mat4& position, const glm::mat4& rotation, const glm::mat4& scaling);

        /// @brief Returns the name: an SVG path's id, with _stroke appended for its stroke, or the one the model file gives
        const std::string& GetName() const;

        /// @brief Returns the name of what a model file groups the mesh under, an OBJ's object for instance. Empty for an SVG's
        ///        mesh. Every mesh of a ModelMesh has it
        const std::string& GetObjectName() const;

        MeshVertexLayout GetVertexLayout() const;

        /// @brief Return the corners of the box around a model's mesh, in the model file's units; 0 for an SVG's mesh
        const glm::vec3& GetBoundsMin() const;
        const glm::vec3& GetBoundsMax() const;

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

        void drawModel(const glm::mat4& projection, const glm::mat4& position, const glm::mat4& rotation, const glm::mat4& scaling, const MeshPaint& paint);

        void drawSvg(const glm::mat4& projection, const glm::mat4& position, const glm::mat4& rotation, const glm::mat4& scaling);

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
        std::vector<MeshTexture> _textures;
        glm::vec2 _drawingSize { 1.0f }; //an SVG mesh's drawing, in the pixels its vertices are given in
        glm::vec3
            _boundsMin { 0.0f },
            _boundsMax { 0.0f };
        glm::vec4 _color { 0.0f }; //as an SVG mesh's SVG paints it, or a model's material where it has no texture.
        std::optional<SvgPathFill> _fill {};
        StepClock _stepClock {}; //the time between draws, which a gradient fill moves on by
    };
}

#if defined(_MSC_VER)
    #pragma warning(pop)
#endif