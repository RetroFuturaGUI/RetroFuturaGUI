#include "GxDraw.hpp"
#include "Shader.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>
#include <malloc.h>
#include <print>

void RetroFuturaGUI::GxDraw::TexelDeleter::operator()(u8* texels) const
{
    free(texels);
}

void RetroFuturaGUI::GxDraw::DrawRectangle(const Matrix4& projection, const Matrix4& placement, const Vector4& color)
{
    if(!useColor(color))
        return;

    place(projection, placement);
    drawQuad();
}

void RetroFuturaGUI::GxDraw::DrawGlyphs(const Matrix4& projection, const Matrix4& placement, const Vector4& color, const u32 texture, std::span<const GlyphVertex> vertices)
{
    Texture* page { findTexture(texture) };

    if(!page)
        return;

    if(vertices.empty())
        return;

    if(!useColor(color))
        return;

    place(projection, placement);

    //GX keeps parts of textures in a memory of its own, which still holds the pixels from before
    if(_areTexturesChanged)
    {
        GX_InvalidateTexAll();
        _areTexturesChanged = false;
    }

    GX_LoadTexObj(&page->_Object, GX_TEXMAP0);
    GX_SetNumTexGens(1);
    GX_SetTexCoordGen(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, GX_IDENTITY);

    //The color as it is, its alpha times the page's coverage. GX_MODULATE would darken the edges too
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

void RetroFuturaGUI::GxDraw::ClearDepth()
{
    //GX clears only when it copies the picture out, so a rectangle over the screen at the farthest depth does it here
    place(Matrix4(), Matrix4::Translation(Vector3(0.0f, 0.0f, 1.0f)) * Matrix4::Scaling(Vector3(2.0f, 2.0f, 1.0f)));
    GX_SetZMode(GX_TRUE, GX_ALWAYS, GX_TRUE);
    GX_SetColorUpdate(GX_FALSE);
    drawQuad();
    GX_SetColorUpdate(GX_TRUE);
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

    const u8 filter { static_cast<u8>(isSmoothed ? GX_LINEAR : GX_NEAR) };
    GX_InitTexObj(&texture._Object, texture._Texels.get(), static_cast<u16>(width), static_cast<u16>(height), GX_TF_I8, GX_CLAMP, GX_CLAMP, GX_FALSE);
    GX_InitTexObjFilterMode(&texture._Object, filter, filter);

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
    _areTexturesChanged = true;
}

void RetroFuturaGUI::GxDraw::drawQuad()
{
    GX_SetNumTexGens(0);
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
}

void RetroFuturaGUI::GxDraw::place(const Matrix4& projection, const Matrix4& placement)
{
    //GX's depth runs from -1 to 0 where OpenGL's runs from -1 to 1, so it's half of OpenGL's depth minus w.
    const Matrix4 combined { projection * placement };
    const f32 (*clip)[4] { combined.GetMtx() };
    const f32 (*lens)[4] { projection.GetMtx() };
    Mtx modelView {};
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
        gxProjection[2][2] = (depthPerZ + 1.0f) * 0.5f;
        gxProjection[2][3] = depthOffset * 0.5f;
        gxProjection[3][2] = -1.0f;
        GX_LoadProjectionMtx(gxProjection, GX_PERSPECTIVE);
    }

    GX_LoadPosMtxImm(modelView, GX_PNMTX0);
    GX_SetCurrentMtx(GX_PNMTX0);
}

bool RetroFuturaGUI::GxDraw::useColor(const Vector4& color)
{
    const auto toByte = [](const f32 value) { return static_cast<u8>(std::lround(std::clamp(value, 0.0f, 1.0f) * 255.0f)); };
    const u8 alpha { toByte(color._W * Shader::GetDrawOpacity()) };

    if(0 == alpha)
        return false;

    const GXColor gxColor { .r = toByte(color._X), .g = toByte(color._Y), .b = toByte(color._Z), .a = alpha };
    GX_SetNumChans(1);
    GX_SetNumTevStages(1);
    GX_SetChanCtrl(GX_COLOR0A0, GX_DISABLE, GX_SRC_REG, GX_SRC_REG, GX_LIGHTNULL, GX_DF_NONE, GX_AF_NONE);
    GX_SetChanMatColor(GX_COLOR0A0, gxColor);
    GX_SetCullMode(GX_CULL_NONE);
    GX_SetZMode(GX_TRUE, GX_LEQUAL, GX_TRUE);
    GX_SetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_CLEAR);
    return true;
}

RetroFuturaGUI::GxDraw::Texture* RetroFuturaGUI::GxDraw::findTexture(const u32 texture)
{
    if(0 == texture || _textures.size() < texture)
        return nullptr;

    return &_textures[texture - 1];
}
