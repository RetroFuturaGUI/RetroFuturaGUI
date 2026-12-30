#include "ShapeMesh.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <functional>
#include <gccore.h>
#include <malloc.h>
#include <numbers>
#include <print>
#include <ranges>
#include <span>
#include <utility>

const RetroFuturaGUI::ShapeMesh* RetroFuturaGUI::ShapeMesh::Find(Shape shape, const Vector2& size)
{
    shape = simplify(shape, size);
    const auto found { std::ranges::find_if(_meshes, [&shape](const std::unique_ptr<ShapeMesh>& mesh) { return mesh->_shape == shape; }) };

    if(_meshes.end() != found)
    {
        (*found)->_lastFrame = _frame;
        return found->get();
    }

    std::unique_ptr<ShapeMesh> mesh { new ShapeMesh(shape) };

    if(!mesh->_displayList && !mesh->_isAllGap)
        return nullptr;

    mesh->_lastFrame = _frame;
    _meshes.push_back(std::move(mesh));
    return _meshes.back().get();
}

void RetroFuturaGUI::ShapeMesh::Draw() const
{
    if(!_displayList)
        return;

    describeVertices();
    GX_CallDispList(_displayList.get(), _displayListSize);
}

void RetroFuturaGUI::ShapeMesh::EndFrame()
{
    std::erase_if(_meshes, [](const std::unique_ptr<ShapeMesh>& mesh) { return _keptFrameCount < _frame - mesh->_lastFrame; });
    ++_frame;
}

RetroFuturaGUI::Vector2 RetroFuturaGUI::ShapeMesh::GetCornerPosition(const u32 corner, const Vector2& size)
{
    const bool
        isLeft { 0 == corner || 3 == corner },
        isTop { 2 > corner };
    return Vector2(isLeft ? -0.5f : 0.5f, isTop ? 0.5f : -0.5f) * size;
}

RetroFuturaGUI::ShapeMesh::ShapeMesh(const Shape& shape)
    : _shape(shape)
{
    std::vector<Ring> rings { makeRings(shape) };

    if(Kind::Flat != shape._Kind)
    {
        splitEdges(rings, shape._Size);
        setGradientPlaces(rings, shape);
    }

    if(!hasGaps(shape))
    {
        record(rings);
        return;
    }

    std::vector<Piece> pieces { makePieces(rings, shape) };

    for(const GapRow& row : makeGapRows(shape))
        pieces = cutGaps(std::move(pieces), row);

    recordPieces(pieces);
}

RetroFuturaGUI::ShapeMesh::Shape RetroFuturaGUI::ShapeMesh::simplify(Shape shape, const Vector2& size)
{
    const f32 halfSide { std::min(size._X, size._Y) * 0.5f };
    const bool isFade { GxFade::Kind::None != shape._Fade._Kind };

    //Too thin for a fade on both sides
    if(!isFade && halfSide < _halfFade)
        shape._IsCrisp = true;

    //A border reaching the middle fills the shape
    if(halfSide <= shape._BorderWidth + (shape._IsCrisp ? 0.0f : _halfFade))
        shape._BorderWidth = 0.0f;

    u32 cutCorners { static_cast<u32>(shape._CutCorners) };

    for(uSize corner { 0 }; corner < _CornerCount; ++corner)
    {
        f32& radius { shape._CornerRadii[corner] };
        radius = shape._IsCrisp ? 0.0f : std::round(std::clamp(radius, 0.0f, halfSide) * _radiusSteps) / _radiusSteps;

        if(0.0f == radius)
            cutCorners &= ~(1u << corner);
    }

    shape._CutCorners = static_cast<CutCorners>(cutCorners);
    shape._Size = Kind::Flat == shape._Kind && !hasGaps(shape) ? Vector2(0.0f) : size;

    if(!isFade)
        return shape;

    //Up to here its corners change nothing else, so bigger shapes share the mesh
    const GxFade& fade { shape._Fade };
    const Vector4& radii { shape._CornerRadii };
    const f32 needed { std::max({ radii._X, radii._Y, radii._Z, radii._W }) + fade._Width + fade._RingWidth + std::max(std::abs(fade._Offset._X), std::abs(fade._Offset._Y)) + 1.0f };
    shape._FadeReach = Vector2::Minimum(size * 0.5f - Vector2(GetFadeMargin(fade)), Vector2(needed));

    if(Vector2(0.0f) == fade._Offset)
        shape._FadeReach = Vector2(std::min(shape._FadeReach._X, shape._FadeReach._Y));

    return shape;
}

std::vector<RetroFuturaGUI::ShapeMesh::Ring> RetroFuturaGUI::ShapeMesh::makeRings(const Shape& shape)
{
    if(GxFade::Kind::None != shape._Fade._Kind)
        return makeFadeRings(shape);

    const f32 width { shape._BorderWidth };
    std::vector<Ring> rings {};

    if(0.0f == width)
    {
        rings.push_back(Ring { ._Inset = shape._IsCrisp ? 0.0f : _halfFade });

        if(!shape._IsCrisp)
            rings.push_back(Ring { ._Inset = -_halfFade, ._Alpha = 0.0f });
    }
    else if(shape._IsCrisp)
    {
        rings.push_back(Ring { ._Inset = 0.0f });
        rings.push_back(Ring { ._Inset = width });
    }
    else
    {
        //Below a pixel, the fades of both edges overlap, which makes the line fainter instead of thinner
        const f32 alpha { std::min(width, 1.0f) };
        rings.push_back(Ring { ._Inset = -_halfFade, ._Alpha = 0.0f });
        rings.push_back(Ring { ._Inset = std::min(_halfFade, width - _halfFade), ._Alpha = alpha });

        if(1.0f != width)
            rings.push_back(Ring { ._Inset = std::max(_halfFade, width - _halfFade), ._Alpha = alpha });

        rings.push_back(Ring { ._Inset = width + _halfFade, ._Alpha = 0.0f });
    }

    for(Ring& ring : rings)
        for(uSize corner { 0 }; corner < _CornerCount; ++corner)
            addCorner(shape, corner, ring);

    return rings;
}

RetroFuturaGUI::GxFade RetroFuturaGUI::ShapeMesh::RoundFade(GxFade fade)
{
    const auto toStep = [](const f32 value, const f32 stepCount) { return std::round(value * stepCount) / stepCount; };
    fade._Width = std::max(toStep(fade._Width, _fadeSteps), GxFade::Kind::Shadow == fade._Kind ? 1.0f : 1.0f / _fadeSteps); //a hard shadow still fades over a pixel
    fade._RingWidth = toStep(fade._RingWidth, _radiusSteps);
    fade._CasterOpacity = toStep(fade._CasterOpacity, _opacitySteps);
    fade._Offset = Vector2(toStep(fade._Offset._X, _fadeSteps), toStep(fade._Offset._Y, _fadeSteps));
    return fade;
}

void RetroFuturaGUI::ShapeMesh::SetGaps(Shape& shape, const GxGaps& gaps)
{
    const auto cuts = [](const Vector4& gap) { return 0.0f < gap._Z && 0 != static_cast<i32>(gap._W); };

    if(cuts(gaps._Across))
        shape._GapAcross = gaps._Across;

    if(0.0f >= gaps._Depth)
        return;

    for(const Vector4& gap : gaps._Edges)
        if(cuts(gap))
            shape._EdgeGaps.push_back(gap);

    if(!shape._EdgeGaps.empty())
        shape._GapDepth = gaps._Depth;
}

f32 RetroFuturaGUI::ShapeMesh::GetFadeMargin(const GxFade& fade)
{
    switch(fade._Kind)
    {
        case GxFade::Kind::Shadow: return fade._Width * 0.5f + 1.0f;
        case GxFade::Kind::Glow: return fade._Width + 1.0f;
        default: return 0.0f;
    }
}

void RetroFuturaGUI::ShapeMesh::GrowCorners(Shape& shape, const Vector2& size, const f32 margin)
{
    const f32 halfSide { std::min(size._X, size._Y) * 0.5f };
    u32 cutCorners { static_cast<u32>(shape._CutCorners) };

    for(uSize corner { 0 }; corner < _CornerCount; ++corner)
    {
        f32& radius { shape._CornerRadii[corner] };

        if(0.0f >= radius)
            cutCorners &= ~(1u << corner); //a square corner, whose shadow is round further out

        radius = std::clamp(radius, 0.0f, halfSide) + margin * (0 != (cutCorners & 1u << corner) ? _cutInsetPerWidth : 1.0f);
    }

    shape._CutCorners = static_cast<CutCorners>(cutCorners);
}

std::vector<RetroFuturaGUI::ShapeMesh::Ring> RetroFuturaGUI::ShapeMesh::makeFadeRings(const Shape& shape)
{
    std::vector<Ring> rings {};

    for(const f32 depth : getFadeDepths(shape))
        rings.push_back(Ring { ._Inset = GetFadeMargin(shape._Fade) + depth, ._Alpha = getFadeCoverage(shape._Fade, depth) });

    for(Ring& ring : rings)
        for(uSize corner { 0 }; corner < _CornerCount; ++corner)
            addCorner(shape, corner, ring);

    return rings;
}

std::vector<f32> RetroFuturaGUI::ShapeMesh::getFadeDepths(const Shape& shape)
{
    const GxFade& fade { shape._Fade };
    const f32
        width { fade._Width },
        ringWidth { fade._RingWidth };
    std::vector<f32> depths {};
    const auto addDepths = [&depths](const f32 from, const f32 to, const u32 pieceCount)
    {
        for(uSize piece { 0 }; piece <= pieceCount; ++piece)
            depths.push_back(std::lerp(from, to, static_cast<f32>(piece) / static_cast<f32>(pieceCount)));
    };
    const auto countPieces = [](const f32 length, const f32 pieceLength, const u32 maxCount) { return std::clamp(static_cast<u32>(std::ceil(length / pieceLength)), 2u, maxCount); };
    const u32 pieceCount { countPieces(width, _pixelsPerFadePiece, _maxFadePieceCount) };

    switch(fade._Kind)
    {
        case GxFade::Kind::Shadow:
            addDepths(width * -0.5f, width * 0.5f, pieceCount);

            if(0.0f < ringWidth)
                addDepths(ringWidth - width * 0.5f, ringWidth + width * 0.5f, pieceCount);
        break;
        case GxFade::Kind::Glow:
            addDepths(-_halfFade, _halfFade, 4); //under the shape's own edge
            addDepths(-width, 0.0f, pieceCount);
        break;
        case GxFade::Kind::InwardGlow:
            addDepths(ringWidth - _halfFade, ringWidth + _halfFade, 4);
            addDepths(ringWidth, ringWidth + width, pieceCount);
        break;
        default:
        {
            const f32
                farthest { std::max(std::abs(fade._Offset._X), std::abs(fade._Offset._Y)) },
                end { 0.0f < ringWidth ? std::max(ringWidth - _halfFade, _halfFade) : _halfFade + width + farthest };
            addDepths(-_halfFade, _halfFade, 1);

            if(0.0f < ringWidth)
                addDepths(end, ringWidth + _halfFade, 1);

            if(0.0f < farthest)
            {
                //Its edges run across the rings, so these have to be close to each other
                addDepths(_halfFade, end, countPieces(end, width * 0.25f, _maxMovedPieceCount));
                break;
            }

            addDepths(0.0f, width, pieceCount);

            if(0.0f < ringWidth)
                addDepths(ringWidth - width, ringWidth, pieceCount);

            std::erase_if(depths, [&](const f32 depth) { return -_halfFade > depth || (0.0f < ringWidth && ringWidth + _halfFade < depth); });
        }
    }

    const f32 deepest { getDeepest(shape) };

    for(f32& depth : depths)
        depth = std::min(depth, deepest);

    std::ranges::sort(depths, std::greater {});
    depths.erase(std::ranges::unique(depths, [](const f32 left, const f32 right) { return 1e-2f > std::abs(left - right); }).begin(), depths.end());

    if(1 == depths.size())
        depths.push_back(depths.front()); //the triangles lie between two

    return depths;
}

f32 RetroFuturaGUI::ShapeMesh::getFadeCoverage(const GxFade& fade, const f32 depth)
{
    const auto getShadow = [&fade](const f32 distance) { return 1.0f - smoothStep(fade._Width * -0.5f, fade._Width * 0.5f, distance); };
    const auto getGlow = [&fade](const f32 distance)
    {
        //A glow under an opaque shape's edge is whole up to where the shape covers the pixel
        const f32
            covered { std::min(getEdgeCoverage(distance), 0.999f) },
            uncovered { -_halfFade > distance + 1e-3f ? 0.0f : (1.0f - covered) / (1.0f - covered * fade._CasterOpacity) };
        return uncovered * (1.0f - smoothStep(0.0f, fade._Width, std::max(distance, 0.0f)));
    };

    switch(fade._Kind)
    {
        case GxFade::Kind::Shadow: return getShadow(-depth) - (0.0f < fade._RingWidth ? getShadow(fade._RingWidth - depth) : 0.0f);
        case GxFade::Kind::Glow: return getGlow(-depth);
        case GxFade::Kind::InwardGlow: return getGlow(depth - fade._RingWidth);
        default:
        {
            const f32
                inside { getEdgeCoverage(-depth) * (0.0f < fade._RingWidth ? 1.0f - getEdgeCoverage(fade._RingWidth - depth) : 1.0f) },
                fromEdge { 0.0f < fade._RingWidth ? std::min(depth, fade._RingWidth - depth) : depth };
            return inside * (1.0f - smoothStep(0.0f, fade._Width, fromEdge));
        }
    }
}

f32 RetroFuturaGUI::ShapeMesh::getMovedCoverage(const Shape& shape, const u32 corner, const f32 depth, const Vector2& position)
{
    const GxFade& fade { shape._Fade };
    const bool isCut { isCutCorner(shape._CutCorners, corner) };
    const Vector2 fromMiddle { position - fade._Offset * GetCornerPosition(corner, Vector2(-2.0f)) - shape._FadeReach };
    const f32 radius { shape._CornerRadii[corner] };
    f32
        inside { getEdgeCoverage(-depth) },
        fromEdge { -getCornerDistance(fromMiddle, shape._FadeReach, radius, isCut) };

    if(0.0f < fade._RingWidth)
    {
        inside *= 1.0f - getEdgeCoverage(fade._RingWidth - depth);
        const f32 innerRadius { std::max(radius - fade._RingWidth * (isCut ? _cutInsetPerWidth : 1.0f), 0.0f) };
        fromEdge = std::min(fromEdge, getCornerDistance(fromMiddle, shape._FadeReach - Vector2(fade._RingWidth), innerRadius, isCut));
    }

    return inside * (1.0f - smoothStep(0.0f, fade._Width, fromEdge));
}

f32 RetroFuturaGUI::ShapeMesh::getCornerDistance(const Vector2& fromMiddle, const Vector2& halfSize, const f32 radius, const bool isCut)
{
    //roundedRectSDF and cutRectSDF in RoundedCorners.glsl
    const f32 rounding { isCut ? 0.0f : radius };
    const Vector2 beyond { Vector2(std::abs(fromMiddle._X), std::abs(fromMiddle._Y)) - halfSize + Vector2(rounding) };
    const f32 distance { Vector2::Maximum(beyond, Vector2(0.0f)).GetLength() + std::min(std::max(beyond._X, beyond._Y), 0.0f) - rounding };

    if(!isCut)
        return distance;

    return std::max(distance, (beyond._X + beyond._Y + radius) * std::numbers::sqrt2_v<f32> * 0.5f);
}

f32 RetroFuturaGUI::ShapeMesh::getEdgeCoverage(const f32 distance)
{
    return std::clamp(_halfFade - distance, 0.0f, 1.0f);
}

f32 RetroFuturaGUI::ShapeMesh::smoothStep(const f32 from, const f32 to, const f32 value)
{
    const f32 way { std::clamp((value - from) / (to - from), 0.0f, 1.0f) };
    return way * way * (3.0f - 2.0f * way);
}

f32 RetroFuturaGUI::ShapeMesh::getDeepest(const Shape& shape)
{
    return std::min(shape._FadeReach._X, shape._FadeReach._Y);
}

bool RetroFuturaGUI::ShapeMesh::isFilled(const Shape& shape)
{
    if(GxFade::Kind::None == shape._Fade._Kind)
        return 0.0f == shape._BorderWidth;

    return GxFade::Kind::Shadow == shape._Fade._Kind && 0.0f == shape._Fade._RingWidth;
}

bool RetroFuturaGUI::ShapeMesh::isCutCorner(const CutCorners cutCorners, const u32 corner)
{
    return 0 != (static_cast<u32>(cutCorners) & 1u << corner);
}

void RetroFuturaGUI::ShapeMesh::addCorner(const Shape& shape, const u32 corner, Ring& ring)
{
    const bool
        isCut { isCutCorner(shape._CutCorners, corner) },
        isMoved { Vector2(0.0f) != shape._Fade._Offset },
        startsAtSide { 0 == corner % 2 }; //clockwise, the top left and bottom right corners start at their left or right edge
    const f32
        radius { shape._CornerRadii[corner] },
        shownRadius { 0.0f == radius ? 0.0f : std::max(radius - ring._Inset * (isCut ? _cutInsetPerWidth : 1.0f), 0.0f) },
        middle { ring._Inset + shownRadius }; //how far the circle's middle lies from both edges
    const Vector2 inward { GetCornerPosition(corner, Vector2(-2.0f)) };
    const u32 segmentCount { countSegments(radius, isCut) };
    const auto addPoint = [&](const Vector2& position)
    {
        const f32 alpha { isMoved ? getMovedCoverage(shape, corner, ring._Inset - GetFadeMargin(shape._Fade), position) : ring._Alpha };
        ring._Points.push_back(Point { ._Corner = corner, ._Offset = position * inward, ._Alpha = alpha });
    };

    //Along one of the corner's edges, from the corner or toward it
    const auto addEdge = [&](const bool isSide, const bool isTowardCorner)
    {
        if(!isMoved)
            return;

        const f32 end { std::max(isSide ? shape._FadeReach._Y : shape._FadeReach._X, middle) };

        for(uSize piece { 1 }; piece <= _edgePieceCount; ++piece)
        {
            const f32 along { std::lerp(middle, end, static_cast<f32>(isTowardCorner ? _edgePieceCount + 1 - piece : piece) / static_cast<f32>(_edgePieceCount)) };
            addPoint(isSide ? Vector2(ring._Inset, along) : Vector2(along, ring._Inset));
        }
    };
    addEdge(startsAtSide, true);

    for(uSize segment { 0 }; segment <= segmentCount; ++segment)
    {
        const f32 angle { 0 == segmentCount ? 0.0f : static_cast<f32>(startsAtSide ? segment : segmentCount - segment) / static_cast<f32>(segmentCount) * std::numbers::pi_v<f32> * 0.5f };
        addPoint(Vector2(middle - shownRadius * std::cos(angle), middle - shownRadius * std::sin(angle)));
    }

    addEdge(!startsAtSide, false);
}

u32 RetroFuturaGUI::ShapeMesh::countSegments(const f32 radius, const bool isCut)
{
    if(0.0f == radius)
        return 0;

    if(isCut || _maxError >= radius)
        return 1;

    return static_cast<u32>(std::ceil(std::numbers::pi_v<f32> * 0.25f / std::acos(1.0f - _maxError / radius)));
}

void RetroFuturaGUI::ShapeMesh::splitEdges(std::vector<Ring>& rings, const Vector2& size)
{
    if(rings.empty())
        return;

    const auto cross = [](const Vector2& left, const Vector2& right) { return left._X * right._Y - left._Y * right._X; };
    const auto angleBetween = [&cross](const Vector2& from, const Vector2& to) { return std::atan2(cross(from, to), from.DotProduct(to)); };
    const uSize pointCount { rings.front()._Points.size() };
    std::vector<std::vector<Point>> splitPoints(rings.size());

    for(uSize index { 0 }; index < pointCount; ++index)
    {
        const uSize next { (index + 1) % pointCount };
        f32 widest { 0.0f };

        for(const Ring& ring : rings)
            widest = std::max(widest, std::abs(angleBetween(getPosition(ring._Points[index], size), getPosition(ring._Points[next], size))));

        const u32 pieceCount { std::max(1u, static_cast<u32>(std::ceil(widest / _widestAngle))) };
        const Vector2
            from { getPosition(rings.front()._Points[index], size) },
            to { getPosition(rings.front()._Points[next], size) };
        const f32
            fromAngle { std::atan2(from._Y, from._X) },
            angle { angleBetween(from, to) };

        for(uSize piece { 0 }; piece < pieceCount; ++piece)
        {
            //Where the ray at this angle meets the edge, as a part of the way along it
            const f32
                share { static_cast<f32>(piece) / static_cast<f32>(pieceCount) },
                rayAngle { fromAngle + angle * share };
            const Vector2 ray { std::cos(rayAngle), std::sin(rayAngle) };
            const f32
                fromDistance { cross(from, ray) },
                span { fromDistance - cross(to, ray) },
                way { 0 == piece ? 0.0f : 1e-6f > std::abs(span) ? share : std::clamp(fromDistance / span, 0.0f, 1.0f) };

            for(uSize ring { 0 }; ring < rings.size(); ++ring)
            {
                const Point
                    & start { rings[ring]._Points[index] },
                    & end { rings[ring]._Points[next] };
                const Vector2 position { Vector2::Interpolate(getPosition(start, size), getPosition(end, size), way) };
                splitPoints[ring].push_back(Point { ._Corner = start._Corner, ._Offset = position - GetCornerPosition(start._Corner, size), ._Alpha = std::lerp(start._Alpha, end._Alpha, way) });
            }
        }
    }

    for(uSize ring { 0 }; ring < rings.size(); ++ring)
        rings[ring]._Points = std::move(splitPoints[ring]);
}

void RetroFuturaGUI::ShapeMesh::setGradientPlaces(std::vector<Ring>& rings, const Shape& shape)
{
    if(rings.empty())
        return;

    const uSize pointCount { rings.front()._Points.size() };
    const f32 farthest { (shape._Size * 0.5f).GetLength() };
    f32 previousTurn { 0.0f };

    //The first point comes again at the end, a whole turn on, so no triangle spans the jump from 1 back to 0
    for(uSize index { 0 }; index <= pointCount; ++index)
        for(Ring& ring : rings)
        {
            const Vector2 position { getPosition(ring._Points[index % pointCount], shape._Size) };
            const f32 distance { position.GetLength() };

            if(Kind::Radial == shape._Kind)
            {
                ring._GradientPlaces.push_back(Vector2(distance / farthest, 1.0f));
                continue;
            }

            f32 turn { (std::atan2(position._Y, position._X) / std::numbers::pi_v<f32> + 1.0f) * 0.5f };
            turn += std::round(previousTurn - turn);

            if(&rings.front() == &ring)
                previousTurn = turn;

            //Divided per pixel by the distance, so the colors run straight out from the middle
            ring._GradientPlaces.push_back(Vector2(turn, 1.0f) * distance);
        }
}

RetroFuturaGUI::Vector2 RetroFuturaGUI::ShapeMesh::getPosition(const Point& point, const Vector2& size)
{
    return GetCornerPosition(point._Corner, size) + point._Offset;
}

void RetroFuturaGUI::ShapeMesh::record(const std::vector<Ring>& rings)
{
    if(rings.empty())
        return;

    const bool
        isFlat { Kind::Flat == _shape._Kind },
        isFilled { ShapeMesh::isFilled(_shape) };
    const uSize
        pointCount { rings.front()._Points.size() },
        fanCount { !isFilled ? 0 : isFlat ? pointCount : pointCount + 2 }, //around the first point, or around the middle
        stripCount { (pointCount + 1) * 2 },
        vertexSize { getVertexSize() };

    if(!startRecording(_commandSize + fanCount * vertexSize + (rings.size() - 1) * (_commandSize + stripCount * vertexSize)))
        return;

    if(isFilled)
    {
        GX_Begin(GX_TRIANGLEFAN, GX_VTXFMT1, static_cast<u16>(fanCount));

        if(!isFlat)
            writeVertex(_MiddleMatrix, Vector2(0.0f), 1.0f, getMiddlePlace(_shape._Kind));

        for(uSize index { 0 }; index < fanCount - (isFlat ? 0 : 1); ++index)
            writeVertex(rings.front(), index);

        GX_End();
    }

    for(uSize ring { 1 }; ring < rings.size(); ++ring)
    {
        GX_Begin(GX_TRIANGLESTRIP, GX_VTXFMT1, static_cast<u16>(stripCount));

        for(uSize index { 0 }; index <= pointCount; ++index)
        {
            writeVertex(rings[ring - 1], index);
            writeVertex(rings[ring], index);
        }

        GX_End();
    }

    endRecording();
}

bool RetroFuturaGUI::ShapeMesh::startRecording(const uSize byteCount)
{
    const uSize capacity { (byteCount + 31) / 32 * 32 + 64 }; //GX_EndDispList needs room to spare
    _displayList.reset(static_cast<u8*>(memalign(32, capacity)));

    if(!_displayList)
    {
        std::println("ERROR::GX: no memory left for a shape of {} bytes", capacity);
        return false;
    }

    DCInvalidateRange(_displayList.get(), capacity);
    describeVertices();
    GX_BeginDispList(_displayList.get(), static_cast<u32>(capacity));
    return true;
}

void RetroFuturaGUI::ShapeMesh::endRecording()
{
    _displayListSize = GX_EndDispList();

    if(0 == _displayListSize)
        _displayList.reset();
}

uSize RetroFuturaGUI::ShapeMesh::getVertexSize() const
{
    return 1 + getIndexedPlaceCount() + 2 * sizeof(f32) + 4 + (Kind::Flat == _shape._Kind ? 0 : 2 * sizeof(f32));
}

RetroFuturaGUI::Vector2 RetroFuturaGUI::ShapeMesh::getMiddlePlace(const Kind kind)
{
    //Every angle meets in the middle. Not quite 0, as GX divides by the second value
    return Kind::Radial == kind ? Vector2(0.0f, 1.0f) : Vector2(0.5f, 1.0f) * _middleDistance;
}

bool RetroFuturaGUI::ShapeMesh::hasGaps(const Shape& shape)
{
    return !shape._EdgeGaps.empty() || 0.0f < shape._GapAcross._Z;
}

std::vector<RetroFuturaGUI::ShapeMesh::GapRow> RetroFuturaGUI::ShapeMesh::makeGapRows(const Shape& shape)
{
    //Clockwise from the top, as BorderEdge counts
    static constexpr std::array<std::array<f32, 2>, _CornerCount> towardEdges {{ { 0.0f, 1.0f }, { 1.0f, 0.0f }, { 0.0f, -1.0f }, { -1.0f, 0.0f } }};
    const Vector2 halfSize { shape._Size * 0.5f };
    std::vector<GapRow> rows {};

    for(uSize edge { 0 }; edge < _CornerCount; ++edge)
    {
        const bool isAcross { 0 == edge % 2 }; //the top and bottom edges run from left to right, the others from top to bottom.
        const f32 halfLength { isAcross ? halfSize._X : halfSize._Y };
        GapRow row
        {
            ._TowardEdge = Vector2(towardEdges[edge][0], towardEdges[edge][1]),
            ._Along = isAcross ? Vector2(1.0f, 0.0f) : Vector2(0.0f, 1.0f),
            ._EdgeStart = (isAcross ? halfSize._Y : halfSize._X) - shape._GapDepth
        };

        for(const Vector4& gap : shape._EdgeGaps)
        {
            const u32 packedEdge { static_cast<u32>(gap._X + 0.5f) };

            if(edge != (packedEdge & 3u))
                continue;

            const f32 direction { isAcross == (0 == (packedEdge & 4u)) ? 1.0f : -1.0f }; //y runs up, so a side's pattern starts at the high end.
            addStretches(row, gap, -halfLength * direction, direction, halfLength * 2.0f);
        }

        joinStretches(row);

        if(!row._Stretches.empty())
            rows.push_back(std::move(row));
    }

    if(0.0f >= shape._GapAcross._Z)
        return rows;

    //From the corner where the pattern starts, as in BackgroundGap.glsl
    const f32 angle { Math::DegreesToRadians(shape._GapAcross._X) };
    const Vector2 along { std::cos(angle), std::sin(angle) };
    const f32 halfLength { std::abs(along._X) * halfSize._X + std::abs(along._Y) * halfSize._Y };
    GapRow row { ._TowardEdge = Vector2(0.0f), ._Along = along, ._EdgeStart = -1.0f };
    addStretches(row, shape._GapAcross, -halfLength, 1.0f, halfLength * 2.0f);
    joinStretches(row);
    rows.push_back(std::move(row));
    return rows;
}

void RetroFuturaGUI::ShapeMesh::addStretches(GapRow& row, const Vector4& gap, const f32 start, const f32 direction, const f32 length)
{
    const f32 period { gap._Y + gap._Z };

    if(0.0f >= period)
        return;

    const i32 repeat { static_cast<i32>(gap._W) };
    const uSize gapCount { 0 > repeat ? _maxGapsPerPattern : std::min(static_cast<uSize>(repeat), static_cast<uSize>(_maxGapsPerPattern)) };

    for(uSize index { 0 }; index < gapCount; ++index)
    {
        f32
            from { static_cast<f32>(index) * period + gap._Y },
            to { static_cast<f32>(index + 1) * period };

        if(length <= from)
            return;

        //At the ends of the edge. The pixel it fades over goes too
        if(0.0f >= from)
            from = -1.0f;

        if(length <= to)
            to = length + 1.0f;

        const f32
            first { start + from * direction },
            last { start + to * direction };
        row._Stretches.push_back(GapRow::Stretch { ._From = std::min(first, last), ._To = std::max(first, last) });
    }
}

void RetroFuturaGUI::ShapeMesh::joinStretches(GapRow& row)
{
    std::ranges::sort(row._Stretches, {}, &GapRow::Stretch::_From);
    std::vector<GapRow::Stretch> joined {};

    for(const GapRow::Stretch& stretch : row._Stretches)
    {
        if(joined.empty() || joined.back()._To + _smallestCut < stretch._From)
        {
            joined.push_back(stretch);
            continue;
        }

        joined.back()._To = std::max(joined.back()._To, stretch._To);
    }

    row._Stretches = std::move(joined);
}

std::vector<RetroFuturaGUI::ShapeMesh::Piece> RetroFuturaGUI::ShapeMesh::makePieces(const std::vector<Ring>& rings, const Shape& shape)
{
    std::vector<Piece> pieces {};

    if(rings.empty())
        return pieces;

    const bool isFlat { Kind::Flat == shape._Kind };
    const uSize pointCount { rings.front()._Points.size() };
    const auto makeVertex = [&](const Ring& ring, const uSize index)
    {
        const Point& point { ring._Points[index % pointCount] };
        return Vertex { ._Position = getPosition(point, shape._Size), ._Alpha = point._Alpha, ._GradientPlace = isFlat ? Vector2(0.0f) : ring._GradientPlaces[index] };
    };

    if(isFilled(shape))
    {
        const Ring& ring { rings.front() };
        const Vertex middle { isFlat ? makeVertex(ring, 0) : Vertex { ._Position = Vector2(0.0f), ._Alpha = 1.0f, ._GradientPlace = getMiddlePlace(shape._Kind) } };

        for(uSize index { isFlat ? 1u : 0u }; index < pointCount - (isFlat ? 1 : 0); ++index)
            pieces.push_back(Piece { middle, makeVertex(ring, index), makeVertex(ring, index + 1) });
    }

    for(uSize ring { 1 }; ring < rings.size(); ++ring)
        for(uSize index { 0 }; index < pointCount; ++index)
        {
            const Vertex
                outer { makeVertex(rings[ring - 1], index) },
                inner { makeVertex(rings[ring], index) },
                nextOuter { makeVertex(rings[ring - 1], index + 1) },
                nextInner { makeVertex(rings[ring], index + 1) };
            pieces.push_back(Piece { outer, inner, nextOuter });
            pieces.push_back(Piece { nextOuter, inner, nextInner });
        }

    return pieces;
}

std::vector<RetroFuturaGUI::ShapeMesh::Piece> RetroFuturaGUI::ShapeMesh::cutGaps(std::vector<Piece> pieces, const GapRow& row)
{
    std::vector<Piece> left {};
    left.reserve(pieces.size());
    const auto keep = [&left](Piece& piece)
    {
        if(!piece.empty())
            left.push_back(std::move(piece));
    };

    for(const Piece& piece : pieces)
    {
        Piece
            before {},
            rest {};
        split(piece, row._TowardEdge, row._EdgeStart, before, rest);
        keep(before);

        for(const GapRow::Stretch& stretch : row._Stretches)
        {
            if(rest.empty())
                break;

            const auto [lowest, highest] { std::ranges::minmax(rest | std::views::transform([&row](const Vertex& vertex) { return vertex._Position.DotProduct(row._Along); })) };

            if(highest <= stretch._From)
                break;

            if(lowest >= stretch._To)
                continue;

            Piece
                inGap {},
                gapAndRest {};
            split(rest, row._Along, stretch._From, before, gapAndRest);
            keep(before);
            split(gapAndRest, row._Along, stretch._To, inGap, rest);
        }

        keep(rest);
    }

    return left;
}

void RetroFuturaGUI::ShapeMesh::split(const Piece& piece, const Vector2& direction, const f32 limit, Piece& before, Piece& beyond)
{
    before.clear();
    beyond.clear();
    bool
        hasBefore { false },
        hasBeyond { false };
    const auto getDistance = [&](const Vertex& vertex)
    {
        const f32 distance { vertex._Position.DotProduct(direction) - limit };
        return _smallestCut > std::abs(distance) ? 0.0f : distance;
    };

    for(uSize index { 0 }; index < piece.size(); ++index)
    {
        const Vertex
            & from { piece[index] },
            & to { piece[(index + 1) % piece.size()] };
        const f32
            distance { getDistance(from) },
            nextDistance { getDistance(to) };
        hasBefore |= 0.0f > distance;
        hasBeyond |= 0.0f < distance;

        if(0.0f >= distance)
            before.push_back(from);

        if(0.0f <= distance)
            beyond.push_back(from);

        if(0.0f <= distance * nextDistance)
            continue;

        //The edge crosses the line
        const f32 way { distance / (distance - nextDistance) };
        const Vertex crossing
        {
            ._Position = Vector2::Interpolate(from._Position, to._Position, way),
            ._Alpha = std::lerp(from._Alpha, to._Alpha, way),
            ._GradientPlace = Vector2::Interpolate(from._GradientPlace, to._GradientPlace, way)
        };
        before.push_back(crossing);
        beyond.push_back(crossing);
    }

    if(!hasBefore)
        before.clear();

    if(!hasBeyond)
        beyond.clear();
}

void RetroFuturaGUI::ShapeMesh::recordPieces(const std::vector<Piece>& pieces)
{
    //Around each piece's first corner
    std::vector<Vertex> vertices {};

    for(const Piece& piece : pieces)
        for(uSize index { 2 }; index < piece.size(); ++index)
            vertices.insert(vertices.end(), { piece.front(), piece[index - 1], piece[index] });

    if(vertices.empty())
    {
        _isAllGap = true;
        return;
    }

    if(!startRecording((vertices.size() / _verticesPerBatch + 1) * _commandSize + vertices.size() * getVertexSize()))
        return;

    const Vector2 corner { GetCornerPosition(0, _shape._Size) }; //the size is known, so one corner does for all.

    for(uSize start { 0 }; start < vertices.size(); start += _verticesPerBatch)
    {
        const std::span<const Vertex> batch { std::span<const Vertex>(vertices).subspan(start, std::min(vertices.size() - start, static_cast<uSize>(_verticesPerBatch))) };
        GX_Begin(GX_TRIANGLES, GX_VTXFMT1, static_cast<u16>(batch.size()));

        for(const Vertex& vertex : batch)
            writeVertex(0, vertex._Position - corner, vertex._Alpha, vertex._GradientPlace);

        GX_End();
    }

    endRecording();
}

void RetroFuturaGUI::ShapeMesh::writeVertex(const Ring& ring, const uSize index) const
{
    const Point& point { ring._Points[index % ring._Points.size()] };
    writeVertex(point._Corner, point._Offset, point._Alpha, Kind::Flat == _shape._Kind ? Vector2(0.0f) : ring._GradientPlaces[index]);
}

void RetroFuturaGUI::ShapeMesh::writeVertex(const u32 matrix, const Vector2& position, const f32 alpha, const Vector2& gradientPlace) const
{
    const u8 matrixOffset { static_cast<u8>(matrix * _MatrixStep) };
    GX_MatrixIndex1x8(GX_PNMTX0 + matrixOffset);

    for(uSize place { 0 }; place < getIndexedPlaceCount(); ++place)
        GX_MatrixIndex1x8(GX_TEXMTX0 + matrixOffset);

    GX_Position2f32(position._X, position._Y);
    GX_Color4u8(255, 255, 255, static_cast<u8>(std::lround(std::clamp(alpha, 0.0f, 1.0f) * 255.0f)));

    if(Kind::Flat != _shape._Kind)
        GX_TexCoord2f32(gradientPlace._X, gradientPlace._Y);
}

u32 RetroFuturaGUI::ShapeMesh::getFirstIndexedPlace() const
{
    return Kind::Flat == _shape._Kind ? 0 : 1; //the first is the place along the gradient then, which is the same from every corner
}

u32 RetroFuturaGUI::ShapeMesh::getIndexedPlaceCount() const
{
    if(_shape._IsLayered)
        return 8 - getFirstIndexedPlace();

    return Kind::Flat == _shape._Kind ? 1 : 0;
}

void RetroFuturaGUI::ShapeMesh::describeVertices() const
{
    GX_ClearVtxDesc();
    GX_SetVtxDesc(GX_VA_PTNMTXIDX, GX_DIRECT);

    for(uSize place { 0 }; place < getIndexedPlaceCount(); ++place)
        GX_SetVtxDesc(static_cast<u8>(GX_VA_TEX0MTXIDX + getFirstIndexedPlace() + place), GX_DIRECT);

    if(Kind::Flat != _shape._Kind)
        GX_SetVtxDesc(GX_VA_TEX0, GX_DIRECT);

    GX_SetVtxDesc(GX_VA_POS, GX_DIRECT);
    GX_SetVtxDesc(GX_VA_CLR0, GX_DIRECT);
    GX_SetVtxAttrFmt(GX_VTXFMT1, GX_VA_POS, GX_POS_XY, GX_F32, 0);
    GX_SetVtxAttrFmt(GX_VTXFMT1, GX_VA_CLR0, GX_CLR_RGBA, GX_RGBA8, 0);
    GX_SetVtxAttrFmt(GX_VTXFMT1, GX_VA_TEX0, GX_TEX_ST, GX_F32, 0);
}