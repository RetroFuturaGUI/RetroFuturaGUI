#include "SvgMeshBuilder.hpp"
#if defined(_MSC_VER)
    #pragma warning(push)
    #pragma warning(disable: 4702) //Clipper2's error checks end in a throw, so the code after them never runs
#endif
#include <clipper2/clipper.h>
#if defined(_MSC_VER)
    #pragma warning(pop)
#endif
#include <mapbox/earcut.hpp>
#include <glm/gtc/constants.hpp>
#include <algorithm>
#include <cmath>
#include <exception>
#include <limits>
#include <utility>

//earcut reads a point's coordinates through these
namespace mapbox::util
{
    template<> struct nth<0, glm::vec2>
    {
        static f32 get(const glm::vec2& point) { return point.x; }
    };

    template<> struct nth<1, glm::vec2>
    {
        static f32 get(const glm::vec2& point) { return point.y; }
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
    const auto keep = [&meshes, &failed](std::optional<SvgMeshData> mesh, std::string name, const glm::vec4& color)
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
            //A fill closes every outline; one of fewer than three points has no area
            std::vector<Polygon> contours {};

            for(const Polyline& polyline : *polylines)
            {
                if(3 <= polyline._Points.size())
                    contours.push_back(polyline._Points);
            }

            const std::optional<std::vector<Area>> areas { boundaries(contours, SvgFillRule::EvenOdd == shape._FillRule ? Winding::EvenOdd : Winding::NonZero) };
            keep(areas ? meshFromAreas(*areas, halfPixel) : std::nullopt, shape._Name, *shape._Fill);
        }

        if(shape._Stroke)
        {
            //Every piece runs counterclockwise, so nonzero joins them however they overlap
            const std::optional<std::vector<Area>> areas
            {
                std::isfinite(shape._Stroke->_Width) ? boundaries(strokePieces(*polylines, *shape._Stroke, tolerance), Winding::NonZero) : std::nullopt
            };
            keep(areas ? meshFromAreas(*areas, halfPixel) : std::nullopt, shape._Name.empty() ? std::string {} : shape._Name + "_stroke", shape._Stroke->_Color);
        }
    }

    if(failed)
        meshes._Warnings.push_back("shapes that can't be split into triangles are left out");

    return meshes;
}

std::optional<std::vector<RetroFuturaGUI::SvgMeshBuilder::Polyline>> RetroFuturaGUI::SvgMeshBuilder::flatten(const SvgShape& shape, const f32 tolerance)
{
    const auto isFinite = [](const glm::vec2& point) { return std::isfinite(point.x) && std::isfinite(point.y); };
    std::vector<Polyline> polylines {};
    uSize pointCount { 0 };

    for(const SvgContour& contour : shape._Contours)
    {
        Polyline polyline { ._Points = { contour._Start }, ._Closed = contour._Closed };
        glm::vec2 current { contour._Start };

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

void RetroFuturaGUI::SvgMeshBuilder::flattenCubic(std::vector<glm::vec2>& points, const glm::vec2& start, const SvgSegment& segment, const f32 tolerance)
{
    //Wang's formula: how many equal steps keep the pieces within the tolerance of the curve
    const f32 bend { std::max(glm::length(start - 2.0f * segment._Control1 + segment._Control2), glm::length(segment._Control1 - 2.0f * segment._Control2 + segment._End)) };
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
        const std::vector<glm::vec2>& points { polyline._Points };
        const uSize pointCount { points.size() };

        if(0 == pointCount)
            continue;

        //An outline of no length shows only its caps: a dot, or a square lying along the axes
        if(1 == pointCount)
        {
            if(SvgLineCap::Round == stroke._Cap)
                addPiece(pieces, arcPoints(points.front(), radius, 0.0f, glm::two_pi<f32>(), tolerance));
            else if(SvgLineCap::Square == stroke._Cap)
                addPiece(pieces, Polygon { points.front() + glm::vec2(-radius, -radius), points.front() + glm::vec2(radius, -radius), points.front() + glm::vec2(radius, radius), points.front() + glm::vec2(-radius, radius) });

            continue;
        }

        const uSize segmentCount { polyline._Closed ? pointCount : pointCount - 1 };

        for(uSize segment { 0 }; segmentCount > segment; ++segment)
        {
            const glm::vec2
                start { points[segment] },
                end { points[(segment + 1) % pointCount] },
                side { leftOf(glm::normalize(end - start)) * radius };
            addPiece(pieces, Polygon { start + side, start - side, end - side, end + side });
        }

        //A closed outline joins at every point, an open one between its ends, which get caps
        const uSize firstJoin { polyline._Closed ? uSize { 0 } : uSize { 1 } };
        const uSize joinEnd { polyline._Closed ? pointCount : pointCount - 1 };

        for(uSize point { firstJoin }; joinEnd > point; ++point)
        {
            const glm::vec2
                previous { points[(point + pointCount - 1) % pointCount] },
                current { points[point] },
                next { points[(point + 1) % pointCount] };
            addJoin(pieces, current, glm::normalize(current - previous), glm::normalize(next - current), stroke, tolerance);
        }

        if(polyline._Closed)
            continue;

        addCap(pieces, points.front(), glm::normalize(points[0] - points[1]), stroke, tolerance);
        addCap(pieces, points.back(), glm::normalize(points[pointCount - 1] - points[pointCount - 2]), stroke, tolerance);
    }

    return pieces;
}

void RetroFuturaGUI::SvgMeshBuilder::addJoin(std::vector<Polygon>& pieces, const glm::vec2& point, const glm::vec2& incoming, const glm::vec2& outgoing, const SvgStroke& stroke, const f32 tolerance)
{
    const f32
        radius { 0.5f * stroke._Width },
        turn { std::atan2(incoming.x * outgoing.y - incoming.y * outgoing.x, glm::dot(incoming, outgoing)) }; //positive turning left

    //The outside of a left turn lies to the right. The two segments' quads leave a wedge open there
    const f32 side { 0.0f <= turn ? -1.0f : 1.0f };
    const glm::vec2
        incomingOut { leftOf(incoming) * side },
        outgoingOut { leftOf(outgoing) * side },
        incomingCorner { point + incomingOut * radius },
        outgoingCorner { point + outgoingOut * radius };

    //A turn so slight that every join looks alike within the tolerance, as along a split curve, gets the cheapest
    const bool isSlight { radius * (1.0f - std::cos(0.5f * turn)) <= tolerance };

    //Each piece reaches half a radius into the turn, inside both segments' quads, instead of starting at the point on their
    //edges: rounded to Clipper2's grid, shared edges would leave slivers between the pieces, which then fade along them
    const glm::vec2 outward { incomingOut + outgoingOut };
    const glm::vec2 inside { point - (1.0e-6f < glm::length(outward) ? glm::normalize(outward) : incoming) * (0.5f * radius) };

    if(SvgLineJoin::Round == stroke._Join && !isSlight)
    {
        const f32
            fromAngle { std::atan2(incomingOut.y, incomingOut.x) },
            sweep { std::atan2(incomingOut.x * outgoingOut.y - incomingOut.y * outgoingOut.x, glm::dot(incomingOut, outgoingOut)) };
        Polygon fan { arcPoints(point, radius, fromAngle, fromAngle + sweep, tolerance) };
        fan.insert(fan.begin(), inside);
        addPiece(pieces, std::move(fan));
        return;
    }

    //The miter's tip lies 1 / cos(turn / 2) radii out; past the miter limit it is beveled, as SVG says
    const f32 tipDistance { 1.0f / std::cos(0.5f * std::abs(turn)) };

    if(SvgLineJoin::Miter == stroke._Join && !isSlight && std::isfinite(tipDistance) && stroke._MiterLimit >= tipDistance)
    {
        addPiece(pieces, Polygon { inside, incomingCorner, point + glm::normalize(outward) * radius * tipDistance, outgoingCorner });
        return;
    }

    addPiece(pieces, Polygon { inside, incomingCorner, outgoingCorner });
}

void RetroFuturaGUI::SvgMeshBuilder::addCap(std::vector<Polygon>& pieces, const glm::vec2& point, const glm::vec2& direction, const SvgStroke& stroke, const f32 tolerance)
{
    const f32 radius { 0.5f * stroke._Width };
    const glm::vec2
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
    const f32 fromAngle { std::atan2(side.y, side.x) };
    Polygon cap { arcPoints(point, radius, fromAngle, fromAngle - glm::pi<f32>(), tolerance) };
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

RetroFuturaGUI::SvgMeshBuilder::Polygon RetroFuturaGUI::SvgMeshBuilder::arcPoints(const glm::vec2& center, const f32 radius, const f32 fromAngle, const f32 toAngle, const f32 tolerance)
{
    //Each step's chord sags at most the tolerance below the circle
    const f32
        sweep { toAngle - fromAngle },
        stepAngle { tolerance < radius ? 2.0f * std::acos(1.0f - tolerance / radius) : glm::pi<f32>() },
        steps { std::ceil(std::abs(sweep) / stepAngle) };
    const uSize stepCount { std::isfinite(steps) ? std::clamp(static_cast<uSize>(std::max(steps, 1.0f)), uSize { 1 }, _maximumArcSteps) : _maximumArcSteps };
    Polygon points {};
    points.reserve(stepCount + 1);

    for(uSize step { 0 }; stepCount >= step; ++step)
    {
        const f32 angle { fromAngle + sweep * static_cast<f32>(step) / static_cast<f32>(stepCount) };
        points.push_back(center + radius * glm::vec2(std::cos(angle), std::sin(angle)));
    }

    return points;
}

std::optional<std::vector<RetroFuturaGUI::SvgMeshBuilder::Area>> RetroFuturaGUI::SvgMeshBuilder::boundaries(const std::vector<Polygon>& contours, const Winding winding)
{
    const auto isUsable = [](const glm::vec2& point) { return std::isfinite(point.x) && std::isfinite(point.y) && _maximumCoordinate >= std::abs(point.x) && _maximumCoordinate >= std::abs(point.y); };
    Clipper2Lib::PathsD paths {};
    paths.reserve(contours.size());

    for(const Polygon& contour : contours)
    {
        if(!std::ranges::all_of(contour, isUsable))
            return std::nullopt;

        Clipper2Lib::PathD& path { paths.emplace_back() };
        path.reserve(contour.size());

        for(const glm::vec2& point : contour)
            path.emplace_back(static_cast<f64>(point.x), static_cast<f64>(point.y));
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
        std::vector<glm::vec2>
            points {},
            inward {};

        for(const Polygon& ring : rings)
        {
            const uSize pointCount { ring.size() };

            for(uSize point { 0 }; pointCount > point; ++point)
            {
                const glm::vec2
                    previous { ring[(point + pointCount - 1) % pointCount] },
                    current { ring[point] },
                    next { ring[(point + 1) % pointCount] },
                    incomingNormal { leftOf(glm::normalize(current - previous)) },
                    outgoingNormal { leftOf(glm::normalize(next - current)) };
                const f32 bend { 1.0f + glm::dot(incomingNormal, outgoingNormal) };
                glm::vec2 offset { 1.0e-6f < bend ? (incomingNormal + outgoingNormal) / bend : incomingNormal };
                const f32 stretch { glm::length(offset) };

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

            for(u32 point { 0 }; pointCount > point; ++point)
            {
                const glm::vec2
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
            for(const glm::vec2& point : ring)
                mesh._Vertices.push_back(SvgMeshVertex { ._Position = point, ._EdgeDistance = halfPixel });
        }

        for(const u32 index : mapbox::earcut<u32>(rings))
            mesh._Indices.push_back(firstVertex + index);
    }

    return mesh;
}

void RetroFuturaGUI::SvgMeshBuilder::removeRepeats(Polygon& loop, const f32 closeness)
{
    const auto isRepeat = [closeness](const glm::vec2& first, const glm::vec2& second) { return closeness >= glm::length(second - first); };

    //A spike's tip: The outline arrives and leaves back the way it came, its way back never farther than the closeness from its
    //way there. Clipper2's rounding keeps the two from matching exactly
    const auto isTip = [closeness](const glm::vec2& before, const glm::vec2& tip, const glm::vec2& after)
    {
        const glm::vec2
            arriving { tip - before },
            leaving { after - tip };
        const f32 cross { arriving.x * leaving.y - arriving.y * leaving.x };
        return 0.0f > glm::dot(arriving, leaving) && closeness * glm::length(arriving) >= std::abs(cross);
    };

    //A point repeating the last one kept, or making it a tip, replaces it, so a removed tip can't leave a new one behind
    Polygon kept {};
    kept.reserve(loop.size());

    for(const glm::vec2& point : loop)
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
        const glm::vec2
            current { polygon[point] },
            next { polygon[(point + 1) % polygon.size()] };
        area += current.x * next.y - next.x * current.y;
    }

    return area;
}

glm::vec2 RetroFuturaGUI::SvgMeshBuilder::leftOf(const glm::vec2& direction)
{
    return glm::vec2(-direction.y, direction.x);
}