#include "GxDraw.hpp"
#include "Math.hpp"
#include "Shader.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>
#include <limits>
#include <malloc.h>
#include <print>

void RetroFuturaGUI::GxDraw::DrawShape(const Matrix4& projection, const Matrix4& placement, const Vector2& size, const Outline& outline, const Fill& fill)
{
    if(fill._Colors.empty())
        return;

    if(_isAllCut)
        return;

    const f32 opacity { Shader::GetDrawOpacity() };

    if(0 == toByte(opacity))
        return;

    _drawnColors.clear();

    for(const Vector4& color : fill._Colors)
        _drawnColors.push_back(toGxColor(color));

    //A gradient between equal colors is drawn as one color, which shares its mesh with every size
    const bool isOneColor { FillType::Solid == fill._Type || std::ranges::all_of(_drawnColors, [](const GXColor& color) { return isSameColor(color, _drawnColors.front()); }) };
    GXColor color { _drawnColors.front() };
    color.a = toByte(isOneColor ? fill._Colors.front()._A * opacity : opacity);

    if(0 == color.a)
        return;

    //Edges along the pixels land on whole ones, so they stay sharp
    std::array<Vector2, ShapeMesh::_CornerCount> corners {};
    const bool isAligned { isPixelAligned(projection, placement) };

    for(u32 corner { 0 }; corner < ShapeMesh::_CornerCount; ++corner)
    {
        corners[corner] = ShapeMesh::GetCornerPosition(corner, size);

        if(isAligned)
            corners[corner] = snapToPixels(placement, corners[corner]);
    }

    const Vector2
        shownSize { corners[1] - corners[3] }, //top right and bottom left
        middle { (corners[1] + corners[3]) * 0.5f };

    if(0.0f >= shownSize._X || 0.0f >= shownSize._Y)
        return;

    ShapeMesh::Shape shape { ._CornerRadii = outline._CornerRadii, ._CutCorners = outline._CutCorners, ._BorderWidth = outline._BorderWidth };
    const f32 (*matrix)[4] { placement.GetMtx() };
    shape._IsCrisp = isAligned && Vector4(0.0f) == outline._CornerRadii && isWhole(outline._BorderWidth * matrix[0][0]) && isWhole(outline._BorderWidth * matrix[1][1]);

    if(!isOneColor)
        shape._Kind = FillType::RadialShift == fill._Type ? ShapeMesh::Kind::Radial : FillType::ConicShift == fill._Type ? ShapeMesh::Kind::Conic : ShapeMesh::Kind::Flat;

    const ShapeMesh* mesh { ShapeMesh::Find(shape, shownSize) };

    if(!mesh)
        return;

    ColorRamp* ramp { isOneColor ? nullptr : findRamp() };

    if(!isOneColor && !ramp)
        return;

    //A border lies in its background's plane but has other triangles, whose depth is rounded differently once tilted. Pulled
    //toward the eye by a pixel's depth, it stays in front
    const f32 pull { 0.0f < outline._BorderWidth && !isAligned ? getDepthPerPixel(projection, placement, size) : 0.0f };

    //One matrix per corner and one for the middle
    Mtx modelView {};
    loadProjection(projection, placement, pull, modelView);

    for(u32 corner { 0 }; corner <= ShapeMesh::_MiddleMatrix; ++corner)
    {
        const Vector2 position { ShapeMesh::_MiddleMatrix == corner ? middle : corners[corner] };
        Mtx cornerView {};
        guMtxCopy(modelView, cornerView);

        for(u32 row { 0 }; row < 3; ++row)
            cornerView[row][3] += modelView[row][0] * position._X + modelView[row][1] * position._Y;

        GX_LoadPosMtxImm(cornerView, GX_PNMTX0 + corner * ShapeMesh::_MatrixStep);
    }

    setBlending();
    GX_SetNumChans(1);
    GX_SetChanCtrl(GX_COLOR0A0, GX_DISABLE, GX_SRC_REG, GX_SRC_VTX, GX_LIGHTNULL, GX_DF_NONE, GX_AF_NONE);
    GX_SetTevColor(GX_TEVREG0, color);
    GX_SetTevColorOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GX_SetTevAlphaOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);

    if(!ramp)
    {
        //The color as it is. its alpha times how much of the pixel is covered
        GX_SetNumTexGens(0);
        GX_SetNumTevStages(1);
        GX_SetTevOrder(GX_TEVSTAGE0, GX_TEXCOORDNULL, GX_TEXMAP_NULL, GX_COLOR0A0);
        GX_SetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_C0);
        GX_SetTevAlphaIn(GX_TEVSTAGE0, GX_CA_ZERO, GX_CA_RASA, GX_CA_A0, GX_CA_ZERO);
    }
    else
    {
        //The same with the ramp's color, and the opacity in a second step
        placeGradient(fill, shape._Kind, middle, shownSize);
        useTexture(ramp->_Object);
        GX_SetNumTevStages(2);
        GX_SetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0A0);
        GX_SetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_TEXC);
        GX_SetTevAlphaIn(GX_TEVSTAGE0, GX_CA_ZERO, GX_CA_RASA, GX_CA_TEXA, GX_CA_ZERO);
        GX_SetTevOrder(GX_TEVSTAGE1, GX_TEXCOORDNULL, GX_TEXMAP_NULL, GX_COLORNULL);
        GX_SetTevColorIn(GX_TEVSTAGE1, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_CPREV);
        GX_SetTevColorOp(GX_TEVSTAGE1, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
        GX_SetTevAlphaIn(GX_TEVSTAGE1, GX_CA_ZERO, GX_CA_APREV, GX_CA_A0, GX_CA_ZERO);
        GX_SetTevAlphaOp(GX_TEVSTAGE1, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    }

    //Pixels outside the shape leave the depth alone too
    GX_SetAlphaCompare(GX_GREATER, 0, GX_AOP_AND, GX_ALWAYS, 0);
    GX_SetZCompLoc(GX_FALSE);
    mesh->Draw();
}

void RetroFuturaGUI::GxDraw::EndFrame()
{
    ShapeMesh::EndFrame();
    std::erase_if(_ramps, [](const std::unique_ptr<ColorRamp>& ramp) { return _keptFrameCount < _frame - ramp->_LastFrame; });
    ++_frame;
}

void RetroFuturaGUI::GxDraw::DrawGlyphs(const Matrix4& projection, const Matrix4& placement, const Vector4& color, const u32 texture, std::span<const GlyphVertex> vertices)
{
    Texture* page { findTexture(texture) };

    if(!page)
        return;

    if(vertices.empty())
        return;

    if(_isAllCut)
        return;

    if(!useColor(color))
        return;

    place(projection, placement);

    setFilter(*page);
    useTexture(page->_Object);
    GX_SetNumTexGens(1);
    GX_SetTexCoordGen(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, GX_IDENTITY);

    //The color as it is. Its alpha times the page's coverage. GX_MODULATE would darken the edges too
    GX_SetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0A0);
    GX_SetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_RASC);
    GX_SetTevColorOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GX_SetTevAlphaIn(GX_TEVSTAGE0, GX_CA_ZERO, GX_CA_RASA, GX_CA_TEXA, GX_CA_ZERO);
    GX_SetTevAlphaOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);

    //Pixels without coverage leave the depth alone too, so what is drawn later shows between the glyphs
    GX_SetAlphaCompare(GX_GREATER, 0, GX_AOP_AND, GX_ALWAYS, 0);
    GX_SetZCompLoc(GX_FALSE);

    GX_ClearVtxDesc();
    GX_SetVtxDesc(GX_VA_POS, GX_DIRECT);
    GX_SetVtxDesc(GX_VA_TEX0, GX_DIRECT);
    GX_SetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
    GX_SetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX0, GX_TEX_ST, GX_F32, 0);

    while(!vertices.empty())
    {
        const std::span<const GlyphVertex> batch { vertices.first(std::min(vertices.size(), _verticesPerBatch)) };
        vertices = vertices.subspan(batch.size());
        GX_Begin(GX_TRIANGLES, GX_VTXFMT0, static_cast<u16>(batch.size()));

        for(const GlyphVertex& vertex : batch)
        {
            GX_Position3f32(vertex._X, vertex._Y, 0.0f);
            GX_TexCoord2f32(vertex._U, vertex._V);
        }

        GX_End();
    }
}

void RetroFuturaGUI::GxDraw::markChanged(Texture& texture)
{
    //Dolphin looks at a few pixels only to tell whether a texture changed (first 8 always among them. Counting in those
    //shows it every change). Each holds 0 to 3 of 255, too faint to see
    ++texture._ChangeCount;

    for(u32 x { 0 }; x < _blockWidth; ++x)
        texture._Texels.get()[x] = static_cast<u8>(texture._ChangeCount >> 2 * x & 3);

    DCFlushRange(texture._Texels.get(), _blockSize);
}

void RetroFuturaGUI::GxDraw::SetViewport(const u32 width, const u32 height, const u32 layoutWidth)
{
    _pixelsPerLayoutPixel = 0 == layoutWidth ? 1.0f : static_cast<f32>(width) / static_cast<f32>(layoutWidth);
    GX_SetViewport(_pixelMiddleShift, _pixelMiddleShift, static_cast<f32>(width), static_cast<f32>(height), 0.0f, 1.0f);
    _screen = ScreenArea { ._Left = 0, ._Top = 0, ._Width = width, ._Height = height };
    _clip = _screen;
    _isAllCut = false;
    applyScissor(_clip);
}

void RetroFuturaGUI::GxDraw::SetClip(std::span<const Vector4> planes, const Matrix4& projection)
{
    const Vector2 screenSize { static_cast<f32>(_screen._Width), static_cast<f32>(_screen._Height) };
    const Matrix4 toScreen { projection.GetInverse().GetTransposed() }; //takes planes where the projection takes points
    Vector2
        low { 0.0f },
        high { screenSize };
    _isAllCut = true; //until every rectangle turns out to show something

    for(; _planesPerBox <= planes.size(); planes = planes.subspan(_planesPerBox))
    {
        //A plane through the eye is a line on the screen
        std::array<Vector3, _planesPerBox> lines {};

        for(uSize edge { 0 }; edge < _planesPerBox; ++edge)
        {
            const Vector4 plane { planes[edge] };

            if(Vector3() == Vector3(plane._X, plane._Y, plane._Z))
                return; //seen edge-on, so it shows nothing

            const Vector4 placed { toScreen * plane };
            lines[edge] = Vector3(placed._X, placed._Y, placed._W).GetNormalized();
        }

        //Neighboring lines cross at the rectangle's corners
        Vector2
            boxLow { std::numeric_limits<f32>::max() },
            boxHigh { std::numeric_limits<f32>::lowest() };

        for(uSize edge { 0 }; edge < _planesPerBox; ++edge)
        {
            const Vector3 crossing { lines[edge].CrossProduct(lines[(edge + 1) % _planesPerBox]) };

            if(1e-6f > std::abs(crossing._Z))
                return; //all in one line, so it's seen edge-on too

            const Vector2 corner { (crossing.GetXY() / crossing._Z * 0.5f + Vector2(0.5f)) * screenSize };
            boxLow = Vector2::Minimum(boxLow, corner);
            boxHigh = Vector2::Maximum(boxHigh, corner);
        }

        low = Vector2::Maximum(low, boxLow);
        high = Vector2::Minimum(high, boxHigh);
    }

    //To whole pixels as in snapToPixels, so what is cut ends where a border drawn there does
    const auto toPixel = [](const f32 edge) { return std::ceil(edge - 0.5f - _clipTolerance); };
    low = Vector2(toPixel(low._X), toPixel(low._Y));
    high = Vector2(toPixel(high._X), toPixel(high._Y));

    if(high._X <= low._X || high._Y <= low._Y)
        return;

    _isAllCut = false;
    _clip = ScreenArea
    {
        ._Left = static_cast<u32>(low._X),
        ._Top = static_cast<u32>(screenSize._Y - high._Y), //GX counts its rows downward
        ._Width = static_cast<u32>(high._X - low._X),
        ._Height = static_cast<u32>(high._Y - low._Y)
    };
    applyScissor(_clip);
}

void RetroFuturaGUI::GxDraw::applyScissor(const ScreenArea& area)
{
    GX_SetScissor(area._Left, area._Top, area._Width, area._Height);
}

void RetroFuturaGUI::GxDraw::ClearDepth()
{
    //GX clears only when it copies the picture out, so a rectangle over the screen at the farthest depth does it here
    place(Matrix4(), Matrix4::Translation(Vector3(0.0f, 0.0f, 1.0f)) * Matrix4::Scaling(Vector3(2.0f, 2.0f, 1.0f)));
    applyScissor(_screen); //a clip around it cuts what is drawn, not the clearing.
    GX_SetZMode(GX_TRUE, GX_ALWAYS, GX_TRUE);
    GX_SetColorUpdate(GX_FALSE);
    GX_SetNumChans(1);
    GX_SetNumTexGens(0);
    GX_SetNumTevStages(1);
    GX_SetTevOrder(GX_TEVSTAGE0, GX_TEXCOORDNULL, GX_TEXMAP_NULL, GX_COLOR0A0);
    GX_SetTevOp(GX_TEVSTAGE0, GX_PASSCLR);
    GX_SetAlphaCompare(GX_ALWAYS, 0, GX_AOP_AND, GX_ALWAYS, 0);
    GX_SetZCompLoc(GX_TRUE);

    GX_ClearVtxDesc();
    GX_SetVtxDesc(GX_VA_POS, GX_DIRECT);
    GX_SetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);

    GX_Begin(GX_QUADS, GX_VTXFMT0, 4);
    GX_Position3f32(-0.5f, -0.5f, 0.0f);
    GX_Position3f32(-0.5f, 0.5f, 0.0f);
    GX_Position3f32(0.5f, 0.5f, 0.0f);
    GX_Position3f32(0.5f, -0.5f, 0.0f);
    GX_End();
    GX_SetColorUpdate(GX_TRUE);
    applyScissor(_clip);
}

u32 RetroFuturaGUI::GxDraw::CreateCoverageTexture(const u32 width, const u32 height, const bool isSmoothed)
{
    if(0 == width || 0 == height || _MaxTextureSide < width || _MaxTextureSide < height)
        return 0;

    if(0 != width % _blockWidth || 0 != height % _blockHeight)
        return 0;

    const uSize size { static_cast<uSize>(width) * height };
    Texture texture {};
    texture._Texels.reset(static_cast<u8*>(memalign(_blockSize, size)));

    if(!texture._Texels)
    {
        std::println("ERROR::GX: no memory left for a texture of {} x {}", width, height);
        return 0;
    }

    std::memset(texture._Texels.get(), 0, size);
    DCFlushRange(texture._Texels.get(), size);
    texture._Width = width;
    texture._Height = height;

    texture._IsSmoothed = isSmoothed;
    GX_InitTexObj(&texture._Object, texture._Texels.get(), static_cast<u16>(width), static_cast<u16>(height), GX_TF_I8, GX_CLAMP, GX_CLAMP, GX_FALSE);
    setFilter(texture);

    _textures.push_back(std::move(texture));
    _areTexturesChanged = true;
    return static_cast<u32>(_textures.size());
}

void RetroFuturaGUI::GxDraw::WriteCoverageTexture(const u32 texture, const u32 x, const u32 y, const u32 width, const u32 height, std::span<const u8> pixels)
{
    Texture* target { findTexture(texture) };

    if(!target)
        return;

    if(0 == width || 0 == height)
        return;

    if(target->_Width < x + width || target->_Height < y + height || pixels.size() < static_cast<uSize>(width) * height)
        return;

    u8* texels { target->_Texels.get() };
    const u32 blockRowSize { target->_Width * _blockHeight };

    for(u32 row { 0 }; row < height; ++row)
    {
        const u32 targetY { y + row };
        u8* blockRow { texels + targetY / _blockHeight * blockRowSize + targetY % _blockHeight * _blockWidth };

        for(u32 column { 0 }; column < width; ++column)
        {
            const u32 targetX { x + column };
            blockRow[targetX / _blockWidth * _blockSize + targetX % _blockWidth] = pixels[static_cast<uSize>(row) * width + column];
        }
    }

    //GX reads the memory itself, past the processor's cache
    const u32
        firstBlockRow { y / _blockHeight },
        lastBlockRow { (y + height - 1) / _blockHeight };
    DCFlushRange(texels + firstBlockRow * blockRowSize, (lastBlockRow - firstBlockRow + 1) * blockRowSize);
    markChanged(*target);
    _areTexturesChanged = true;
}

bool RetroFuturaGUI::GxDraw::isPixelAligned(const Matrix4& projection, const Matrix4& placement)
{
    const f32
        (*matrix)[4] { placement.GetMtx() },
        (*lens)[4] { projection.GetMtx() };
    const bool
        isUnturned { 1e-5f > std::max({ std::abs(matrix[1][0]), std::abs(matrix[0][1]), std::abs(matrix[2][0]), std::abs(matrix[2][1]) }) },
        isOrthographic { 1e-6f > std::abs(lens[3][0]) + std::abs(lens[3][1]) + std::abs(lens[3][2]) },
        isAffine { 1e-6f > std::abs(matrix[3][0]) + std::abs(matrix[3][1]) + std::abs(matrix[3][2]) },
        isFlattened { 0.0f == matrix[0][0] || 0.0f == matrix[1][1] };
    return isUnturned && isOrthographic && isAffine && !isFlattened;
}

RetroFuturaGUI::Vector2 RetroFuturaGUI::GxDraw::snapToPixels(const Matrix4& placement, const Vector2& position)
{
    const f32 (*matrix)[4] { placement.GetMtx() };
    const Vector2
        scale { matrix[0][0], matrix[1][1] },
        offset { matrix[0][3], matrix[1][3] },
        placed { position * scale + offset };
    return (Vector2(std::ceil(placed._X * _pixelsPerLayoutPixel - 0.5f) / _pixelsPerLayoutPixel, std::ceil(placed._Y - 0.5f)) - offset) / scale;
}

bool RetroFuturaGUI::GxDraw::isWhole(const f32 value)
{
    return 1e-3f > std::abs(value - std::round(value));
}

void RetroFuturaGUI::GxDraw::placeGradient(const Fill& fill, const ShapeMesh::Kind kind, const Vector2& middle, const Vector2& size)
{
    GX_SetNumTexGens(1);

    if(ShapeMesh::Kind::Flat != kind)
    {
        //The place comes multiplied by a second value, which GX divides by per pixel
        const f32 turn { ShapeMesh::Kind::Conic == kind ? fill._Degree / 360.0f : 0.0f };
        Mtx matrix { { 1.0f, fill._Offset + turn, 0.0f, 0.0f }, { 0.0f, 0.5f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f, 0.0f } };
        GX_LoadTexMtxImm(matrix, GX_TEXMTX0, GX_MTX3x4);
        GX_SetTexCoordGen(GX_TEXCOORD0, GX_TG_MTX3x4, GX_TG_TEX0, GX_TEXMTX0);
        return;
    }

    //LinearShift.glsl's formula. The vertices are relative to their corners, so each corner adds its own place
    const f32 angle { Math::DegreesToRadians(fill._Degree) };
    const Vector2 perPixel { Vector2(std::cos(angle), std::sin(angle)) * 0.5f / size };

    for(u32 corner { 0 }; corner < ShapeMesh::_CornerCount; ++corner)
    {
        const f32 start { perPixel.DotProduct(ShapeMesh::GetCornerPosition(corner, size)) + 0.25f + fill._Offset };
        Mtx matrix { { perPixel._X, perPixel._Y, 0.0f, start }, { 0.0f, 0.0f, 0.0f, 0.5f }, { 0.0f, 0.0f, 0.0f, 1.0f } };
        GX_LoadTexMtxImm(matrix, GX_TEXMTX0 + corner * ShapeMesh::_MatrixStep, GX_MTX2x4);
    }

    GX_SetTexCoordGen(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_POS, GX_TEXMTX0);
}

RetroFuturaGUI::GxDraw::ColorRamp* RetroFuturaGUI::GxDraw::findRamp()
{
    ColorRamp* oldest { nullptr };

    for(const std::unique_ptr<ColorRamp>& ramp : _ramps)
    {
        if(std::ranges::equal(ramp->_Colors, _drawnColors, isSameColor))
        {
            ramp->_LastFrame = _frame;
            return ramp.get();
        }

        //One drawn in this frame can't change anymore. GX reads it later than this writes
        if(_frame != ramp->_LastFrame && (!oldest || _frame - oldest->_LastFrame < _frame - ramp->_LastFrame))
            oldest = ramp.get();
    }

    if(!oldest)
    {
        std::unique_ptr<ColorRamp> ramp { std::make_unique<ColorRamp>() };
        ramp->_Texels.reset(static_cast<u8*>(memalign(_blockSize, _rampSize)));

        if(!ramp->_Texels)
        {
            std::println("ERROR::GX: no memory left for a gradient's colors");
            return nullptr;
        }

        GX_InitTexObj(&ramp->_Object, ramp->_Texels.get(), _rampWidth, _rampHeight, GX_TF_RGBA8, GX_REPEAT, GX_CLAMP, GX_FALSE);
        GX_InitTexObjFilterMode(&ramp->_Object, GX_LINEAR, GX_LINEAR);
        oldest = ramp.get();
        _ramps.push_back(std::move(ramp));
    }

    writeRamp(*oldest);
    oldest->_LastFrame = _frame;
    return oldest;
}

void RetroFuturaGUI::GxDraw::writeRamp(ColorRamp& ramp)
{
    ramp._Colors = _drawnColors;
    const uSize colorCount { _drawnColors.size() };
    u8* texels { ramp._Texels.get() };

    for(u32 x { 0 }; x < _rampWidth; ++x)
    {
        //Gradient.glsl's stops. Evenly spread, the last one running back into the first
        const f32 place { (static_cast<f32>(x) + 0.5f) / static_cast<f32>(_rampWidth) * static_cast<f32>(colorCount) };
        const uSize stop { std::min(static_cast<uSize>(place), colorCount - 1) };
        const f32 amount { place - static_cast<f32>(stop) };
        const GXColor
            & from { _drawnColors[stop] },
            & to { _drawnColors[(stop + 1) % colorCount] };
        const auto mix = [amount](const u8 first, const u8 second) { return static_cast<u8>(std::lround(std::lerp(static_cast<f32>(first), static_cast<f32>(second), amount))); };
        const GXColor color { .r = mix(from.r, to.r), .g = mix(from.g, to.g), .b = mix(from.b, to.b), .a = mix(from.a, to.a) };

        //GX_TF_RGBA8: blocks of 4 by 4 pixels, first alpha and red of all 16, then green and blue
        u8* block { texels + x / 4 * 64 };

        for(u32 y { 0 }; y < _rampHeight; ++y)
        {
            const u32 pixel { (y * 4 + x % 4) * 2 };
            block[pixel] = color.a;
            block[pixel + 1] = color.r;
            block[pixel + 32] = color.g;
            block[pixel + 33] = color.b;
        }
    }

    DCFlushRange(texels, _rampSize);
    _areTexturesChanged = true;
}

void RetroFuturaGUI::GxDraw::setFilter(Texture& texture)
{
    const u8 filter { static_cast<u8>(texture._IsSmoothed || 1.0f != _pixelsPerLayoutPixel ? GX_LINEAR : GX_NEAR) };
    GX_InitTexObjFilterMode(&texture._Object, filter, filter);
}

void RetroFuturaGUI::GxDraw::useTexture(GXTexObj& texture)
{
    //GX keeps parts of textures in a memory of its own, which still holds the pixels from before
    if(_areTexturesChanged)
    {
        GX_InvalidateTexAll();
        _areTexturesChanged = false;
    }

    GX_LoadTexObj(&texture, GX_TEXMAP0);
}

void RetroFuturaGUI::GxDraw::place(const Matrix4& projection, const Matrix4& placement)
{
    Mtx modelView {};
    loadProjection(projection, placement, 0.0f, modelView);
    GX_LoadPosMtxImm(modelView, GX_PNMTX0);
    GX_SetCurrentMtx(GX_PNMTX0);
}

f32 RetroFuturaGUI::GxDraw::getDepthPerPixel(const Matrix4& projection, const Matrix4& placement, const Vector2& size)
{
    const Matrix4 combined { projection * placement };
    std::array<Vector3, 3> points {};

    for(u32 corner { 0 }; corner < points.size(); ++corner)
    {
        const Vector4 clip { combined * Vector4(ShapeMesh::GetCornerPosition(corner, size), Vector2(0.0f, 1.0f)) };

        if(0.0f >= clip._W)
            return 0.0f; //behind the eye

        points[corner] = Vector3(clip._X * _halfScreen._X, clip._Y * _halfScreen._Y, clip._Z * 0.5f) / clip._W;
    }

    const Vector3
        first { points[1] - points[0] },
        second { points[2] - points[0] };
    const f32 area { first._X * second._Y - second._X * first._Y };

    if(1e-3f > std::abs(area))
        return 0.0f; //seen from its edge

    return std::max(std::abs(first._Z * second._Y - second._Z * first._Y), std::abs(first._X * second._Z - second._X * first._Z)) / std::abs(area);
}

void RetroFuturaGUI::GxDraw::loadProjection(const Matrix4& projection, const Matrix4& placement, const f32 pull, Mtx modelView)
{
    //GX's depth runs from -1 to 0 where OpenGL's runs from -1 to 1, so it's half of OpenGL's depth minus w
    const Matrix4 combined { projection * placement };
    const f32 (*clip)[4] { combined.GetMtx() };
    const f32 (*lens)[4] { projection.GetMtx() };
    Mtx44 gxProjection {};

    const auto largest { std::max({ std::abs(lens[3][0]), std::abs(lens[3][1]), std::abs(lens[3][2]) }) };

    //Orthographic: w is the same everywhere, so all of it fits into the matrix before the projection
    if(1e-6f >= largest)
    {
        const f32 w { 0.0f == clip[3][3] ? 1.0f : clip[3][3] };

        for(u32 column { 0 }; column < 4; ++column)
        {
            modelView[0][column] = clip[0][column] / w;
            modelView[1][column] = clip[1][column] / w;
            modelView[2][column] = (clip[2][column] - clip[3][column]) * 0.5f / w;
        }

        gxProjection[0][0] = 1.0f;
        gxProjection[1][1] = 1.0f;
        gxProjection[2][2] = 1.0f;
        gxProjection[2][3] = -pull;
        gxProjection[3][3] = 1.0f;
        GX_LoadProjectionMtx(gxProjection, GX_ORTHOGRAPHIC);
    }
    else
    {
        //Perspective: GX takes w from -z, and OpenGL's depth is a multiple of z plus an offset. Both are read off the matrix
        const u32 axis { largest == std::abs(lens[3][0]) ? 0u : largest == std::abs(lens[3][1]) ? 1u : 2u };
        const f32
            depthPerZ { -lens[2][axis] / lens[3][axis] },
            depthOffset { lens[2][3] + depthPerZ * lens[3][3] };

        for(u32 column { 0 }; column < 4; ++column)
        {
            modelView[0][column] = clip[0][column];
            modelView[1][column] = clip[1][column];
            modelView[2][column] = -clip[3][column];
        }

        gxProjection[0][0] = 1.0f;
        gxProjection[1][1] = 1.0f;
        gxProjection[2][2] = (depthPerZ + 1.0f) * 0.5f + pull; //divided by -z, so it's the same at every depth
        gxProjection[2][3] = depthOffset * 0.5f;
        gxProjection[3][2] = -1.0f;
        GX_LoadProjectionMtx(gxProjection, GX_PERSPECTIVE);
    }
}

bool RetroFuturaGUI::GxDraw::useColor(const Vector4& color)
{
    const u8 alpha { toByte(color._W * Shader::GetDrawOpacity()) };

    if(0 == alpha)
        return false;

    const GXColor gxColor { .r = toByte(color._X), .g = toByte(color._Y), .b = toByte(color._Z), .a = alpha };
    GX_SetNumChans(1);
    GX_SetNumTevStages(1);
    GX_SetChanCtrl(GX_COLOR0A0, GX_DISABLE, GX_SRC_REG, GX_SRC_REG, GX_LIGHTNULL, GX_DF_NONE, GX_AF_NONE);
    GX_SetChanMatColor(GX_COLOR0A0, gxColor);
    setBlending();
    return true;
}

void RetroFuturaGUI::GxDraw::setBlending()
{
    GX_SetCullMode(GX_CULL_NONE);
    GX_SetZMode(GX_TRUE, GX_LEQUAL, GX_TRUE);
    GX_SetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_CLEAR);
}

u8 RetroFuturaGUI::GxDraw::toByte(const f32 value)
{
    return static_cast<u8>(std::lround(std::clamp(value, 0.0f, 1.0f) * 255.0f));
}

bool RetroFuturaGUI::GxDraw::isSameColor(const GXColor& left, const GXColor& right)
{
    return left.r == right.r && left.g == right.g && left.b == right.b && left.a == right.a;
}

GXColor RetroFuturaGUI::GxDraw::toGxColor(const Vector4& color)
{
    return GXColor { .r = toByte(color._R), .g = toByte(color._G), .b = toByte(color._B), .a = toByte(color._A) };
}

RetroFuturaGUI::GxDraw::Texture* RetroFuturaGUI::GxDraw::findTexture(const u32 texture)
{
    if(0 == texture || _textures.size() < texture)
        return nullptr;

    return &_textures[texture - 1];
}