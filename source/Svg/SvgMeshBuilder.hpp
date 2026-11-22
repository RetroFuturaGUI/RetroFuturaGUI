#pragma once
#include "SvgDrawing.hpp"
#include <optional>
#include <string>
#include <vector>

namespace RetroFuturaGUI
{
    /// @brief A vertex of an SVG mesh. Where it lies in the drawing's pixels, and how far it lies inside the shape's edge, in the
    ///        same pixels, negative outside. The shader fades over one screen pixel around distance 0, so edges stay smooth
    struct SvgMeshVertex
    {
        glm::vec2 _Position { 0.0f };
        f32 _EdgeDistance { 0.0f };
    };

    /// @brief The triangles of one fill or one stroke of a shape, which become one Mesh
    struct SvgMeshData
    {
        std::string _Name {}; //the shape's id; a stroke's has _stroke appended. Empty for a shape without one
        glm::vec4 _Color { 0.0f }; //as the SVG paints it, straight RGBA
        std::vector<SvgMeshVertex> _Vertices {};
        std::vector<u32> _Indices {};
    };

    /// @brief The meshes of a drawing in drawing order, each shape's fill before its stroke, and what couldn't be built
    struct SvgMeshes
    {
        std::vector<SvgMeshData> _Meshes {};
        std::vector<std::string> _Warnings {};
    };

    /// @brief Turns an SvgDrawing's shapes into triangles. A fill's outlines are cleaned up by Clipper2 with the shape's fill rule. A
    ///        stroke is built from a quad per segment and a piece per join and cap, joined into one area the same way, so a
    ///        translucent stroke never darkens where its pieces overlap. earcut splits each area into triangles half a screen
    ///        pixel inside its edge, and a band one screen pixel wide that carries the distance to the edge rings it, for smooth
    ///        edges without multisampling. Clipper2 computes on integers, so outlines touching or meeting along an edge come out
    ///        exact, which libtess2 got wrong
    class SvgMeshBuilder
    {
    public:
        /// @brief Builds the drawing's meshes for showing it at the scale, in screen pixels per drawing pixel: curves are split
        ///        finely enough for it, and the bands around the edges are a screen pixel wide at it. Shown larger, edges stay
        ///        smooth and curves show their pieces only when they are far larger. Shown smaller, the bands are too narrow
        static SvgMeshes Build(const SvgDrawing& drawing, const f32 scale);

        /// @brief Builds the band a glow fills around the drawing's shapes, all of them taken together, for showing it at the scale
        /// @return Nothing when Clipper2 fails. A mesh without triangles when nothing of the drawing has an area
        static std::optional<SvgMeshData> BuildGlow(const SvgDrawing& drawing, const f32 scale, const f32 width);

        static constexpr f32 Tolerance { 0.25f }; //how far, in screen pixels, a curve's straight pieces may stray from it

    private:
        SvgMeshBuilder() = delete;
        SvgMeshBuilder(const SvgMeshBuilder&) = delete;
        SvgMeshBuilder(SvgMeshBuilder&&) = delete;
        auto operator =(const SvgMeshBuilder&) = delete;
        auto operator =(SvgMeshBuilder&&) = delete;

        /// @brief An outline split into straight pieces
        struct Polyline
        {
            std::vector<glm::vec2> _Points {};
            bool _Closed { false };
        };

        using Polygon = std::vector<glm::vec2>;

        /// @brief A connected part of a shape's area. Its outline and the holes in it
        struct Area
        {
            Polygon _Outline {};
            std::vector<Polygon> _Holes {};
        };

        /// @brief Which parts the outlines given to boundaries cover. SVG's two fill rules, and positive, which keeps only what the
        ///        counterclockwise outlines wind around, not what a ring turned inside out does
        enum class Winding : u32
        {
            NonZero,
            EvenOdd,
            Positive
        };

        /// @brief Returns the shape's outlines split into straight pieces, with points that repeat the one before left out.
        /// @return Nothing when a point isn't finite or there would be more than _maximumPointCount
        static std::optional<std::vector<Polyline>> flatten(const SvgShape& shape, const f32 tolerance);

        /// @brief Appends the cubic curve from start, split into straight pieces that stray from it by at most the tolerance
        static void flattenCubic(std::vector<glm::vec2>& points, const glm::vec2& start, const SvgSegment& segment, const f32 tolerance);

        /// @brief Returns the parts of the area a shape's fill covers, under its fill rule
        static std::optional<std::vector<Area>> fillAreas(const SvgShape& shape, const std::vector<Polyline>& polylines);

        /// @brief Returns the parts of the area a stroke covers
        static std::optional<std::vector<Area>> strokeAreas(const SvgStroke& stroke, const std::vector<Polyline>& polylines, const f32 tolerance);

        /// @brief Returns the pieces a stroke covers: a quad per segment, a piece per join and cap, each counterclockwise
        static std::vector<Polygon> strokePieces(const std::vector<Polyline>& polylines, const SvgStroke& stroke, const f32 tolerance);

        /// @brief Adds the join between two segments meeting at the point, on the outside of the turn
        static void addJoin(std::vector<Polygon>& pieces, const glm::vec2& point, const glm::vec2& incoming, const glm::vec2& outgoing, const SvgStroke& stroke, const f32 tolerance);

        /// @brief Adds the cap at an open end, the direction pointing out of the line
        static void addCap(std::vector<Polygon>& pieces, const glm::vec2& point, const glm::vec2& direction, const SvgStroke& stroke, const f32 tolerance);

        /// @brief Adds a piece turned counterclockwise if it isn't, unless it covers no area
        static void addPiece(std::vector<Polygon>& pieces, Polygon piece);

        /// @brief Returns the points of an arc around the center from one angle to the other, at most the tolerance off the circle,
        ///        both ends included
        static Polygon arcPoints(const glm::vec2& center, const f32 radius, const f32 fromAngle, const f32 toAngle, const f32 tolerance);

        /// @brief Returns the parts of the area the contours cover under the winding rule, without crossings or overlaps
        /// @return Nothing when a coordinate isn't finite or lies past _maximumCoordinate, or Clipper2 fails
        static std::optional<std::vector<Area>> boundaries(const std::vector<Polygon>& contours, const Winding winding);

        /// @brief Collects the parts below a node of Clipper2's tree: each outline with the holes right below it, and the islands
        ///        inside those holes as parts of their own
        template<typename Node>
        static void collectAreas(const Node& node, std::vector<Area>& areas);

        /// @brief Fills the areas half a screen pixel in from their edges, and rings every outline with the band that fades it. A
        ///        part thinner than a pixel has no inside left, only its bands
        /// @return Nothing when Clipper2 fails on the moved outlines.
        static std::optional<SvgMeshData> meshFromAreas(std::vector<Area> areas, const f32 halfPixel);

        /// @brief Returns the areas the edges of the given ones reach when moved by the distance, outward when it is positive,
        ///        the corners that grow rounded to within the tolerance
        /// @return Nothing when Clipper2 fails
        static std::optional<std::vector<Area>> offsetAreas(const std::vector<Area>& areas, const f32 distance, const f32 tolerance);

        /// @brief Appends the triangles between two of a glow's rings: inside the outer areas and outside the inner ones, which
        ///        lie within them. Each vertex carries the distance to the edge of the ring it lies on
        static void addGlowBand(SvgMeshData& mesh, const std::vector<Area>& inner, const f32 innerDistance, const std::vector<Area>& outer, const f32 outerDistance);

        /// @brief Appends an outline with holes split into triangles by earcut, the outline's vertices carrying one distance to
        ///        the edge and the holes' the other
        static void addRingTriangles(SvgMeshData& mesh, const Polygon& outline, const f32 outlineDistance, const std::vector<const Polygon*>& holes, const f32 holeDistance);

        /// @brief Returns whether the point lies inside the polygon, by how often a ray from it crosses the edges
        static bool isInside(const glm::vec2& point, const Polygon& polygon);

        /// @brief Leaves out points within the closeness of the one before, and the tips of spikes, where the outline runs out and
        ///        straight back. Clipper2 leaves such spikes where pieces meet along an edge; moved inward to fade the edge, one would
        ///        fold into a sliver
        static void removeRepeats(Polygon& loop, const f32 closeness);

        /// @brief Returns twice the polygon's area, positive when it runs counterclockwise with y up
        static f32 doubleArea(const Polygon& polygon);

        /// @brief The normal to the left of a direction
        static glm::vec2 leftOf(const glm::vec2& direction);

        static constexpr uSize
            _maximumCurveSteps { 256 }, //straight pieces per cubic curve, so a crafted file can't ask for millions
            _maximumArcSteps { 64 }, //points per round join or cap
            _maximumPointCount { 1 << 22 }, //per shape, before it goes to Clipper2
            _maximumGlowRingCount { 16 };
        static constexpr f32
            _glowRingSpacing { 4.0f }, //screen pixels between two of a glow's rings. Straight edges fade exactly at any spacing, round corners the closer they lie
            _maximumMiterStretch { 4.0f }, //how far a corner's point may move to stay half a pixel from both edges, in half pixels
            _maximumCoordinate { 1.0e7f }; //drawing pixels from the origin, so Clipper2's integers keep their precision
        static constexpr int _clipperDecimals { 4 }; //the places Clipper2 keeps after a drawing pixel's point
    };
}