/* A rectangle's background or border as triangles, with rounded or cut corners. GX has no shaders to round corners with.

   Every vertex is stored relative to one corner and names that corner's matrix. The corners keep their radii at any size,
   and the triangles between them stretch, so rectangles of different sizes share a mesh. Only fills running around the
   middle in several colors need one per size.

   A shadow or a glow is a mesh too: rings along the edge, each as see-through as Shadow.fs says for its distance

   Gaps are cut out of the triangles, so a shape with gaps needs a mesh per size as well
*/
#pragma once
#include "AlignedMemory.hpp"
#include "GxFade.hpp"
#include "GxGaps.hpp"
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
            Vector2
                _Size { 0.0f }, //only for Radial, Conic and gaps
                _FadeReach { 0.0f }; //only for a fade. How far from its corner it matters. At most to the middle of the shape
            GxFade _Fade {};
            std::vector<Vector4> _EdgeGaps {}; //the three of GxGaps.
            f32 _GapDepth { 0.0f };
            Vector4 _GapAcross { 0.0f };

            bool operator==(const Shape&) const = default;
        };

        static constexpr u32
            _CornerCount { 4 },
            _MiddleMatrix { 4 }, //the matrix after the corners', for the middle of Radial and Conic
            _MatrixStep { 3 }; //GX counts its matrices in rows

        /// @brief Returns the mesh for a shape, made now if there is none yet
        /// @param size The rectangle's size, which limits its radii and border width. A fade's margin included, in the radii too
        /// @return nullptr when there is no memory left
        static const ShapeMesh* Find(Shape shape, const Vector2& size);

        /// @brief Draws the triangles with the matrices and colors set. A vertex' alpha is how much of its pixel is covered
        void Draw() const;

        /// @brief Frees the meshes unused for a while. GX must have finished drawing, since it reads them itself
        static void EndFrame();

        /// @brief Rounds a fade's numbers, so one that moves needs fewer meshes on its way
        static GxFade RoundFade(GxFade fade);

        /// @brief Gives the shape the gaps that cut anything
        static void SetGaps(Shape& shape, const GxGaps& gaps);

        /// @brief How far a fade reaches out of the shape on every side
        static f32 GetFadeMargin(const GxFade& fade);

        /// @brief Grows the shape's corners with its margin, so they still run around the same middles
        /// @param size The rectangle's size without the margin
        static void GrowCorners(Shape& shape, const Vector2& size, const f32 margin);

        /// @brief Returns a corner's place from the middle: top left, top right, bottom right, bottom left
        static Vector2 GetCornerPosition(const u32 corner, const Vector2& size);

    private:
        struct Point
        {
            u32 _Corner { 0 };
            Vector2 _Offset {}; //from the corner
            f32 _Alpha { 1.0f };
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

        /// @brief A corner of a triangle that gaps are cut out of.
        struct Vertex
        {
            Vector2 _Position { 0.0f }; //from the shape's middle.
            f32 _Alpha { 1.0f };
            Vector2 _GradientPlace { 0.0f };
        };

        using Piece = std::vector<Vertex>; //what cutting leaves of a triangle, without dents.

        /// @brief The gaps of one edge, or those through the whole shape. A place lies in them when it is beyond _EdgeStart
        ///        toward the edge, and in one of the stretches along _Along
        struct GapRow
        {
            struct Stretch
            {
                f32
                    _From { 0.0f },
                    _To { 0.0f };
            };

            Vector2
                _TowardEdge { 0.0f }, //0 for gaps through the whole shape.
                _Along { 0.0f };
            f32 _EdgeStart { 0.0f };
            std::vector<Stretch> _Stretches {}; //in order, without overlaps.
        };

        explicit ShapeMesh(const Shape& shape);

        /// @brief Fits the shape into the size and drops what makes no difference, so more rectangles share a mesh
        static Shape simplify(Shape shape, const Vector2& size);

        /// @brief The rings from the outside in, or for a filled shape from the inside out
        static std::vector<Ring> makeRings(const Shape& shape);

        static void addCorner(const Shape& shape, const u32 corner, Ring& ring);

        /// @brief The rings of a shadow or a glow, from the inside out
        static std::vector<Ring> makeFadeRings(const Shape& shape);

        /// @brief The depths under the shape's edge that need a ring, as the fade bends or ends there
        static std::vector<f32> getFadeDepths(const Shape& shape);

        /// @brief How much a fade covers this deep under the shape's edge, below 0 outside of it. Shadow.fs' formulas
        static f32 getFadeCoverage(const GxFade& fade, const f32 depth);

        /// @brief The same for an inner glow whose edges are moved
        /// @param position From the shape's corner toward its middle
        static f32 getMovedCoverage(const Shape& shape, const u32 corner, const f32 depth, const Vector2& position);

        /// @brief The distance to the edge of a rectangle with this corner rounded or cut, below 0 inside of it
        static f32 getCornerDistance(const Vector2& fromMiddle, const Vector2& halfSize, const f32 radius, const bool isCut);

        /// @brief How much of a pixel lies inside an edge this far away, below 0 when its middle does
        static f32 getEdgeCoverage(const f32 distance);
        static f32 smoothStep(const f32 from, const f32 to, const f32 value);

        /// @brief How deep the innermost ring of a fade can lie
        static f32 getDeepest(const Shape& shape);
        static bool isFilled(const Shape& shape);
        static bool isCutCorner(const CutCorners cutCorners, const u32 corner);

        /// @brief How many straight pieces a corner takes to stay within _maxError of its circle
        static u32 countSegments(const f32 radius, const bool isCut);

        /// @brief Adds points to long edges, so no two are further apart than _widestAngle seen from the middle
        static void splitEdges(std::vector<Ring>& rings, const Vector2& size);

        static void setGradientPlaces(std::vector<Ring>& rings, const Shape& shape);
        static Vector2 getPosition(const Point& point, const Vector2& size);

        /// @brief Records the triangles into a display list, which GX reads by itself at every draw
        void record(const std::vector<Ring>& rings);

        /// @brief Makes room for a display list and starts recording it
        /// @return false when there is no memory left.
        bool startRecording(const uSize byteCount);
        void endRecording();
        uSize getVertexSize() const;

        /// @brief The middle's place along a radial or conic gradient, as Ring::_GradientPlaces holds them.
        static Vector2 getMiddlePlace(const Kind kind);

        static bool hasGaps(const Shape& shape);

        /// @brief The gaps of each edge that has some, and those through the whole shape
        static std::vector<GapRow> makeGapRows(const Shape& shape);

        /// @brief Adds a pattern of gaps to a row, as PeriodicGap.glsl repeats it
        /// @param start Where along the row the pattern starts
        /// @param direction 1 or -1: which way it runs from there
        /// @param length How far it can run
        static void addStretches(GapRow& row, const Vector4& gap, const f32 start, const f32 direction, const f32 length);

        /// @brief Puts a row's stretches in order and joins those that touch
        static void joinStretches(GapRow& row);

        /// @brief The triangles between the rings one by one, for the gaps to be cut out of
        static std::vector<Piece> makePieces(const std::vector<Ring>& rings, const Shape& shape);

        /// @brief Returns what a row's gaps leave of the pieces.
        static std::vector<Piece> cutGaps(std::vector<Piece> pieces, const GapRow& row);

        /// @brief Splits a piece along a line. A part with nothing in it is empty
        /// @param direction Where the place along it is above the limit, the piece goes into beyond, elsewhere into before
        static void split(const Piece& piece, const Vector2& direction, const f32 limit, Piece& before, Piece& beyond);

        /// @brief Records the triangles the gaps leave, as record does for a shape without gaps.
        void recordPieces(const std::vector<Piece>& pieces);

        void writeVertex(const Ring& ring, const uSize index) const;

        /// @brief Writes a vertex relative to a corner or the middle.
        void writeVertex(const u32 matrix, const Vector2& position, const f32 alpha, const Vector2& gradientPlace) const;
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
            _radiusSteps { 16.0f }, //radii are rounded to 1/16 pixel
            _fadeSteps { 4.0f }, //a fade's width and offset to 1/4 pixel
            _opacitySteps { 8.0f },
            _pixelsPerFadePiece { 2.0f },
            _smallestCut { 1e-3f }; //pixels. A cut this close to a piece's corner runs through it.
        static constexpr u32
            _keptFrameCount { 60 },
            _maxFadePieceCount { 8 }, //straight pieces that follow the curve closely enough
            _maxMovedPieceCount { 12 },
            _edgePieceCount { 4 }, //beside a corner where a moved inner glow changes along the edge
            _maxGapsPerPattern { 1024 },
            _commandSize { 3 }, //bytes GX_Begin writes.
            _verticesPerBatch { 65532 }; //GX_Begin counts in 16 bits. A multiple of 3.

        Shape _shape {};
        AlignedMemory _displayList { nullptr };
        u32 _displayListSize { 0 };
        u32 _lastFrame { 0 };
        bool _isAllGap { false }; //the gaps leave nothing to draw.

        static inline std::vector<std::unique_ptr<ShapeMesh>> _meshes {};
        static inline u32 _frame { 0 };
    };
}