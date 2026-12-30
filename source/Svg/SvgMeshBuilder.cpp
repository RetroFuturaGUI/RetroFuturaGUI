#include "SvgMeshBuilder.hpp"
#include "Math.hpp"
#if defined(_MSC_VER)
    #pragma warning(push)
    #pragma warning(disable: 4702) //Clipper2's error checks end in a throw, so the code after them never runs
#endif
#include <clipper2/clipper.h>
#if defined(_MSC_VER)
    #pragma warning(pop)
#endif
//assimp links its own, older copy of earcut, with the same names but another layout. Where assimp is linked statically
//(vcpkg on Linux) the linker would keep one of each pair of functions for both copies, and assimp's triangulation then
//crashes in this one's object pool. Renamed, this copy shares no names with it. mapbox:: below means the renamed one
#define mapbox RetroFuturaGUI_mapbox
#include <mapbox/earcut.hpp>
#include <algorithm>
#include <cmath>
#include <exception>
#include <limits>
#include <utility>

//earcut reads a point's coordinates through these
namespace mapbox::util
{
    template<> struct nth<0, RetroFuturaGUI::Vector2>
    {
        static f32 get(const RetroFuturaGUI::Vector2& point) { return point._X; }
    };

    template<> struct nth<1, RetroFuturaGUI::Vector2>
    {
        static f32 get(const RetroFuturaGUI::Vector2& point) { return point._Y; }
    };
}

RetroFuturaGUI::SvgMeshes RetroFuturaGUI::SvgMeshBuilder::Build(const SvgDrawing& drawing, const f32 scale)
{
    SvgMeshes meshes {};

    if(!std::isfinite(scale) || 0.0f >= scale)
        return meshes;

    const f32
        tolerance { Tolerance / scale },
        halfPixel { 0.5f / scale };
    bool failed { false };

    //A mesh that came out empty, like a fill without area, is left out
    const auto keep = [&meshes, &failed](std::optional<SvgMeshData> mesh, std::string name, const Vector4& color)
    {
        if(!mesh)
        {
            failed = true;
            return;
        }

        if(mesh->_Indices.empty())
            return;

        mesh->_Name = std::move(name);
        mesh->_Color = color;
        meshes._Meshes.push_back(std::move(*mesh));
    };

    for(const SvgShape& shape : drawing._Shapes)
    {
        const std::optional<std::vector<Polyline>> polylines { flatten(shape, tolerance) };

        if(!polylines)
        {
            failed = true;
            continue;
        }

        if(shape._Fill)
        {
            const std::optional<std::vector<Area>> areas { fillAreas(shape, *polylines) };
            keep(areas ? meshFromAreas(*areas, halfPixel) : std::nullopt, shape._Name, *shape._Fill);
        }

        if(shape._Stroke)
        {
            const std::optional<std::vector<Area>> areas { strokeAreas(*shape._Stroke, *polylines, tolerance) };
            keep(areas ? meshFromAreas(*areas, halfPixel) : std::nullopt, shape._Name.empty() ? std::string {} : shape._Name + "_stroke", shape._Stroke->_Color);
        }
    }

    if(failed)
        meshes._Warnings.push_back("shapes that can't be split into triangles are left out");

    return meshes;
}

std::optional<RetroFuturaGUI::SvgMeshData> RetroFuturaGUI::SvgMeshBuilder::BuildGlow(const SvgDrawing& drawing, const f32 scale, const f32 width)
{
    SvgMeshData mesh {};

    if(!std::isfinite(scale) || 0.0f >= scale || !std::isfinite(width) || 0.0f >= width)
        return mesh;

    const f32
        tolerance { Tolerance / scale },
        halfPixel { 0.5f / scale },
        reach { width / scale };

    //Every fill and stroke together, each outline counterclockwise and each hole clockwise, so nonzero joins them. A shape Build
    //leaves out has no glow either
    std::vector<Polygon> contours {};

    const auto addContours = [&contours](const std::optional<std::vector<Area>>& areas)
    {
        if(!areas)
            return;

        for(const Area& area : *areas)
        {
            Polygon& outline { contours.emplace_back(area._Outline) };

            if(0.0f > doubleArea(outline))
                std::ranges::reverse(outline);

            for(const Polygon& areaHole : area._Holes)
            {
                Polygon& hole { contours.emplace_back(areaHole) };

                if(0.0f < doubleArea(hole))
                    std::ranges::reverse(hole);
            }
        }
    };

    for(const SvgShape& shape : drawing._Shapes)
    {
        const std::optional<std::vector<Polyline>> polylines { flatten(shape, tolerance) };

        if(!polylines)
            continue;

        if(shape._Fill)
            addContours(fillAreas(shape, *polylines));

        if(shape._Stroke)
            addContours(strokeAreas(*shape._Stroke, *polylines, tolerance));
    }

    const std::optional<std::vector<Area>> silhouette { boundaries(contours, Winding::NonZero) };

    if(!silhouette)
        return std::nullopt;

    //Rings from half a pixel inside the edge to the reach outside it, the band between two neighbours split into triangles. Each
    //ring lies at one distance from the edge, so the distance runs exactly across the straight parts of a band
    const uSize ringCount { std::clamp(static_cast<uSize>(std::ceil((width + 0.5f) / _glowRingSpacing)), uSize { 1 }, _maximumGlowRingCount) };
    std::optional<std::vector<Area>> inner { offsetAreas(*silhouette, -halfPixel, tolerance) };
    f32 innerDistance { halfPixel };

    for(uSize ring { 1 }; ringCount >= ring; ++ring)
    {
        const f32 distance { halfPixel - (halfPixel + reach) * static_cast<f32>(ring) / static_cast<f32>(ringCount) }; //to the edge, negative outside.
        std::optional<std::vector<Area>> outer { offsetAreas(*silhouette, -distance, tolerance) };

        if(!inner || !outer)
            return std::nullopt;

        addGlowBand(mesh, *inner, innerDistance, *outer, distance);
        inner = std::move(outer);
        innerDistance = distance;
    }

    return mesh;
}

std::optional<std::vector<RetroFuturaGUI::SvgMeshBuilder::Area>> RetroFuturaGUI::SvgMeshBuilder::fillAreas(const SvgShape& shape, const std::vector<Polyline>& polylines)
{
    //A fill closes every outline; one of fewer than three points has no area
    std::vector<Polygon> contours {};

    for(const Polyline& polyline : polylines)
    {
        if(3 <= polyline._Points.size())
            contours.push_back(polyline._Points);
    }

    return boundaries(contours, SvgFillRule::EvenOdd == shape._FillRule ? Winding::EvenOdd : Winding::NonZero);
}

std::optional<std::vector<RetroFuturaGUI::SvgMeshBuilder::Area>> RetroFuturaGUI::SvgMeshBuilder::strokeAreas(const SvgStroke& stroke, const std::vector<Polyline>& polylines, const f32 tolerance)
{
    if(!std::isfinite(stroke._Width))
        return std::nullopt;

    //Every piece runs counterclockwise, so nonzero joins them however they overlap
    return boundaries(strokePieces(polylines, stroke, tolerance), Winding::NonZero);
}

std::optional<std::vector<RetroFuturaGUI::SvgMeshBuilder::Polyline>> RetroFuturaGUI::SvgMeshBuilder::flatten(const SvgShape& shape, const f32 tolerance)
{
    const auto isFinite = [](const Vector2& point) { return std::isfinite(point._X) && std::isfinite(point._Y); };
    std::vector<Polyline> polylines {};
    uSize pointCount { 0 };

    for(const SvgContour& contour : shape._Contours)
    {
        Polyline polyline { ._Points = { contour._Start }, ._Closed = contour._Closed };
        Vector2 current { contour._Start };

        for(const SvgSegment& segment : contour._Segments)
        {
            if(SvgSegmentType::Cubic == segment._Type)
                flattenCubic(polyline._Points, current, segment, tolerance);
            else
                polyline._Points.push_back(segment._End);

            current = segment._End;

            if(_maximumPointCount < pointCount + polyline._Points.size())
                return std::nullopt;
        }

        //Points repeating the one before have no direction; neither does a closed outline's last one repeating its first
        polyline._Points.erase(std::unique(polyline._Points.begin(), polyline._Points.end()), polyline._Points.end());

        if(polyline._Closed && 1 < polyline._Points.size() && polyline._Points.back() == polyline._Points.front())
            polyline._Points.pop_back();

        if(!std::ranges::all_of(polyline._Points, isFinite))
            return std::nullopt;

        pointCount += polyline._Points.size();
        polylines.push_back(std::move(polyline));
    }

    return polylines;
}

void RetroFuturaGUI::SvgMeshBuilder::flattenCubic(std::vector<Vector2>& points, const Vector2& start, const SvgSegment& segment, const f32 tolerance)
{
    //Wang's formula: how many equal steps keep the pieces within the tolerance of the curve
    const f32 bend { std::max((start - 2.0f * segment._Control1 + segment._Control2).GetLength(), (segment._Control1 - 2.0f * segment._Control2 + segment._End).GetLength()) };
    const f32 steps { std::ceil(std::sqrt(0.75f * bend / tolerance)) };
    const uSize stepCount { std::isfinite(steps) ? std::clamp(static_cast<uSize>(std::max(steps, 1.0f)), uSize { 1 }, _maximumCurveSteps) : _maximumCurveSteps };

    for(uSize step { 1 }; stepCount > step; ++step)
    {
        const f32
            t { static_cast<f32>(step) / static_cast<f32>(stepCount) },
            u { 1.0f - t };
        points.push_back(u * u * u * start + 3.0f * u * u * t * segment._Control1 + 3.0f * u * t * t * segment._Control2 + t * t * t * segment._End);
    }

    points.push_back(segment._End);
}

std::vector<RetroFuturaGUI::SvgMeshBuilder::Polygon> RetroFuturaGUI::SvgMeshBuilder::strokePieces(const std::vector<Polyline>& polylines, const SvgStroke& stroke, const f32 tolerance)
{
    const f32 radius { 0.5f * stroke._Width };
    std::vector<Polygon> pieces {};

    for(const Polyline& polyline : polylines)
    {
        const std::vector<Vector2>& points { polyline._Points };
        const uSize pointCount { points.size() };

        if(0 == pointCount)
            continue;

        //An outline of no length shows only its caps: a dot, or a square lying along the axes
        if(1 == pointCount)
        {
            if(SvgLineCap::Round == stroke._Cap)
                addPiece(pieces, arcPoints(points.front(), radius, 0.0f, static_cast<f32>(Math::Tau), tolerance));
            else if(SvgLineCap::Square == stroke._Cap)
                addPiece(pieces, Polygon { points.front() + Vector2(-radius, -radius), points.front() + Vector2(radius, -radius), points.front() + Vector2(radius, radius), points.front() + Vector2(-radius, radius) });

            continue;
        }

        const uSize segmentCount { polyline._Closed ? pointCount : pointCount - 1 };

        for(uSize segment { 0 }; segmentCount > segment; ++segment)
        {
            const Vector2
                start { points[segment] },
                end { points[(segment + 1) % pointCount] },
                side { leftOf((end - start).GetNormalized()) * radius };
            addPiece(pieces, Polygon { start + side, start - side, end - side, end + side });
        }

        //A closed outline joins at every point, an open one between its ends, which get caps
        const uSize firstJoin { polyline._Closed ? uSize { 0 } : uSize { 1 } };
        const uSize joinEnd { polyline._Closed ? pointCount : pointCount - 1 };

        for(uSize point { firstJoin }; joinEnd > point; ++point)
        {
            const Vector2
                previous { points[(point + pointCount - 1) % pointCount] },
                current { points[point] },
                next { points[(point + 1) % pointCount] };
            addJoin(pieces, current, (current - previous).GetNormalized(), (next - current).GetNormalized(), stroke, tolerance);
        }

        if(polyline._Closed)
            continue;

        addCap(pieces, points.front(), (points[0] - points[1]).GetNormalized(), stroke, tolerance);
        addCap(pieces, points.back(), (points[pointCount - 1] - points[pointCount - 2]).GetNormalized(), stroke, tolerance);
    }

    return pieces;
}

void RetroFuturaGUI::SvgMeshBuilder::addJoin(std::vector<Polygon>& pieces, const Vector2& point, const Vector2& incoming, const Vector2& outgoing, const SvgStroke& stroke, const f32 tolerance)
{
    const f32
        radius { 0.5f * stroke._Width },
        turn { std::atan2(incoming._X * outgoing._Y - incoming._Y * outgoing._X, incoming.DotProduct(outgoing)) }; //positive turning left

    //The outside of a left turn lies to the right. The two segments' quads leave a wedge open there
    const f32 side { 0.0f <= turn ? -1.0f : 1.0f };
    const Vector2
        incomingOut { leftOf(incoming) * side },
        outgoingOut { leftOf(outgoing) * side },
        incomingCorner { point + incomingOut * radius },
        outgoingCorner { point + outgoingOut * radius };

    //A turn so slight that every join looks alike within the tolerance, as along a split curve, gets the cheapest
    const bool isSlight { radius * (1.0f - std::cos(0.5f * turn)) <= tolerance };

    //Each piece reaches half a radius into the turn, inside both segments' quads, instead of starting at the point on their
    //edges: rounded to Clipper2's grid, shared edges would leave slivers between the pieces, which then fade along them
    const Vector2 outward { incomingOut + outgoingOut };
    const Vector2 inside { point - (1.0e-6f < outward.GetLength() ? outward.GetNormalized() : incoming) * (0.5f * radius) };

    if(SvgLineJoin::Round == stroke._Join && !isSlight)
    {
        const f32
            fromAngle { std::atan2(incomingOut._Y, incomingOut._X) },
            sweep { std::atan2(incomingOut._X * outgoingOut._Y - incomingOut._Y * outgoingOut._X, incomingOut.DotProduct(outgoingOut)) };
        Polygon fan { arcPoints(point, radius, fromAngle, fromAngle + sweep, tolerance) };
        fan.insert(fan.begin(), inside);
        addPiece(pieces, std::move(fan));
        return;
    }

    //The miter's tip lies 1 / cos(turn / 2) radii out; past the miter limit it is beveled, as SVG says
    const f32 tipDistance { 1.0f / std::cos(0.5f * std::abs(turn)) };

    if(SvgLineJoin::Miter == stroke._Join && !isSlight && std::isfinite(tipDistance) && stroke._MiterLimit >= tipDistance)
    {
        addPiece(pieces, Polygon { inside, incomingCorner, point + outward.GetNormalized() * radius * tipDistance, outgoingCorner });
        return;
    }

    addPiece(pieces, Polygon { inside, incomingCorner, outgoingCorner });
}

void RetroFuturaGUI::SvgMeshBuilder::addCap(std::vector<Polygon>& pieces, const Vector2& point, const Vector2& direction, const SvgStroke& stroke, const f32 tolerance)
{
    const f32 radius { 0.5f * stroke._Width };
    const Vector2
        side { leftOf(direction) * radius },
        inside { point - direction * (0.5f * radius) }; //half a radius back into the line's quad, as a join reaches in

    if(SvgLineCap::Square == stroke._Cap)
    {
        addPiece(pieces, Polygon { inside + side, inside - side, point - side + direction * radius, point + side + direction * radius });
        return;
    }

    if(SvgLineCap::Round != stroke._Cap)
        return;

    //Half a circle from one side through the direction to the other
    const f32 fromAngle { std::atan2(side._Y, side._X) };
    Polygon cap { arcPoints(point, radius, fromAngle, fromAngle - static_cast<f32>(Math::Pi), tolerance) };
    cap.push_back(inside);
    addPiece(pieces, std::move(cap));
}

void RetroFuturaGUI::SvgMeshBuilder::addPiece(std::vector<Polygon>& pieces, Polygon piece)
{
    const f32 area { doubleArea(piece) };

    if(std::numeric_limits<f32>::min() >= std::abs(area))
        return;

    if(0.0f > area)
        std::ranges::reverse(piece);

    pieces.push_back(std::move(piece));
}

RetroFuturaGUI::SvgMeshBuilder::Polygon RetroFuturaGUI::SvgMeshBuilder::arcPoints(const Vector2& center, const f32 radius, const f32 fromAngle, const f32 toAngle, const f32 tolerance)
{
    //Each step's chord sags at most the tolerance below the circle
    const f32
        sweep { toAngle - fromAngle },
        stepAngle { tolerance < radius ? 2.0f * std::acos(1.0f - tolerance / radius) : static_cast<f32>(Math::Pi) },
        steps { std::ceil(std::abs(sweep) / stepAngle) };
    const uSize stepCount { std::isfinite(steps) ? std::clamp(static_cast<uSize>(std::max(steps, 1.0f)), uSize { 1 }, _maximumArcSteps) : _maximumArcSteps };
    Polygon points {};
    points.reserve(stepCount + 1);

    for(uSize step { 0 }; stepCount >= step; ++step)
    {
        const f32 angle { fromAngle + sweep * static_cast<f32>(step) / static_cast<f32>(stepCount) };
        points.push_back(center + radius * Vector2(std::cos(angle), std::sin(angle)));
    }

    return points;
}

std::optional<std::vector<RetroFuturaGUI::SvgMeshBuilder::Area>> RetroFuturaGUI::SvgMeshBuilder::boundaries(const std::vector<Polygon>& contours, const Winding winding)
{
    const auto isUsable = [](const Vector2& point) { return std::isfinite(point._X) && std::isfinite(point._Y) && _maximumCoordinate >= std::abs(point._X) && _maximumCoordinate >= std::abs(point._Y); };
    Clipper2Lib::PathsD paths {};
    paths.reserve(contours.size());

    for(const Polygon& contour : contours)
    {
        if(!std::ranges::all_of(contour, isUsable))
            return std::nullopt;

        Clipper2Lib::PathD& path { paths.emplace_back() };
        path.reserve(contour.size());

        for(const Vector2& point : contour)
            path.emplace_back(static_cast<f64>(point._X), static_cast<f64>(point._Y));
    }

    std::vector<Area> areas {};

    if(paths.empty())
        return areas;

    Clipper2Lib::PolyTreeD tree {};

    //Without collinear points, which also drops the spikes where a piece's edge lies on its neighbour's. Moved inward to fade
    //the edge, a spike would fold into a sliver
    try
    {
        const Clipper2Lib::FillRule fillRule
        {
            Winding::EvenOdd == winding ? Clipper2Lib::FillRule::EvenOdd : (Winding::Positive == winding ? Clipper2Lib::FillRule::Positive : Clipper2Lib::FillRule::NonZero)
        };
        Clipper2Lib::ClipperD clipper { _clipperDecimals };
        clipper.PreserveCollinear(false);
        clipper.AddSubject(paths);
        clipper.Execute(Clipper2Lib::ClipType::Union, fillRule, tree);
    }
    catch(const std::exception&)
    {
        return std::nullopt;
    }

    collectAreas(tree, areas);
    return areas;
}

template<typename Node>
void RetroFuturaGUI::SvgMeshBuilder::collectAreas(const Node& root, std::vector<Area>& areas)
{
    const auto toPolygon = [](const Clipper2Lib::PathD& path, Polygon& polygon)
    {
        polygon.reserve(path.size());

        for(const Clipper2Lib::PointD& point : path)
            polygon.emplace_back(static_cast<f32>(point.x), static_cast<f32>(point.y));
    };

    //Below the root and below every hole lie outlines, right below an outline its holes. Gone through without recursion,
    //since islands in holes in islands may nest deeper than the stack goes
    std::vector<const Node*> parents { &root };

    while(!parents.empty())
    {
        const Node* parent { parents.back() };
        parents.pop_back();

        if(!parent)
            continue;

        for(const auto& outline : *parent)
        {
            Area area {};
            toPolygon(outline->Polygon(), area._Outline);

            for(const auto& hole : *outline)
            {
                toPolygon(hole->Polygon(), area._Holes.emplace_back());
                parents.push_back(hole.get());
            }

            areas.push_back(std::move(area));
        }
    }
}

std::optional<RetroFuturaGUI::SvgMeshData> RetroFuturaGUI::SvgMeshBuilder::meshFromAreas(std::vector<Area> areas, const f32 halfPixel)
{
    SvgMeshData mesh {};
    std::vector<Polygon> insetRings {}; //every ring moved half a pixel in, the inside's edges
    const f32 closeness { 0.02f * halfPixel }; //a hundredth of a screen pixel

    for(Area& area : areas)
    {
        removeRepeats(area._Outline, closeness);

        if(3 > area._Outline.size())
            continue;

        for(Polygon& hole : area._Holes)
            removeRepeats(hole, closeness);

        std::erase_if(area._Holes, [](const Polygon& hole) { return 3 > hole.size(); });

        //The area lies to the left of every ring: the outline counterclockwise, its holes clockwise
        if(0.0f > doubleArea(area._Outline))
            std::ranges::reverse(area._Outline);

        for(Polygon& hole : area._Holes)
        {
            if(0.0f < doubleArea(hole))
                std::ranges::reverse(hole);
        }

        std::vector<Polygon> rings { area._Outline };
        rings.insert(rings.end(), area._Holes.begin(), area._Holes.end());

        //Each point's way inward: half a pixel from both its edges
        std::vector<Vector2>
            points {},
            inward {};

        for(const Polygon& ring : rings)
        {
            const uSize pointCount { ring.size() };

            for(uSize point { 0 }; pointCount > point; ++point)
            {
                const Vector2
                    previous { ring[(point + pointCount - 1) % pointCount] },
                    current { ring[point] },
                    next { ring[(point + 1) % pointCount] },
                    incomingNormal { leftOf((current - previous).GetNormalized()) },
                    outgoingNormal { leftOf((next - current).GetNormalized()) };
                const f32 bend { 1.0f + incomingNormal.DotProduct(outgoingNormal) };
                Vector2 offset { 1.0e-6f < bend ? (incomingNormal + outgoingNormal) / bend : incomingNormal };
                const f32 stretch { offset.GetLength() };

                if(_maximumMiterStretch < stretch)
                    offset *= _maximumMiterStretch / stretch;

                points.push_back(current);
                inward.push_back(offset);
            }
        }

        uSize insetPoint { 0 };

        for(const Polygon& ring : rings)
        {
            Polygon& inset { insetRings.emplace_back() };

            for(uSize point { 0 }; ring.size() > point; ++point, ++insetPoint)
                inset.push_back(points[insetPoint] + inward[insetPoint] * halfPixel);
        }

        //The band around every ring, from half a pixel inside its edge to half a pixel outside
        uSize firstPoint { 0 };

        for(const Polygon& ring : rings)
        {
            const u32 bandStart { static_cast<u32>(mesh._Vertices.size()) };
            const u32 pointCount { static_cast<u32>(ring.size()) };

            for(uSize point { 0 }; pointCount > point; ++point)
            {
                const Vector2
                    current { points[firstPoint + point] },
                    offset { inward[firstPoint + point] * halfPixel };
                mesh._Vertices.push_back(SvgMeshVertex { ._Position = current + offset, ._EdgeDistance = halfPixel });
                mesh._Vertices.push_back(SvgMeshVertex { ._Position = current - offset, ._EdgeDistance = -halfPixel });
            }

            for(u32 point { 0 }; pointCount > point; ++point)
            {
                const u32
                    inner { bandStart + point * 2 },
                    outer { inner + 1 },
                    nextInner { bandStart + ((point + 1) % pointCount) * 2 },
                    nextOuter { nextInner + 1 };
                mesh._Indices.insert(mesh._Indices.end(), { inner, outer, nextOuter, inner, nextOuter, nextInner });
            }

            firstPoint += ring.size();
        }
    }

    //The inside, within the moved rings. Moved half a pixel in, the edges of a part thinner than a pixel cross, and its ring
    //turns over. Positive leaves such parts to their bands. earcut fills what is left, the rings moved already: triangles over
    //the rings themselves would no longer fit once moved, as along a thin ring, a chord that just cleared the hole reaches in.
    const std::optional<std::vector<Area>> insides { boundaries(insetRings, Winding::Positive) };

    if(!insides)
        return std::nullopt;

    for(Area inside : *insides)
    {
        removeRepeats(inside._Outline, closeness);

        if(3 > inside._Outline.size())
            continue;

        for(Polygon& hole : inside._Holes)
            removeRepeats(hole, closeness);

        std::erase_if(inside._Holes, [](const Polygon& hole) { return 3 > hole.size(); });
        std::vector<Polygon> rings { inside._Outline };
        rings.insert(rings.end(), inside._Holes.begin(), inside._Holes.end());
        const u32 firstVertex { static_cast<u32>(mesh._Vertices.size()) };

        for(const Polygon& ring : rings)
        {
            for(const Vector2& point : ring)
                mesh._Vertices.push_back(SvgMeshVertex { ._Position = point, ._EdgeDistance = halfPixel });
        }

        for(const u32 index : mapbox::earcut<u32>(rings))
            mesh._Indices.push_back(firstVertex + index);
    }

    return mesh;
}

std::optional<std::vector<RetroFuturaGUI::SvgMeshBuilder::Area>> RetroFuturaGUI::SvgMeshBuilder::offsetAreas(const std::vector<Area>& areas, const f32 distance, const f32 tolerance)
{
    //Clipper2 moves the outlines away from what they enclose and the holes into it, known by their turn: each outline
    //counterclockwise, each hole clockwise
    Clipper2Lib::PathsD paths {};

    const auto addPath = [&paths](const Polygon& ring, const bool isHole)
    {
        Clipper2Lib::PathD& path { paths.emplace_back() };
        path.reserve(ring.size());

        for(const Vector2& point : ring)
            path.emplace_back(static_cast<f64>(point._X), static_cast<f64>(point._Y));

        if(isHole == (0.0f < doubleArea(ring)))
            std::ranges::reverse(path);
    };

    for(const Area& area : areas)
    {
        addPath(area._Outline, false);

        for(const Polygon& hole : area._Holes)
            addPath(hole, true);
    }

    Clipper2Lib::PathsD moved {};

    try
    {
        moved = Clipper2Lib::InflatePaths(paths, static_cast<f64>(distance), Clipper2Lib::JoinType::Round, Clipper2Lib::EndType::Polygon, 2.0, _clipperDecimals, static_cast<f64>(tolerance));
    }
    catch(const std::exception&)
    {
        return std::nullopt;
    }

    //Joined once more for the outlines' holes, which the moved paths list side by side
    std::vector<Polygon> contours {};
    contours.reserve(moved.size());

    for(const Clipper2Lib::PathD& path : moved)
    {
        Polygon& contour { contours.emplace_back() };
        contour.reserve(path.size());

        for(const Clipper2Lib::PointD& point : path)
            contour.emplace_back(static_cast<f32>(point.x), static_cast<f32>(point.y));
    }

    return boundaries(contours, Winding::NonZero);
}

void RetroFuturaGUI::SvgMeshBuilder::addGlowBand(SvgMeshData& mesh, const std::vector<Area>& inner, const f32 innerDistance, const std::vector<Area>& outer, const f32 outerDistance)
{
    //The rings never cross, so one point tells where a ring lies: in the innermost of the rings around it, as an island inside
    //a hole lies inside the hole's outline too
    const auto innermost = [](const Vector2& point, const std::vector<const Polygon*>& candidates) -> const Polygon*
    {
        const Polygon* found { nullptr };
        f32 foundArea { 0.0f };

        for(const Polygon* candidate : candidates)
        {
            const f32 area { std::abs(doubleArea(*candidate)) };

            if((!found || area < foundArea) && isInside(point, *candidate))
            {
                found = candidate;
                foundArea = area;
            }
        }

        return found;
    };

    std::vector<const Polygon*>
        outerOutlines {},
        innerHoles {};

    for(const Area& area : outer)
        outerOutlines.push_back(&area._Outline);

    for(const Area& area : inner)
    {
        for(const Polygon& hole : area._Holes)
            innerHoles.push_back(&hole);
    }

    //Inside each outer outline, around the inner outlines within it
    for(const Polygon* outerOutline : outerOutlines)
    {
        std::vector<const Polygon*> holes {};

        for(const Area& area : inner)
        {
            if(!area._Outline.empty() && outerOutline == innermost(area._Outline.front(), outerOutlines))
                holes.push_back(&area._Outline);
        }

        addRingTriangles(mesh, *outerOutline, outerDistance, holes, innerDistance);
    }

    //Inside each inner hole, around the outer holes within it
    for(const Polygon* innerHole : innerHoles)
    {
        std::vector<const Polygon*> holes {};

        for(const Area& area : outer)
        {
            for(const Polygon& hole : area._Holes)
            {
                if(!hole.empty() && innerHole == innermost(hole.front(), innerHoles))
                    holes.push_back(&hole);
            }
        }

        addRingTriangles(mesh, *innerHole, innerDistance, holes, outerDistance);
    }
}

void RetroFuturaGUI::SvgMeshBuilder::addRingTriangles(SvgMeshData& mesh, const Polygon& outline, const f32 outlineDistance, const std::vector<const Polygon*>& holes, const f32 holeDistance)
{
    if(3 > outline.size())
        return;

    const u32 firstVertex { static_cast<u32>(mesh._Vertices.size()) };
    std::vector<Polygon> rings { outline };

    for(const Vector2& point : outline)
        mesh._Vertices.push_back(SvgMeshVertex { ._Position = point, ._EdgeDistance = outlineDistance });

    for(const Polygon* hole : holes)
    {
        if(3 > hole->size())
            continue;

        rings.push_back(*hole);

        for(const Vector2& point : *hole)
            mesh._Vertices.push_back(SvgMeshVertex { ._Position = point, ._EdgeDistance = holeDistance });
    }

    for(const u32 index : mapbox::earcut<u32>(rings))
        mesh._Indices.push_back(firstVertex + index);
}

bool RetroFuturaGUI::SvgMeshBuilder::isInside(const Vector2& point, const Polygon& polygon)
{
    bool inside { false };

    for(uSize current { 0 }, previous { polygon.size() - 1 }; polygon.size() > current; previous = current++)
    {
        const Vector2
            start { polygon[previous] },
            end { polygon[current] };

        if((start._Y > point._Y) != (end._Y > point._Y) && point._X < start._X + (point._Y - start._Y) / (end._Y - start._Y) * (end._X - start._X))
            inside = !inside;
    }

    return inside;
}

void RetroFuturaGUI::SvgMeshBuilder::removeRepeats(Polygon& loop, const f32 closeness)
{
    const auto isRepeat = [closeness](const Vector2& first, const Vector2& second) { return closeness >= (second - first).GetLength(); };

    //A spike's tip: The outline arrives and leaves back the way it came, its way back never farther than the closeness from its
    //way there. Clipper2's rounding keeps the two from matching exactly
    const auto isTip = [closeness](const Vector2& before, const Vector2& tip, const Vector2& after)
    {
        const Vector2
            arriving { tip - before },
            leaving { after - tip };
        const f32 cross { arriving._X * leaving._Y - arriving._Y * leaving._X };
        return 0.0f > arriving.DotProduct(leaving) && closeness * arriving.GetLength() >= std::abs(cross);
    };

    //A point repeating the last one kept, or making it a tip, replaces it, so a removed tip can't leave a new one behind
    Polygon kept {};
    kept.reserve(loop.size());

    for(const Vector2& point : loop)
    {
        while(!kept.empty() && (isRepeat(kept.back(), point) || (1 < kept.size() && isTip(kept[kept.size() - 2], kept.back(), point))))
            kept.pop_back();

        kept.push_back(point);
    }

    //The same where the outline closes, from both ends, until neither end repeats or tips the other
    uSize first { 0 };

    while(3 <= kept.size() - first)
    {
        const uSize last { kept.size() - 1 };

        if(isRepeat(kept[last], kept[first]) || isTip(kept[last - 1], kept[last], kept[first]))
            kept.pop_back();
        else if(isTip(kept[last], kept[first], kept[first + 1]))
            ++first;
        else
            break;
    }

    loop.assign(kept.begin() + static_cast<std::ptrdiff_t>(first), kept.end());
}

f32 RetroFuturaGUI::SvgMeshBuilder::doubleArea(const Polygon& polygon)
{
    f32 area { 0.0f };

    for(uSize point { 0 }; polygon.size() > point; ++point)
    {
        const Vector2
            current { polygon[point] },
            next { polygon[(point + 1) % polygon.size()] };
        area += current._X * next._Y - next._X * current._Y;
    }

    return area;
}

RetroFuturaGUI::Vector2 RetroFuturaGUI::SvgMeshBuilder::leftOf(const Vector2& direction)
{
    return Vector2(-direction._Y, direction._X);
}

#undef mapbox
