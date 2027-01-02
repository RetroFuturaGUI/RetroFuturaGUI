#include "GxDraw.hpp"
#include "GxLayers.hpp"
#include "GxTextures.hpp"
#include "Math.hpp"
#include "Shader.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <limits>
#include <numbers>
#include <utility>

void RetroFuturaGUI::GxDraw::DrawShape(const Matrix4& projection, const Matrix4& placement, const Vector2& size, const Outline& outline, const GxFill& fill)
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
    const bool isOneColor { FillType::Solid == fill._Type || std::ranges::all_of(_drawnColors, [](const GXColor& color) { return GxTextures::IsSameColor(color, _drawnColors.front()); }) };
    GXColor color { _drawnColors.front() };
    color.a = toByte(isOneColor ? fill._Colors.front()._A * opacity : opacity);
    const GxFade fade { ShapeMesh::RoundFade(outline._Fade) };
    const bool
        isFade { GxFade::Kind::None != fade._Kind },
        hasLayers { !isFade && fill.HasLayers() }; //a shadow has nothing but its colors

    if(0 == color.a && !hasLayers)
        return; //an image shows under a see-through fill

    //Edges along the pixels land on whole ones, so they stay sharp
    std::array<Vector2, ShapeMesh::_CornerCount> corners {};
    const bool isAligned { isPixelAligned(projection, placement) };
    const f32 margin { ShapeMesh::GetFadeMargin(fade) };

    for(uSize corner { 0 }; corner < ShapeMesh::_CornerCount; ++corner)
    {
        corners[corner] = ShapeMesh::GetCornerPosition(corner, size);

        if(isAligned)
            corners[corner] = snapToPixels(placement, corners[corner]);

        corners[corner] += ShapeMesh::GetCornerPosition(corner, Vector2(margin * 2.0f));
    }

    const Vector2
        shownSize { corners[1] - corners[3] }, //top right and bottom left
        middle { (corners[1] + corners[3]) * 0.5f };

    if(0.0f >= shownSize._X || 0.0f >= shownSize._Y)
        return;

    ShapeMesh::Shape shape { ._CornerRadii = outline._CornerRadii, ._CutCorners = outline._CutCorners, ._BorderWidth = outline._BorderWidth, ._Fade = fade };
    const f32 (*matrix)[4] { placement.GetMtx() };
    shape._IsCrisp = !isFade && isAligned && Vector4(0.0f) == outline._CornerRadii && isWhole(outline._BorderWidth * matrix[0][0]) && isWhole(outline._BorderWidth * matrix[1][1]);

    shape._IsLayered = hasLayers;
    ShapeMesh::SetGaps(shape, outline._Gaps);

    if(isFade)
        ShapeMesh::GrowCorners(shape, shownSize - Vector2(margin * 2.0f), margin);

    if(!isOneColor)
        shape._Kind = FillType::RadialShift == fill._Type ? ShapeMesh::Kind::Radial : FillType::ConicShift == fill._Type ? ShapeMesh::Kind::Conic : ShapeMesh::Kind::Flat;

    const ShapeMesh* mesh { ShapeMesh::Find(shape, shownSize) };

    if(!mesh)
        return;

    //A border lies in its background's plane but has other triangles, whose depth is rounded differently once tilted. Pulled
    //toward the eye by a pixel's depth, it stays in front. So does a glow over its shape
    const f32 pull { (isFade || 0.0f < outline._BorderWidth) && !isAligned ? getDepthPerPixel(projection, placement, size) : 0.0f };

    //One matrix per corner and one for the middle
    Mtx modelView {};
    loadProjection(projection, placement, pull, modelView);

    for(uSize corner { 0 }; corner <= ShapeMesh::_MiddleMatrix; ++corner)
    {
        const Vector2 position { ShapeMesh::_MiddleMatrix == corner ? middle : corners[corner] };
        Mtx cornerView {};
        guMtxCopy(modelView, cornerView);

        for(uSize row { 0 }; 3 > row; ++row)
            cornerView[row][3] += modelView[row][0] * position._X + modelView[row][1] * position._Y;

        GX_LoadPosMtxImm(cornerView, GX_PNMTX0 + corner * ShapeMesh::_MatrixStep);
    }

    setBlending();
    GX_SetNumChans(1);

    if(isFade)
        setDepth(GX_LEQUAL, false); //nothing it lies under or over may lose to it

    //Pixels outside the shape leave the depth alone too
    GX_SetAlphaCompare(GX_GREATER, 0, GX_AOP_AND, GX_ALWAYS, 0);
    GX_SetZCompLoc(GX_FALSE);

    if(hasLayers)
    {
        GxLayers layers { shownSize };
        layers.AddFill(fill, GX_TG_TEX0, GX_TG_POS);
        layers.AddCoverage(true);

        if(!layers.Apply())
            return;

        for(uSize corner { 0 }; corner <= ShapeMesh::_MiddleMatrix; ++corner)
            loadPosition(GxLayers::_PositionMatrix + corner * ShapeMesh::_MatrixStep, ShapeMesh::_MiddleMatrix == corner ? Vector2(0.0f) : ShapeMesh::GetCornerPosition(corner, shownSize));

        //The vertices' alpha times the opacity, which GX's lighting without a light multiplies
        GX_SetChanCtrl(GX_COLOR0A0, GX_ENABLE, GX_SRC_REG, GX_SRC_VTX, GX_LIGHTNULL, GX_DF_NONE, GX_AF_NONE);
        GX_SetChanAmbColor(GX_COLOR0A0, GXColor { .r = 255, .g = 255, .b = 255, .a = toByte(opacity) });
        mesh->Draw();
        GxLayers::Reset();
        return;
    }

    GX_SetChanCtrl(GX_COLOR0A0, GX_DISABLE, GX_SRC_REG, GX_SRC_VTX, GX_LIGHTNULL, GX_DF_NONE, GX_AF_NONE);
    GX_SetTevColor(GX_TEVREG0, color);
    GX_SetTevColorOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GX_SetTevAlphaOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);

    if(isOneColor)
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

        if(!GxTextures::UseRamp(_drawnColors, GX_TEXMAP0))
            return;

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

    mesh->Draw();
}

void RetroFuturaGUI::GxDraw::DrawGlyphs(const Matrix4& projection, const Matrix4& placement, const GlyphArea& area, const GxFill& fill, const u32 texture, std::span<const GlyphVertex> vertices, const GlyphPass pass)
{
    if(fill._Colors.empty())
        return;

    if(vertices.empty())
        return;

    if(_isAllCut)
        return;

    const u8 opacity { toByte(Shader::GetDrawOpacity()) };

    if(0 == opacity)
        return;

    const bool
        isDepthPass { GlyphPass::Depth == pass },
        isPulsing { !isDepthPass && fill._Pulse.IsShown() },
        isAroundMiddle { !isDepthPass && 1 < fill._Colors.size() && (FillType::RadialShift == fill._Type || FillType::ConicShift == fill._Type) };

    if(!isDepthPass && FillType::Solid == fill._Type && 0 == toByte(fill._Colors.front()._A) && !fill.HasLayers())
        return;

    //The depth alone needs no more than where the glyphs are
    constexpr Vector4 white { 1.0f };
    GxLayers layers { area._Size };
    layers.AddPage(texture, area._AreGlyphsMoved || !isShownUnscaled(projection, placement));
    layers.AddFill(isDepthPass ? GxFill { ._Colors = { &white, 1 } } : fill, GX_TG_TEX2, area._HasMaskPlaces ? GX_TG_TEX1 : GX_TG_POS);
    layers.AddCoverage(255 != opacity || isPulsing);

    if(!layers.Apply())
        return;

    place(projection, placement);
    loadPosition(GxLayers::_PositionMatrix, -area._Middle);
    setBlending();
    setDepth(GX_LEQUAL, GlyphPass::Color != pass);
    GX_SetColorUpdate(isDepthPass ? GX_FALSE : GX_TRUE);
    GX_SetNumChans(1);
    GX_SetChanCtrl(GX_COLOR0A0, GX_DISABLE, GX_SRC_REG, isPulsing ? GX_SRC_VTX : GX_SRC_REG, GX_LIGHTNULL, GX_DF_NONE, GX_AF_NONE);
    GX_SetChanMatColor(GX_COLOR0A0, GXColor { .r = 255, .g = 255, .b = 255, .a = opacity });

    //Pixels without coverage leave the depth alone too, so what is drawn later shows between the glyphs
    GX_SetAlphaCompare(GX_GREATER, 0, GX_AOP_AND, GX_ALWAYS, 0);
    GX_SetZCompLoc(GX_FALSE);

    GX_ClearVtxDesc();
    GX_SetVtxDesc(GX_VA_POS, GX_DIRECT);

    if(isPulsing)
        GX_SetVtxDesc(GX_VA_CLR0, GX_DIRECT);

    GX_SetVtxDesc(GX_VA_TEX0, GX_DIRECT);

    //GX takes the second place only after the first
    const bool hasMaskPlaces { area._HasMaskPlaces || isAroundMiddle };

    if(hasMaskPlaces)
        GX_SetVtxDesc(GX_VA_TEX1, GX_DIRECT);

    if(isAroundMiddle)
        GX_SetVtxDesc(GX_VA_TEX2, GX_DIRECT);

    GX_SetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
    GX_SetVtxAttrFmt(GX_VTXFMT0, GX_VA_CLR0, GX_CLR_RGBA, GX_RGBA8, 0);
    GX_SetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX0, GX_TEX_ST, GX_F32, 0);
    GX_SetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX1, GX_TEX_ST, GX_F32, 0);
    GX_SetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX2, GX_TEX_ST, GX_F32, 0);

    if(isAroundMiddle)
    {
        splitTriangles(vertices);
        vertices = _splitVertices;
    }

    while(!vertices.empty())
    {
        const std::span<const GlyphVertex> batch { vertices.first(std::min(vertices.size(), _verticesPerBatch)) };
        vertices = vertices.subspan(batch.size());
        GX_Begin(GX_TRIANGLES, GX_VTXFMT0, static_cast<u16>(batch.size()));

        for(uSize triangle { 0 }; triangle + 2 < batch.size(); triangle += 3)
        {
            const std::array<f32, 3> places { isAroundMiddle ? getGradientPlaces(batch.subspan(triangle, 3), fill._Type, area) : std::array<f32, 3> {} };

            for(uSize corner { 0 }; corner < 3; ++corner)
            {
                const GlyphVertex& vertex { batch[triangle + corner] };
                GX_Position3f32(vertex._Position._X, vertex._Position._Y, 0.0f);

                if(isPulsing)
                {
                    const u8 blend { toByte(vertex._Blend) };
                    GX_Color4u8(blend, blend, blend, toByte(vertex._Brightness * Shader::GetDrawOpacity()));
                }

                GX_TexCoord2f32(vertex._PagePlace._X, vertex._PagePlace._Y);

                if(hasMaskPlaces)
                    GX_TexCoord2f32(vertex._MaskPosition._X, vertex._MaskPosition._Y);

                if(isAroundMiddle)
                    GX_TexCoord2f32(places[corner], 1.0f);
            }
        }

        GX_End();
    }

    GX_SetColorUpdate(GX_TRUE);
    GxLayers::Reset();
}

void RetroFuturaGUI::GxDraw::DrawColorTriangles(const Matrix4& projection, const Matrix4& placement, std::span<const ColorVertex> vertices, const f32 brightness)
{
    if(vertices.empty())
        return;

    if(_isAllCut)
        return;

    const u8 opacity { toByte(Shader::GetDrawOpacity()) };

    if(0 == opacity)
        return;

    place(projection, placement);
    setBlending();

    //Pixels outside the shape leave the depth alone too
    GX_SetAlphaCompare(GX_GREATER, 0, GX_AOP_AND, GX_ALWAYS, 0);
    GX_SetZCompLoc(GX_FALSE);

    //The corners' colors times the brightness. Their alpha times the opacity
    const u8 shade { toByte(brightness) };
    GX_SetNumChans(1);
    GX_SetChanCtrl(GX_COLOR0A0, GX_DISABLE, GX_SRC_REG, GX_SRC_VTX, GX_LIGHTNULL, GX_DF_NONE, GX_AF_NONE);
    GX_SetNumTexGens(0);
    GX_SetNumTevStages(1);
    GX_SetTevOrder(GX_TEVSTAGE0, GX_TEXCOORDNULL, GX_TEXMAP_NULL, GX_COLOR0A0);
    GX_SetTevColor(GX_TEVREG0, GXColor { .r = shade, .g = shade, .b = shade, .a = opacity });
    GX_SetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_RASC, GX_CC_C0, GX_CC_ZERO);
    GX_SetTevColorOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GX_SetTevAlphaIn(GX_TEVSTAGE0, GX_CA_ZERO, GX_CA_RASA, GX_CA_A0, GX_CA_ZERO);
    GX_SetTevAlphaOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GX_ClearVtxDesc();
    GX_SetVtxDesc(GX_VA_POS, GX_DIRECT);
    GX_SetVtxDesc(GX_VA_CLR0, GX_DIRECT);
    GX_SetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
    GX_SetVtxAttrFmt(GX_VTXFMT0, GX_VA_CLR0, GX_CLR_RGBA, GX_RGBA8, 0);

    while(!vertices.empty())
    {
        const std::span<const ColorVertex> batch { vertices.first(std::min(vertices.size(), _verticesPerBatch)) };
        vertices = vertices.subspan(batch.size());
        GX_Begin(GX_TRIANGLES, GX_VTXFMT0, static_cast<u16>(batch.size()));

        for(const ColorVertex& vertex : batch)
        {
            const GXColor color { toGxColor(vertex._Color) };
            GX_Position3f32(vertex._Position._X, vertex._Position._Y, 0.0f);
            GX_Color4u8(color.r, color.g, color.b, color.a);
        }

        GX_End();
    }
}

void RetroFuturaGUI::GxDraw::DrawGeometry(const Matrix4& projection, const Matrix4& placement, const GxGeometry& geometry, const u32 texture, const Vector4& color)
{
    if(!geometry._Positions)
        return;

    if(!geometry._DrawData)
        return;

    if(_isAllCut)
        return;

    GXColor shownColor { toGxColor(color) };
    shownColor.a = toByte(color._A * Shader::GetDrawOpacity());

    if(0 == shownColor.a)
        return;

    const bool
        hasPlaces { geometry._Places != nullptr },
        showsTexture { hasPlaces && GxTextures::Use(texture, GX_TEXMAP0, GxTextures::IsRepeatable(texture), true) },
        hasHoles { showsTexture && !GxTextures::IsOpaque(texture) };

    place(projection, placement * Matrix4::Translation(geometry._Middle) * Matrix4::Scaling(geometry._Scale));
    setBlending();

    //See-through pixels leave the depth alone, so what is drawn later shows behind them. Without any, GX skips hidden pixels before it colors them
    GX_SetAlphaCompare(hasHoles ? GX_GREATER : GX_ALWAYS, 0, GX_AOP_AND, GX_ALWAYS, 0);
    GX_SetZCompLoc(hasHoles ? GX_FALSE : GX_TRUE);

    GX_SetNumChans(1);
    GX_SetChanCtrl(GX_COLOR0A0, GX_DISABLE, GX_SRC_REG, GX_SRC_REG, GX_LIGHTNULL, GX_DF_NONE, GX_AF_NONE);
    GX_SetChanMatColor(GX_COLOR0A0, shownColor);
    GX_SetNumTevStages(1);

    if(showsTexture)
    {
        GX_SetNumTexGens(1);
        GX_SetTexCoordGen(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, GX_IDENTITY);
        GX_SetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0A0);
        GX_SetTevOp(GX_TEVSTAGE0, GX_MODULATE);

        if(!GxTextures::HasAlpha(texture))
            GX_SetTevAlphaIn(GX_TEVSTAGE0, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_RASA);
    }
    else
    {
        GX_SetNumTexGens(0);
        GX_SetTevOrder(GX_TEVSTAGE0, GX_TEXCOORDNULL, GX_TEXMAP_NULL, GX_COLOR0A0);
        GX_SetTevOp(GX_TEVSTAGE0, GX_PASSCLR);
    }

    //The commands name a place for each corner where the mesh has them, shown or not
    GX_ClearVtxDesc();
    GX_SetVtxDesc(GX_VA_POS, GX_INDEX16);
    GX_SetVtxAttrFmt(_GeometryFormat, GX_VA_POS, GX_POS_XYZ, GX_S16, 0);
    GX_SetArray(GX_VA_POS, const_cast<u8*>(geometry._Positions), 3 * sizeof(i16));

    if(hasPlaces)
    {
        GX_SetVtxDesc(GX_VA_TEX0, GX_INDEX16);
        GX_SetVtxAttrFmt(_GeometryFormat, GX_VA_TEX0, GX_TEX_ST, GX_S16, geometry._PlaceFractionBits);
        GX_SetArray(GX_VA_TEX0, const_cast<u8*>(geometry._Places), 2 * sizeof(i16));
    }

    GX_CallDispList(const_cast<u8*>(geometry._DrawData), geometry._DrawDataSize);
}

void RetroFuturaGUI::GxDraw::splitTriangles(std::span<const GlyphVertex> vertices)
{
    _splitVertices.assign(vertices.begin(), vertices.end());

    //Halved along their longest edge, until a straight line is close enough to the gradient's curve
    for(uSize triangle { 0 }; triangle + 2 < _splitVertices.size();)
    {
        const std::array<GlyphVertex, 3> corners { _splitVertices[triangle], _splitVertices[triangle + 1], _splitVertices[triangle + 2] };
        uSize longest { 0 };
        f32 length { 0.0f };

        for(uSize edge { 0 }; edge < 3; ++edge)
        {
            const f32 edgeLength { (corners[(edge + 1) % 3]._Position - corners[edge]._Position).GetLength() };

            if(length < edgeLength)
            {
                length = edgeLength;
                longest = edge;
            }
        }

        if(_longestGradientEdge >= length)
        {
            triangle += 3;
            continue;
        }

        const GlyphVertex
            & first { corners[longest] },
            & second { corners[(longest + 1) % 3] },
            & third { corners[(longest + 2) % 3] };
        const GlyphVertex middle
        {
            ._Position = (first._Position + second._Position) * 0.5f,
            ._PagePlace = (first._PagePlace + second._PagePlace) * 0.5f,
            ._MaskPosition = (first._MaskPosition + second._MaskPosition) * 0.5f,
            ._Blend = first._Blend, //a glyph's corners share both
            ._Brightness = first._Brightness
        };
        _splitVertices[triangle] = first;
        _splitVertices[triangle + 1] = middle;
        _splitVertices[triangle + 2] = third;
        _splitVertices.insert(_splitVertices.end(), { middle, second, third });
    }
}

std::array<f32, 3> RetroFuturaGUI::GxDraw::getGradientPlaces(std::span<const GlyphVertex> triangle, const FillType type, const GlyphArea& area)
{
    std::array<f32, 3> places {};

    if(3 > triangle.size())
        return places;

    //RadialShift.glsl's and ConicShift.glsl's formulas, the offset and the turn coming with the gradient's matrix
    if(FillType::RadialShift == type)
    {
        const f32 farthest { std::max(area._Size.GetLength() * 0.5f, 1e-4f) };

        for(uSize corner { 0 }; corner < 3; ++corner)
            places[corner] = (triangle[corner]._Position - area._Middle).GetLength() / farthest;

        return places;
    }

    const auto toTurn = [&area](const Vector2& position)
    {
        const Vector2 offset { position - area._Middle };
        return std::atan2(offset._Y, offset._X) / (2.0f * std::numbers::pi_v<f32>) + 0.5f;
    };
    const f32 middle { toTurn((triangle[0]._Position + triangle[1]._Position + triangle[2]._Position) / 3.0f) };

    //A turn begins anew at the left, so corners past there count on from the triangle's middle
    for(uSize corner { 0 }; corner < 3; ++corner)
    {
        const f32 turn { toTurn(triangle[corner]._Position) };
        places[corner] = turn - std::round(turn - middle);
    }

    return places;
}

void RetroFuturaGUI::GxDraw::loadPosition(const u32 matrix, const Vector2& offset)
{
    Mtx position { { 1.0f, 0.0f, 0.0f, offset._X }, { 0.0f, 1.0f, 0.0f, offset._Y }, { 0.0f, 0.0f, 0.0f, 1.0f } };
    GX_LoadTexMtxImm(position, matrix, GX_MTX3x4);
}

void RetroFuturaGUI::GxDraw::EndFrame()
{
    ShapeMesh::EndFrame();
    GxLayers::EndFrame();
    GxTextures::EndFrame();
}

void RetroFuturaGUI::GxDraw::SetViewport(const u32 width, const u32 height, const u32 layoutWidth)
{
    _pixelsPerLayoutPixel = 0 == layoutWidth ? 1.0f : static_cast<f32>(width) / static_cast<f32>(layoutWidth);
    GxTextures::SetPictureSqueezed(1.0f != _pixelsPerLayoutPixel);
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

bool RetroFuturaGUI::GxDraw::isShownUnscaled(const Matrix4& projection, const Matrix4& placement)
{
    const f32
        (*matrix)[4] { placement.GetMtx() },
        (*lens)[4] { projection.GetMtx() };

    if(1e-5f < std::max({ std::abs(matrix[1][0]), std::abs(matrix[0][1]), std::abs(matrix[2][0]), std::abs(matrix[2][1]) }))
        return false;

    //What a perspective divides by where it's placed. Always 1 without one
    const f32 distance { lens[3][2] * matrix[2][3] + lens[3][3] };

    if(0.0f >= distance)
        return false;

    const f32
        shownWidth { matrix[0][0] * lens[0][0] / distance * static_cast<f32>(_screen._Width) / _pixelsPerLayoutPixel * 0.5f },
        shownHeight { matrix[1][1] * lens[1][1] / distance * static_cast<f32>(_screen._Height) * 0.5f };
    return 1e-2f > std::max(std::abs(shownWidth - 1.0f), std::abs(shownHeight - 1.0f)); //layers lie a hair behind each other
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

void RetroFuturaGUI::GxDraw::placeGradient(const GxFill& fill, const ShapeMesh::Kind kind, const Vector2& middle, const Vector2& size)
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

    for(uSize corner { 0 }; corner < ShapeMesh::_CornerCount; ++corner)
    {
        const f32 start { perPixel.DotProduct(ShapeMesh::GetCornerPosition(corner, size)) + 0.25f + fill._Offset };
        Mtx matrix { { perPixel._X, perPixel._Y, 0.0f, start }, { 0.0f, 0.0f, 0.0f, 0.5f }, { 0.0f, 0.0f, 0.0f, 1.0f } };
        GX_LoadTexMtxImm(matrix, GX_TEXMTX0 + corner * ShapeMesh::_MatrixStep, GX_MTX2x4);
    }

    GX_SetTexCoordGen(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_POS, GX_TEXMTX0);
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

    for(uSize corner { 0 }; corner < points.size(); ++corner)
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

        for(uSize column { 0 }; 4 > column; ++column)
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

        for(uSize column { 0 }; 4 > column; ++column)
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

bool RetroFuturaGUI::GxDraw::EnableDepthTest(const bool enable)
{
    return std::exchange(_isDepthTested, enable);
}

void RetroFuturaGUI::GxDraw::setDepth(const u8 comparison, const bool isWritten)
{
    if(!_isDepthTested)
    {
        GX_SetZMode(GX_FALSE, GX_ALWAYS, GX_FALSE);
        return;
    }

    GX_SetZMode(GX_TRUE, comparison, isWritten ? GX_TRUE : GX_FALSE);
}

void RetroFuturaGUI::GxDraw::setBlending()
{
    GX_SetCullMode(GX_CULL_NONE);
    setDepth(GX_LESS, true); //of two at the same depth the first drawn stays in front as in OpenGL. A Slider's marker and graph rely on it
    GX_SetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_CLEAR);
}

u8 RetroFuturaGUI::GxDraw::toByte(const f32 value)
{
    return static_cast<u8>(std::lround(std::clamp(value, 0.0f, 1.0f) * 255.0f));
}

GXColor RetroFuturaGUI::GxDraw::toGxColor(const Vector4& color)
{
    return GXColor { .r = toByte(color._R), .g = toByte(color._G), .b = toByte(color._B), .a = toByte(color._A) };
}