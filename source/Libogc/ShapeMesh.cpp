#include "ShapeMesh.hpp"
#include <algorithm>
#include <cmath>
#include <gccore.h>
#include <malloc.h>
#include <numbers>
#include <print>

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

    if(!mesh->_displayList)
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

    record(rings);
}

RetroFuturaGUI::ShapeMesh::Shape RetroFuturaGUI::ShapeMesh::simplify(Shape shape, const Vector2& size)
{
    const f32 halfSide { std::min(size._X, size._Y) * 0.5f };

    //Too thin for a fade on both sides
    if(halfSide < _halfFade)
        shape._IsCrisp = true;

    //A border reaching the middle fills the shape
    if(halfSide <= shape._BorderWidth + (shape._IsCrisp ? 0.0f : _halfFade))
        shape._BorderWidth = 0.0f;

    u32 cutCorners { static_cast<u32>(shape._CutCorners) };

    for(u32 corner { 0 }; corner < _CornerCount; ++corner)
    {
        f32& radius { shape._CornerRadii[corner] };
        radius = shape._IsCrisp ? 0.0f : std::round(std::clamp(radius, 0.0f, halfSide) * _radiusSteps) / _radiusSteps;

        if(0.0f == radius)
            cutCorners &= ~(1u << corner);
    }

    shape._CutCorners = static_cast<CutCorners>(cutCorners);
    shape._Size = Kind::Flat == shape._Kind ? Vector2(0.0f) : size;
    return shape;
}

std::vector<RetroFuturaGUI::ShapeMesh::Ring> RetroFuturaGUI::ShapeMesh::makeRings(const Shape& shape)
{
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
        for(u32 corner { 0 }; corner < _CornerCount; ++corner)
            addCorner(shape, corner, ring);

    return rings;
}

void RetroFuturaGUI::ShapeMesh::addCorner(const Shape& shape, const u32 corner, Ring& ring)
{
    const bool
        isCut { 0 != (static_cast<u32>(shape._CutCorners) & 1u << corner) },
        startsAtSide { 0 == corner % 2 }; //clockwise, the top left and bottom right corners start at their left or right edge
    const f32
        radius { shape._CornerRadii[corner] },
        shownRadius { 0.0f == radius ? 0.0f : std::max(radius - ring._Inset * (isCut ? _cutInsetPerWidth : 1.0f), 0.0f) },
        middle { ring._Inset + shownRadius }; //how far the circle's middle lies from both edges
    const Vector2 inward { GetCornerPosition(corner, Vector2(-2.0f)) };
    const u32 segmentCount { countSegments(radius, isCut) };

    for(u32 segment { 0 }; segment <= segmentCount; ++segment)
    {
        const f32 angle { 0 == segmentCount ? 0.0f : static_cast<f32>(startsAtSide ? segment : segmentCount - segment) / static_cast<f32>(segmentCount) * std::numbers::pi_v<f32> * 0.5f };
        ring._Points.push_back(Point { ._Corner = corner, ._Offset = Vector2(middle - shownRadius * std::cos(angle), middle - shownRadius * std::sin(angle)) * inward });
    }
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

        for(u32 piece { 0 }; piece < pieceCount; ++piece)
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
                const Point& start { rings[ring]._Points[index] };
                const Vector2 position { Vector2::Interpolate(getPosition(start, size), getPosition(rings[ring]._Points[next], size), way) };
                splitPoints[ring].push_back(Point { ._Corner = start._Corner, ._Offset = position - GetCornerPosition(start._Corner, size) });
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
        isFilled { 0.0f == _shape._BorderWidth };
    const uSize
        pointCount { rings.front()._Points.size() },
        fanCount { !isFilled ? 0 : isFlat ? pointCount : pointCount + 2 }, //around the first point, or around the middle
        stripCount { (pointCount + 1) * 2 },
        vertexSize { 1 + getIndexedPlaceCount() + 2 * sizeof(f32) + 4 + (isFlat ? 0 : 2 * sizeof(f32)) },
        commandSize { 3 },
        byteCount { commandSize + fanCount * vertexSize + (rings.size() - 1) * (commandSize + stripCount * vertexSize) },
        capacity { (byteCount + 31) / 32 * 32 + 64 }; //GX_EndDispList needs room to spare

    _displayList.reset(static_cast<u8*>(memalign(32, capacity)));

    if(!_displayList)
    {
        std::println("ERROR::GX: no memory left for a shape of {} bytes", capacity);
        return;
    }

    DCInvalidateRange(_displayList.get(), capacity);
    describeVertices();
    GX_BeginDispList(_displayList.get(), static_cast<u32>(capacity));

    if(isFilled)
    {
        GX_Begin(GX_TRIANGLEFAN, GX_VTXFMT1, static_cast<u16>(fanCount));

        if(!isFlat)
        {
            GX_MatrixIndex1x8(GX_PNMTX0 + _MiddleMatrix * _MatrixStep);

            for(u32 place { 0 }; place < getIndexedPlaceCount(); ++place)
                GX_MatrixIndex1x8(GX_TEXMTX0 + _MiddleMatrix * _MatrixStep);

            GX_Position2f32(0.0f, 0.0f);
            GX_Color4u8(255, 255, 255, 255);

            //Every angle meets in the middle. Not quite 0, as GX divides by the second value
            if(Kind::Radial == _shape._Kind)
                GX_TexCoord2f32(0.0f, 1.0f);
            else
                GX_TexCoord2f32(0.5f * _middleDistance, _middleDistance);
        }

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

    _displayListSize = GX_EndDispList();

    if(0 == _displayListSize)
        _displayList.reset();
}

void RetroFuturaGUI::ShapeMesh::writeVertex(const Ring& ring, const uSize index) const
{
    const Point& point { ring._Points[index % ring._Points.size()] };
    const u8 matrixOffset { static_cast<u8>(point._Corner * _MatrixStep) };
    GX_MatrixIndex1x8(GX_PNMTX0 + matrixOffset);

    for(u32 place { 0 }; place < getIndexedPlaceCount(); ++place)
        GX_MatrixIndex1x8(GX_TEXMTX0 + matrixOffset);

    GX_Position2f32(point._Offset._X, point._Offset._Y);
    GX_Color4u8(255, 255, 255, static_cast<u8>(std::lround(ring._Alpha * 255.0f)));

    if(Kind::Flat != _shape._Kind)
        GX_TexCoord2f32(ring._GradientPlaces[index]._X, ring._GradientPlaces[index]._Y);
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

    for(u32 place { 0 }; place < getIndexedPlaceCount(); ++place)
        GX_SetVtxDesc(static_cast<u8>(GX_VA_TEX0MTXIDX + getFirstIndexedPlace() + place), GX_DIRECT);

    if(Kind::Flat != _shape._Kind)
        GX_SetVtxDesc(GX_VA_TEX0, GX_DIRECT);

    GX_SetVtxDesc(GX_VA_POS, GX_DIRECT);
    GX_SetVtxDesc(GX_VA_CLR0, GX_DIRECT);
    GX_SetVtxAttrFmt(GX_VTXFMT1, GX_VA_POS, GX_POS_XY, GX_F32, 0);
    GX_SetVtxAttrFmt(GX_VTXFMT1, GX_VA_CLR0, GX_CLR_RGBA, GX_RGBA8, 0);
    GX_SetVtxAttrFmt(GX_VTXFMT1, GX_VA_TEX0, GX_TEX_ST, GX_F32, 0);
}