/* A rectangle's background or border as triangles, with rounded or cut corners. GX has no shaders to round corners with.

   Every vertex is stored relative to one corner and names that corner's matrix. The corners keep their radii at any size,
   and the triangles between them stretch, so rectangles of different sizes share a mesh. Only fills running around the
   middle in several colors need one per size
*/
#pragma once
#include "AlignedMemory.hpp"
#include "IncludeHelper.hpp"
#include "IRectangle.hpp"
#include "Math.hpp"
#include "Vector2.hpp"
#include "Vector4.hpp"
#include <memory>
#include <vector>

namespace RetroFuturaGUI
{
    class ShapeMesh final
    {
    public:
        /// @brief What the vertices hold for the fill
        enum class Kind : u32
        {
            Flat, //nothing, one color or a linear gradient comes from the position
            Radial, //the distance from the middle
            Conic //the angle around the middle
        };

        /// @brief What a mesh is found by. Colors, opacity and position belong to the draw, so they aren't in here
        struct Shape
        {
            Vector4 _CornerRadii { 0.0f }; //clockwise from the top left, as in IRectangle
            CutCorners _CutCorners { CutCorners::None };
            f32 _BorderWidth { 0.0f }; //0: filled
            Kind _Kind { Kind::Flat };
            bool
                _IsCrisp { false }, //its edges run along whole pixels, so they need no fade
                _IsLayered { false }; //drawn with GxLayers, which place every texture from the corners
            Vector2 _Size { 0.0f }; //only for Radial and Conic

            bool operator==(const Shape&) const = default;
        };

        static constexpr u32
            _CornerCount { 4 },
            _MiddleMatrix { 4 }, //the matrix after the corners', for the middle of Radial and Conic
            _MatrixStep { 3 }; //GX counts its matrices in rows

        /// @brief Returns the mesh for a shape, made now if there is none yet
        /// @param size The rectangle's size, which limits its radii and border width
        /// @return nullptr when there is no memory left
        static const ShapeMesh* Find(Shape shape, const Vector2& size);

        /// @brief Draws the triangles with the matrices and colors set. A vertex' alpha is how much of its pixel is covered
        void Draw() const;

        /// @brief Frees the meshes unused for a while. GX must have finished drawing, since it reads them itself
        static void EndFrame();

        /// @brief Returns a corner's place from the middle: top left, top right, bottom right, bottom left
        static Vector2 GetCornerPosition(const u32 corner, const Vector2& size);

    private:
        struct Point
        {
            u32 _Corner { 0 };
            Vector2 _Offset {}; //from the corner
        };

        /// @brief The outline moved inward by _Inset. The triangles lie between two of these
        struct Ring
        {
            f32
                _Inset { 0.0f },
                _Alpha { 1.0f };
            std::vector<Point> _Points {}; //clockwise from the top left corner
            std::vector<Vector2> _GradientPlaces {}; //one per point and the first again. Radial and Conic, the place along the gradient times y, and y
        };

        explicit ShapeMesh(const Shape& shape);

        /// @brief Fits the shape into the size and drops what makes no difference, so more rectangles share a mesh
        static Shape simplify(Shape shape, const Vector2& size);

        /// @brief The rings from the outside in, or for a filled shape from the inside out
        static std::vector<Ring> makeRings(const Shape& shape);

        static void addCorner(const Shape& shape, const u32 corner, Ring& ring);

        /// @brief How many straight pieces a corner takes to stay within _maxError of its circle
        static u32 countSegments(const f32 radius, const bool isCut);

        /// @brief Adds points to long edges, so no two are further apart than _widestAngle seen from the middle
        static void splitEdges(std::vector<Ring>& rings, const Vector2& size);

        static void setGradientPlaces(std::vector<Ring>& rings, const Shape& shape);
        static Vector2 getPosition(const Point& point, const Vector2& size);

        /// @brief Records the triangles into a display list, which GX reads by itself at every draw
        void record(const std::vector<Ring>& rings);

        void writeVertex(const Ring& ring, const uSize index) const;
        void describeVertices() const;

        /// @brief The texture places whose matrix a vertex names. From the first up to the count
        u32 getFirstIndexedPlace() const;
        u32 getIndexedPlaceCount() const;

        static constexpr f32
            _maxError { 0.25f }, //pixels
            _widestAngle { Math::DegreesToRadians(7.5f) },
            _cutInsetPerWidth { 0.58578644f }, //2 - sqrt(2), as CUT_INSET_PER_WIDTH in RoundedCorners.glsl
            _halfFade { 0.5f }, //an edge fades over one pixel
            _middleDistance { 1e-3f },
            _radiusSteps { 16.0f }; //radii are rounded to 1/16 pixel
        static constexpr u32 _keptFrameCount { 60 };

        Shape _shape {};
        AlignedMemory _displayList { nullptr };
        u32 _displayListSize { 0 };
        u32 _lastFrame { 0 };

        static inline std::vector<std::unique_ptr<ShapeMesh>> _meshes {};
        static inline u32 _frame { 0 };
    };
}